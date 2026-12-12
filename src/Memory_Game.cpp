#include "Memory_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Occupied cell => invalid. The player can't see it, so this "reveals" it
    // to him, and the engine does not switch turns.
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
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

bool MemoryBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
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

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {
    // Copy of the real board where every placed mark is replaced by HIDDEN.
    // The real board (with X and O) stays untouched.
    std::vector<std::vector<char>> display = board;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (display[i][j] != BLANK) {
                display[i][j] = HIDDEN;
            }
        }
    }
    return display;
}

// ==================== MemoryMinimaxPlayer ====================

namespace {
constexpr double EASY_FORGET = 0.50;    // chance to forget each hidden mark (Easy)
constexpr double MEDIUM_FORGET = 0.10;  // chance to forget each hidden mark (Medium)
constexpr double EASY_MISTAKE = 0.25;   // chance that Easy plays a random move
}

MemoryMinimaxPlayer::MemoryMinimaxPlayer(std::string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(name, symbol, level),
    self_probe(name, symbol, bgf::PlayerType::AI),
    opp_probe("Opponent", (symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char MemoryMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Probability that the AI forgets one hidden mark (this is what the level changes here)
double MemoryMinimaxPlayer::forget_chance() const {
    switch (level) {
    case AILevel::EASY:   return EASY_FORGET;
    case AILevel::MEDIUM: return MEDIUM_FORGET;
    default:              return 0.0;
    }
}

double MemoryMinimaxPlayer::mistake_chance() const {
    return (level == AILevel::EASY) ? EASY_MISTAKE : 0.0;
}

int MemoryMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int ply, bool is_maximizing) const {
    if (sim_board.is_win(self_probe)) return 10 - ply;   // faster win is better
    if (sim_board.is_win(opp_probe)) return ply - 10;    // slower loss is better
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, ply + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, ply + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> MemoryMinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // The cells that are REALLY empty: the AI may only play in these
    std::vector<bgf::Move<char>> real_moves = board->get_valid_moves(this->symbol);
    if (real_moves.empty()) return std::nullopt;

    // What the AI "remembers": a private copy of the board where it may have
    // forgotten some of the hidden marks (undo_move erases them from the copy)
    std::unique_ptr<bgf::Board<char>> belief = board->clone();
    if (!belief) return std::nullopt;

    int rows = board->get_rows();
    int cols = board->get_columns();
    std::vector<std::vector<bool>> is_empty(rows, std::vector<bool>(cols, false));
    for (const auto& m : real_moves) is_empty[m.get_x()][m.get_y()] = true;

    double forget = forget_chance();
    if (forget > 0.0) {
        std::uniform_real_distribution<double> roll(0.0, 1.0);
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < cols; ++j) {
                if (!is_empty[i][j] && roll(rng) < forget) {
                    belief->undo_move(bgf::Move<char>(i, j, board->get_cell(i, j)));
                }
            }
        }
    }

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves; // all moves tied for the best score

    for (const auto& move : real_moves) {
        belief->update_board(move);
        int score = minimax(*belief, 1, false);
        belief->undo_move(move);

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

// ==================== MemoryConsoleUI ====================

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MemoryConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI: {
            AILevel level = prompt_ai_level(label);
            return std::make_shared<MemoryMinimaxPlayer>(name, symbol, level);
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

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player) {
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
