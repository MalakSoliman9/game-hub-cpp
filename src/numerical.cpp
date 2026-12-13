
#include "numerical.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
#include <cmath>

using namespace std;

// ==================== NUMBoard ====================

NUMBoard::NUMBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NUMBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (sym < 1 || sym > 9 || used_numbers[sym]) {
        return false;
    }

    if (n_moves % 2 == 0) {
        if (sym % 2 == 0) {
            return false;
        }
    }
    else {
        if (sym % 2 != 0) {
            return false;
        }
    }

    board[x][y] = sym;
    used_numbers[sym] = true;
    ++n_moves;

    return true;
}

// Undo a move and restore the board state

bool NUMBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (!in_bounds(x, y)) {
        return false;
    }

    if (sym < 1 || sym > 9) {
        return false;
    }

    if (board[x][y] != sym || !used_numbers[sym]) {
        return false;
    }

    board[x][y] = BLANK;
    used_numbers[sym] = false;
    --n_moves;

    return true;
}

// Create an independent copy of the board

unique_ptr<bgf::Board<int>> NUMBoard::clone() const {
    return make_unique<NUMBoard>(*this);
}

bool NUMBoard::is_win(const bgf::Player<int>& player) const {
    (void)player;

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] != BLANK &&
             board[i][1] != BLANK &&
             board[i][2] != BLANK &&
             board[i][0] + board[i][1] + board[i][2] == 15) ||

            (board[0][i] != BLANK &&
             board[1][i] != BLANK &&
             board[2][i] != BLANK &&
             board[0][i] + board[1][i] + board[2][i] == 15)) {

            return true;
        }
    }

    if ((board[0][0] != BLANK &&
         board[1][1] != BLANK &&
         board[2][2] != BLANK &&
         board[0][0] + board[1][1] + board[2][2] == 15) ||

        (board[0][2] != BLANK &&
         board[1][1] != BLANK &&
         board[2][0] != BLANK &&
         board[0][2] + board[1][1] + board[2][0] == 15)) {

        return true;
    }

    return false;
}

