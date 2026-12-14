#include "Diamond Game.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>

// ==================== Helper Function ====================

// Check whether a cell belongs to the diamond shape.
namespace {
    bool is_diamond_cell(int row, int col) {
        if (row < 0 || row >= 7 || col < 0 || col >= 7) {
            return false;
        }

        return std::abs(row - 3) + std::abs(col - 3) <= 3;
    }
}


// ==================== DiamondBoard ====================

// Constructor
DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {
}


// Check if a cell is inside the diamond
bool DiamondBoard::is_valid_cell(int x, int y) const {
    return in_bounds(x, y) && is_diamond_cell(x, y);
}


// Update the board
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    // Check whether the cell belongs to the diamond
    if (!is_valid_cell(x, y)) {
        return false;
    }

    // Check whether the cell is empty
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;

    return true;
}


// Undo a move
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_valid_cell(x, y)) {
        return false;
    }

    if (board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;

    return true;
}


// Check for a continuous line
bool DiamondBoard::has_line(
    char symbol,
    int length,
    int dx,
    int dy
) const {

    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 7; ++j) {

            bool complete = true;

            for (int k = 0; k < length; ++k) {

                int x = i + k * dx;
                int y = j + k * dy;

                if (!is_valid_cell(x, y) || board[x][y] != symbol) {
                    complete = false;
                    break;
                }
            }

            if (complete) {
                return true;
            }
        }
    }

    return false;
}


// Check the winning condition
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    // Horizontal, vertical, diagonal, and opposite diagonal
    const int dx[4] = { 0, 1, 1, 1 };
    const int dy[4] = { 1, 0, 1, -1 };

    bool has_three[4] = {};
    bool has_four[4] = {};

    // Check for lines of 3 and lines of 4
    for (int i = 0; i < 4; ++i) {
        has_three[i] = has_line(symbol, 3, dx[i], dy[i]);
        has_four[i] = has_line(symbol, 4, dx[i], dy[i]);
    }

    // The two lines must be in different directions
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {

            if (i != j && has_three[i] && has_four[j]) {
                return true;
            }
        }
    }

    return false;
}


// Check for a draw
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}


// Clone the board
std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}


// Get all empty valid cells
std::vector<bgf::Move<char>>
DiamondBoard::get_valid_moves(char symbol) const {

    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {

            if (is_valid_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}


// ==================== DiamondMinimaxPlayer ====================

DiamondMinimaxPlayer::DiamondMinimaxPlayer(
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


// Get opponent's symbol
char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->get_symbol() == 'X') ? 'O' : 'X';
}


// Determine search depth based on AI level
int DiamondMinimaxPlayer::search_depth() const {
    switch (this->level) {
    case AILevel::EASY:
        return 2;

    case AILevel::MEDIUM:
        return 3;

    case AILevel::HARD:
        return 4;

    default:
        return 2;
    }
}


// Evaluate the current board
int DiamondMinimaxPlayer::evaluate_board(
    const bgf::Board<char>& sim_board
) const {

    auto matrix = sim_board.get_board_matrix();

    const int dx[4] = { 0, 1, 1, 1 };
    const int dy[4] = { 1, 0, 1, -1 };

    const int weights[2][5] = {
        { 0, 2, 12, 80, 0 },
        { 0, 1, 8, 40, 300 }
    };

    int score = 0;

    // Evaluate lines of 3 and lines of 4
    for (int line_index = 0; line_index < 2; ++line_index) {

        int length = (line_index == 0) ? 3 : 4;

        for (int d = 0; d < 4; ++d) {

            for (int i = 0; i < 7; ++i) {
                for (int j = 0; j < 7; ++j) {

                    int self_count = 0;
                    int opponent_count = 0;
                    bool valid = true;

                    for (int k = 0; k < length; ++k) {

                        int x = i + k * dx[d];
                        int y = j + k * dy[d];

                        // The whole line must be inside the diamond
                        if (!is_diamond_cell(x, y)) {
                            valid = false;
                            break;
                        }

                        if (matrix[x][y] == this->get_symbol()) {
                            ++self_count;
                        }
                        else if (matrix[x][y] == opponent_symbol()) {
                            ++opponent_count;
                        }
                    }

                    // Ignore invalid lines or lines containing both symbols
                    if (!valid || (self_count > 0 && opponent_count > 0)) {
                        continue;
                    }

                    if (self_count > 0) {
                        score += weights[line_index][self_count];
                    }

                    if (opponent_count > 0) {
                        score -= weights[line_index][opponent_count];
                    }
                }
            }
        }
    }

    return score;
}


// Minimax with Alpha-Beta Pruning
int DiamondMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth_left,
    int ply,
    bool is_maximizing,
    int alpha,
    int beta
) const {

    if (sim_board.is_win(self_probe)) {
        return 10000 - ply;
    }

    if (sim_board.is_win(opp_probe)) {
        return -10000 + ply;
    }

    if (sim_board.is_draw(self_probe)) {
        return 0;
    }

    if (depth_left == 0) {
        return evaluate_board(sim_board);
    }

    if (is_maximizing) {

        int best_score = std::numeric_limits<int>::min();

        auto moves = sim_board.get_valid_moves(this->get_symbol());

        for (const auto& move : moves) {

            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                false,
                alpha,
                beta
            );

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }

    else {

        int best_score = std::numeric_limits<int>::max();

        auto moves = sim_board.get_valid_moves(opponent_symbol());

        for (const auto& move : moves) {

            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                true,
                alpha,
                beta
            );

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);

            if (beta <= alpha) {
                break;
            }
        }

        return best_score;
    }
}


