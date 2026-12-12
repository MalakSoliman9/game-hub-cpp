#include "XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== XOBoard ====================

XOBoard::XOBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool XOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool XOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool XOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool XOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> XOBoard::clone() const {
    return std::make_unique<XOBoard>(*this);
}

std::vector<bgf::Move<char>> XOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== XOMinimaxPlayer ====================

XOMinimaxPlayer::XOMinimaxPlayer(std::string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(name, symbol, level),
    self_probe(name, symbol, bgf::PlayerType::AI),
    opp_probe("Opponent", (symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char XOMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// How many moves ahead the AI looks. The whole X-O game has at most 9 moves,
// so 9 means "search everything".
int XOMinimaxPlayer::search_depth() const {
    switch (level) {
    case AILevel::EASY:   return 2;
    case AILevel::MEDIUM: return 5;
    default:              return 9;
    }
}

// Only Easy plays random moves on purpose. Medium and Hard never do, so a higher level
// does not lose to a lower one by "bad luck" (Medium can only lose to a deep fork).
double XOMinimaxPlayer::mistake_chance() const {
    return (level == AILevel::EASY) ? 0.30 : 0.0;
}

int XOMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth_left, int ply, bool is_maximizing) const {
    if (sim_board.is_win(self_probe)) return 10 - ply;   // faster win is better
    if (sim_board.is_win(opp_probe)) return ply - 10;    // slower loss is better
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth_left == 0) return 0;                       // search limit: "don't know" = neutral

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth_left - 1, ply + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth_left - 1, ply + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> XOMinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int depth = search_depth();
    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves; // all moves tied for the best score

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, depth - 1, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    // Choose randomly among equally good moves so games are not always identical
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== XOConsoleUI ====================

XOConsoleUI::XOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI: {
            AILevel level = prompt_ai_level(label);
            return std::make_shared<XOMinimaxPlayer>(name, symbol, level);
        }
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
