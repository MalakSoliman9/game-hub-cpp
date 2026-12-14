
#include "Infinity Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <random>


// ==================== InfinityBoard ====================

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// Check whether a symbol has three consecutive marks

bool InfinityBoard::has_winning_line(char symbol) const {

    for (int i = 0; i < 3; ++i) {

        // Rows and columns

        if ((board[i][0] == symbol &&
             board[i][1] == symbol &&
             board[i][2] == symbol) ||

            (board[0][i] == symbol &&
             board[1][i] == symbol &&
             board[2][i] == symbol)) {

            return true;
        }
    }

    // Diagonals

    return
        (board[0][0] == symbol &&
         board[1][1] == symbol &&
         board[2][2] == symbol) ||

        (board[0][2] == symbol &&
         board[1][1] == symbol &&
         board[2][0] == symbol);
}

// Add a move and remove the oldest mark when necessary

bool InfinityBoard::update_board(const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (sym != 'X' && sym != 'O') {
        return false;
    }

    // Save the current state before changing anything.
    // The real board keeps only its latest undo state.
    // A simulation board keeps all states for recursive Minimax.

    if (!simulation_mode) {
        undo_stack.clear();
    }

    undo_stack.push_back({
        board,
        move_history,
        n_moves,
        winning_symbol
    });

    // Place the new mark

    board[x][y] = sym;
    ++n_moves;

    move_history.push_back(move);

    winning_symbol = BLANK;

    // Check for a win BEFORE removing the oldest mark.
    // A player must be allowed to win before a mark disappears.

    if (has_winning_line(sym)) {
        winning_symbol = sym;
        return true;
    }

    // Starting from the 7th move, remove the oldest active mark.

    if (move_history.size() > 6) {

        bgf::Move<char> oldest_move = move_history.front();

        int old_x = oldest_move.get_x();
        int old_y = oldest_move.get_y();

        board[old_x][old_y] = BLANK;

        move_history.erase(move_history.begin());
    }

    return true;
}

// Restore the board to the state before the last move

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {

    if (undo_stack.empty() || move_history.empty()) {
        return false;
    }

    const auto& last_move = move_history.back();

    // Make sure we are undoing the latest move

    if (last_move.get_x() != move.get_x() ||
        last_move.get_y() != move.get_y() ||
        last_move.get_symbol() != move.get_symbol()) {

        return false;
    }

    Snapshot previous_state = std::move(undo_stack.back());

    undo_stack.pop_back();

    board = std::move(previous_state.board);
    move_history = std::move(previous_state.history);
    n_moves = previous_state.n_moves;
    winning_symbol = previous_state.winner;

    return true;
}

// Create an independent copy of the board

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {

    auto copy = std::make_unique<InfinityBoard>(*this);

    // The copied board will be used for Minimax simulations.
    // It needs its own undo history, starting from this position.

    copy->simulation_mode = true;
    copy->undo_stack.clear();

    return copy;
}

// Check whether the specified player has won

bool InfinityBoard::is_win(
    const bgf::Player<char>& player
) const {

    return winning_symbol == player.get_symbol();
}

// Infinity Tic-Tac-Toe has no draw condition

bool InfinityBoard::is_draw(
    const bgf::Player<char>& player
) const {

    (void)player;
    return false;
}

// Return all empty cells as possible moves

std::vector<bgf::Move<char>>
InfinityBoard::get_valid_moves(char symbol) const {

    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {

        for (int j = 0; j < columns; ++j) {

            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

// ==================== InfinityMinimaxPlayer ====================

InfinityMinimaxPlayer::InfinityMinimaxPlayer(
    std::string name,
    char symbol,
    AILevel level
)
    : LeveledAIPlayer<char>(name, symbol, level),
      self_probe(name, symbol, bgf::PlayerType::AI),
      opp_probe(
          "Opponent",
          (symbol == 'X') ? 'O' : 'X',
          bgf::PlayerType::HUMAN
      ) {
}

// Return the opponent's symbol

char InfinityMinimaxPlayer::opponent_symbol() const {

    return (this->symbol == 'X') ? 'O' : 'X';
}

// Determine how many moves ahead the AI searches

int InfinityMinimaxPlayer::search_depth() const {

    switch (level) {

    case AILevel::EASY:
        return 2;

    case AILevel::MEDIUM:
        return 5;

    default:
        return 8;
    }
}

// Easy AI can intentionally make random mistakes

double InfinityMinimaxPlayer::mistake_chance() const {

    return (level == AILevel::EASY) ? 0.30 : 0.0;
}

// Minimax algorithm

int InfinityMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth_left,
    int ply,
    bool is_maximizing
) const {

    // Check whether AI has won

    if (sim_board.is_win(self_probe)) {
        return 10 - ply;
    }

    // Check whether opponent has won

    if (sim_board.is_win(opp_probe)) {
        return ply - 10;
    }

    // Stop searching when the depth limit is reached

    if (depth_left == 0) {
        return 0;
    }

    if (is_maximizing) {

        int best_score = std::numeric_limits<int>::min();

        for (const auto& move :
             sim_board.get_valid_moves(this->symbol)) {

            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                false
            );

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }

    else {

        int best_score = std::numeric_limits<int>::max();

        for (const auto& move :
             sim_board.get_valid_moves(opponent_symbol())) {

            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                true
            );

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

// Choose the best move for the AI

std::optional<bgf::Move<char>>
InfinityMinimaxPlayer::choose_best_move() {

    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board) {
        return std::nullopt;
    }

    std::unique_ptr<bgf::Board<char>> sim_board =
        board->clone();

    if (!sim_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(this->symbol);

    if (candidates.empty()) {
        return std::nullopt;
    }

    int depth = search_depth();

    int best_score = std::numeric_limits<int>::min();

    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {

        if (!sim_board->update_board(move)) {
            continue;
        }

        int score = minimax(
            *sim_board,
            depth - 1,
            1,
            false
        );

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

    if (best_moves.empty()) {
        return std::nullopt;
    }

    // Choose randomly between equally good moves

    std::uniform_int_distribution<int> dist(
        0,
        static_cast<int>(best_moves.size()) - 1
    );

    return best_moves[dist(rng)];
}

// ==================== InfinityConsoleUI ====================

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
InfinityConsoleUI::setup_players() {
    auto create_player =[this](const std::string& label, char symbol)-> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol
            );
        case bgf::PlayerType::AI: {
            AILevel level = prompt_ai_level(label);
            return std::make_shared<InfinityMinimaxPlayer>(
                name, symbol, level
            );
        }
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name,
                symbol,
                bgf::PlayerType::HUMAN
            );
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

// Get a move from the human player

std::optional<bgf::Move<char>>
InfinityConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n"<< player.get_name()<< " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) ||x < 0 || x > 2 ||y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );
        std::cout << "Invalid input. Please enter two numbers " << "between 0 and 2: ";
    }

    return bgf::Move<char>(
        x,
        y,
        player.get_symbol()
    );
}