// Choose the best move
std::optional<bgf::Move<char>>
DiamondMinimaxPlayer::choose_best_move() {

    auto board_ptr = this->get_board_ptr();

    if (!board_ptr) {
        return std::nullopt;
    }

    auto sim_board = board_ptr->clone();

    if (!sim_board) {
        return std::nullopt;
    }

    auto moves = sim_board->get_valid_moves(this->get_symbol());

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();

    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : moves) {

        if (!sim_board->update_board(move)) {
            continue;
        }

        int score = minimax(
            *sim_board,
            search_depth() - 1,
            1,
            false,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max()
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

    std::uniform_int_distribution<int> dist(
        0,
        static_cast<int>(best_moves.size()) - 1
    );

    return best_moves[dist(this->rng)];
}


// Determine mistake chance based on AI level
double DiamondMinimaxPlayer::mistake_chance() const {
    switch (this->level) {
    case AILevel::EASY:
        return 0.30;

    case AILevel::MEDIUM:
        return 0.10;

    case AILevel::HARD:
        return 0.0;

    default:
        return 0.0;
    }
}


// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(7) {
}


// Display the diamond board

void DiamondConsoleUI::display_board_matrix(
    const std::vector<std::vector<char>>& matrix
) const {
    if (matrix.size() != 7) return;

    std::cout << "\n";

    // Print column coordinates
    std::cout << "    ";

    for (int col = 0; col < 7; ++col) {
        std::cout << "  " << col << "   ";
    }

    std::cout << "\n";

    // Print row coordinates and board cells
    for (int row = 0; row < 7; ++row) {

        // Print row number
        std::cout << " " << row << "  ";

        int start_col = std::abs(row - 3);
        int end_col = 6 - start_col;

        for (int col = 0; col < 7; ++col) {

            if (col >= start_col && col <= end_col) {
                std::cout << "[ " << matrix[row][col] << " ] ";
            }
            else {
                std::cout << "      ";
            }
        }

        std::cout << "\n";
    }

    std::cout << "\n";
    std::cout << "Enter your move as: row column\n";
}


// Set up the two players
std::array<std::shared_ptr<bgf::Player<char>>, 2>
DiamondConsoleUI::setup_players() {

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {

        char symbol = (i == 0) ? 'X' : 'O';

        std::string name;
        int choice;

        std::cout << "\nEnter Player " << i + 1 << " name: ";
        std::cin >> name;

        std::cout << "\nChoose player type for " << name << ":\n";
        std::cout << "1. Human\n";
        std::cout << "2. Random Computer\n";
        std::cout << "3. Smart AI\n";
        std::cout << "Your choice: ";

        while (!(std::cin >> choice) || choice < 1 || choice > 3) {

            std::cout << "Invalid choice. Enter 1, 2 or 3: ";

            std::cin.clear();

            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(),
                '\n'
            );
        }

        if (choice == 1) {

            players[i] = std::make_shared<bgf::Player<char>>(
                name,
                symbol,
                bgf::PlayerType::HUMAN
            );
        }

        else if (choice == 2) {

            players[i] = std::make_shared<bgf::RandomPlayer<char>>(
                name,
                symbol
            );
        }

        else {

            AILevel level = prompt_ai_level(name);

            players[i] = std::make_shared<DiamondMinimaxPlayer>(
                name,
                symbol,
                level
            );
        }
    }

    return players;
}


// Get a human move
std::optional<bgf::Move<char>>
DiamondConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {

    int row, col;

    std::cout << "\n"
              << player.get_name()
              << " (" << player.get_symbol()
              << "), enter your move.\n";

    std::cout << "Enter row and column (0-6): ";

    while (
        !(std::cin >> row >> col) ||
        !is_diamond_cell(row, col)
    ) {

        std::cout << "Invalid position. Choose a cell inside the diamond.\n";
        std::cout << "Enter row and column (0-6): ";

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );
    }

    return bgf::Move<char>(
        row,
        col,
        player.get_symbol()
    );
}