bool NUMBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<bgf::Move<int>> NUMBoard::get_valid_moves(int symbol) const {
    (void)symbol;

    vector<bgf::Move<int>> moves;

    bool need_odd = (n_moves % 2 == 0);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {

            if (board[i][j] == BLANK) {

                for (int num = 1; num <= 9; ++num) {

                    if (!used_numbers[num] &&
                        ((num % 2 != 0) == need_odd)) {

                        moves.emplace_back(i, j, num);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== NUMMinimaxPlayer ====================

NUMMinimaxPlayer::NUMMinimaxPlayer(
    string name,
    int symbol,
    AILevel level
)
    : LeveledAIPlayer<int>(name, symbol, level) {
}

// Search depth depends on difficulty

int NUMMinimaxPlayer::search_depth() const {
    switch (level) {
    case AILevel::EASY:
        return 2;

    case AILevel::MEDIUM:
        return 3;

    case AILevel::HARD:
        return 4;
    }

    return 4;
}

// Evaluate the current board position

double NUMMinimaxPlayer::evaluate_board(
    const bgf::Board<int>& current_board
) const {

    const auto& matrix = current_board.get_board_matrix();

    bool used[10] = { false };

    int moves_count = current_board.get_n_moves();

    // Find all numbers that have already been used

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {

            int value = matrix[i][j];

            if (value >= 1 && value <= 9) {
                used[value] = true;
            }
        }
    }

    // All possible winning lines

    const int lines[8][3][2] = {
        {{0,0}, {0,1}, {0,2}},
        {{1,0}, {1,1}, {1,2}},
        {{2,0}, {2,1}, {2,2}},

        {{0,0}, {1,0}, {2,0}},
        {{0,1}, {1,1}, {2,1}},
        {{0,2}, {1,2}, {2,2}},

        {{0,0}, {1,1}, {2,2}},
        {{0,2}, {1,1}, {2,0}}
    };

    // Determine whose turn is next

    bool ai_turn = (moves_count % 2 == 0)
        ? (this->symbol % 2 != 0)
        : (this->symbol % 2 == 0);

    double score = 0;

    for (int i = 0; i < 8; ++i) {

        int sum = 0;
        int occupied = 0;

        for (int j = 0; j < 3; ++j) {

            int x = lines[i][j][0];
            int y = lines[i][j][1];

            if (matrix[x][y] != 0) {
                sum += matrix[x][y];
                ++occupied;
            }
        }

        // Two numbers are already placed.
        // Check whether the remaining number can complete 15.

        if (occupied == 2) {

            int required = 15 - sum;

            if (required >= 1 && required <= 9 && !used[required]) {

                bool required_odd = (required % 2 != 0);
                bool next_needs_odd = (moves_count % 2 == 0);

                if (required_odd == next_needs_odd) {

                    if (ai_turn) {
                        score += 500;
                    }
                    else {
                        score -= 500;
                    }
                }
            }
        }

        // One number is placed.
        // Check whether the remaining two numbers could complete 15.

        else if (occupied == 1) {

            int required_sum = 15 - sum;

            bool possible = false;

            bool first_needs_odd = (moves_count % 2 == 0);

            for (int a = 1; a <= 9 && !possible; ++a) {

                if (used[a]) {
                    continue;
                }

                if ((a % 2 != 0) != first_needs_odd) {
                    continue;
                }

                for (int b = 1; b <= 9; ++b) {

                    if (used[b] || a == b) {
                        continue;
                    }

                    if ((b % 2 != 0) == first_needs_odd) {
                        continue;
                    }

                    if (a + b == required_sum) {
                        possible = true;
                        break;
                    }
                }
            }

            if (possible) {

                if (ai_turn) {
                    score += 20;
                }
                else {
                    score -= 20;
                }
            }
        }
    }

    return score;
}

// Minimax with Alpha-Beta Pruning

double NUMMinimaxPlayer::minimax(
    bgf::Board<int>& current_board,
    int depth,
    double alpha,
    double beta,
    bool is_maximizing,
    int ply
) const {

    bgf::Player<int> probe(
        "Probe",
        this->symbol,
        bgf::PlayerType::HUMAN
    );

    // Check winning state first

    if (current_board.is_win(probe)) {

        // If the opponent is next, AI made the winning move

        if (!is_maximizing) {
            return 10000 - ply;
        }

        // If AI is next, opponent made the winning move

        return -10000 + ply;
    }

    if (current_board.is_draw(probe)) {
        return 0;
    }

    if (depth == 0) {
        return evaluate_board(current_board);
    }

    vector<bgf::Move<int>> moves =
        current_board.get_valid_moves(this->symbol);

    if (moves.empty()) {
        return 0;
    }

    if (is_maximizing) {

        double best_score = -numeric_limits<double>::infinity();

        for (const auto& move : moves) {

            if (!current_board.update_board(move)) {
                continue;
            }

            double score = minimax(
                current_board,
                depth - 1,
                alpha,
                beta,
                false,
                ply + 1
            );

            current_board.undo_move(move);

            best_score = max(best_score, score);

            alpha = max(alpha, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }

    else {

        double best_score = numeric_limits<double>::infinity();

        for (const auto& move : moves) {

            if (!current_board.update_board(move)) {
                continue;
            }

            double score = minimax(
                current_board,
                depth - 1,
                alpha,
                beta,
                true,
                ply + 1
            );

            current_board.undo_move(move);

            best_score = min(best_score, score);

            beta = min(beta, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }
}

// Choose the best move for the AI

optional<bgf::Move<int>> NUMMinimaxPlayer::choose_best_move() {

    const bgf::Board<int>* original_board = this->get_board_ptr();

    if (!original_board) {
        return {};
    }

    unique_ptr<bgf::Board<int>> simulated_board =
        original_board->clone();

    if (!simulated_board) {
        return {};
    }

    vector<bgf::Move<int>> moves =
        simulated_board->get_valid_moves(this->symbol);

    if (moves.empty()) {
        return {};
    }

    double best_score = -numeric_limits<double>::infinity();

    optional<bgf::Move<int>> best_move;

    int depth = search_depth();

    double alpha = -numeric_limits<double>::infinity();
    double beta = numeric_limits<double>::infinity();

    for (const auto& move : moves) {

        if (!simulated_board->update_board(move)) {
            continue;
        }

        double score = minimax(
            *simulated_board,
            depth - 1,
            alpha,
            beta,
            false,
            1
        );

        simulated_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }

        alpha = max(alpha, best_score);
    }

    return best_move;
}

// ==================== NUMConsoleUI ====================

NUMConsoleUI::NUMConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}


bgf::PlayerType NUMConsoleUI::prompt_player_type(
    const string& player_label
) {

    while (true) {

        cout << "Choose " << player_label << " type:\n"
             << "1. Human\n"
             << "2. Random Computer\n"
             << "3. Smart AI\n"
             << "> ";

        string line;

        if (!getline(cin, line)) {
            return bgf::PlayerType::HUMAN;
        }

        istringstream iss(line);

        int choice;
        char extra;

        if (iss >> choice && !(iss >> extra)) {

            if (choice == 1) {
                return bgf::PlayerType::HUMAN;
            }

            if (choice == 2) {
                return bgf::PlayerType::RANDOM;
            }

            if (choice == 3) {
                return bgf::PlayerType::AI;
            }
        }

        cout << "Invalid choice. Please enter 1, 2, or 3.\n";
    }
}

array<shared_ptr<bgf::Player<int>>, 2>
NUMConsoleUI::setup_players() {

    array<shared_ptr<bgf::Player<int>>, 2> players;

    // Player 1 uses odd numbers

    string name1 = prompt_player_name(
        "Player 1 (Odd: 1, 3, 5, 7, 9)"
    );

    bgf::PlayerType type1 = prompt_player_type("Player 1");

    if (type1 == bgf::PlayerType::RANDOM) {

        players[0] = make_shared<bgf::RandomPlayer<int>>(
            name1, 1
        );
    }

    else if (type1 == bgf::PlayerType::AI) {

        AILevel level = prompt_ai_level("Player 1");

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );

        players[0] = make_shared<NUMMinimaxPlayer>(
            name1, 1, level
        );
    }

    else {

        players[0] = make_shared<bgf::Player<int>>(
            name1, 1, bgf::PlayerType::HUMAN
        );
    }


    // Player 2 uses even numbers

    string name2 = prompt_player_name(
        "Player 2 (Even: 2, 4, 6, 8)"
    );

    bgf::PlayerType type2 = prompt_player_type("Player 2");

    if (type2 == bgf::PlayerType::RANDOM) {

        players[1] = make_shared<bgf::RandomPlayer<int>>(
            name2, 2
        );
    }

    else if (type2 == bgf::PlayerType::AI) {

        AILevel level = prompt_ai_level("Player 2");

        cin.ignore(
            numeric_limits<streamsize>::max(),
            '\n'
        );

        players[1] = make_shared<NUMMinimaxPlayer>(
            name2, 2, level
        );
    }

    else {

        players[1] = make_shared<bgf::Player<int>>(
            name2, 2, bgf::PlayerType::HUMAN
        );
    }

    return players;
}


optional<bgf::Move<int>>
NUMConsoleUI::get_human_move(const bgf::Player<int>& player) {

    string parity_hint = (player.get_symbol() % 2 != 0)
        ? "odd (1, 3, 5, 7, 9)"
        : "even (2, 4, 6, 8)";

    while (true) {

        cout << player.get_name()
             << " - enter row (0-2), col (0-2), and "
             << parity_hint << " number: ";

        string line;

        if (!getline(cin, line)) {
            return {};
        }

        istringstream iss(line);

        int x, y, num;
        char extra;

        if (iss >> x >> y >> num && !(iss >> extra)) {
            return bgf::Move<int>(x, y, num);
        }

        cout << "Invalid input format. "
             << "Please enter three integers separated by spaces "
             << "like (0 0 1).\n";
    }
}