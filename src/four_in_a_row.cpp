#include "four_in_a_row.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>

using namespace std;

namespace {
char normalize_xo(char ch) {
    char up = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    if (up == 'X' || up == 'O') return up;
    return '\0';
}

AILevel read_ai_level(const string& label) {
    AILevel level = prompt_ai_level(label);
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return level;
}
}

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard() : bgf::Board<char>(6, 7, BLANK) {}

int FourInARowBoard::find_lowest_empty_row(int col) const {
    if (col < 0 || col >= columns) return -1;
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][col] == BLANK) return row;
    }
    return -1;
}

bool FourInARowBoard::check_direction(int start_r, int start_c,
                                      int dr, int dc, char symbol) const {
    for (int k = 0; k < 4; ++k) {
        int row = start_r + k * dr;
        int col = start_c + k * dc;
        if (!in_bounds(row, col) || board[row][col] != symbol) return false;
    }
    return true;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char symbol = normalize_xo(move.get_symbol());
    if (symbol != 'X' && symbol != 'O') return false;

    int target_row = find_lowest_empty_row(col);
    if (target_row == -1) return false;

    board[target_row][col] = symbol;
    ++n_moves;
    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char symbol = normalize_xo(move.get_symbol());

    // AI-generated moves contain the exact landing row and column.
    if (!in_bounds(row, col) || (symbol != 'X' && symbol != 'O') || board[row][col] != symbol) {
        return false;
    }
    board[row][col] = BLANK;
    --n_moves;
    return true;
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = normalize_xo(player.get_symbol());
    if (symbol != 'X' && symbol != 'O') return false;

    static constexpr int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] != symbol) continue;
            for (const auto& direction : directions) {
                if (check_direction(row, col, direction[0], direction[1], symbol)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == rows * columns;
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    char normalized = normalize_xo(symbol);
    if (normalized != 'X' && normalized != 'O') return moves;

    for (int col = 0; col < columns; ++col) {
        int row = find_lowest_empty_row(col);
        if (row != -1) moves.emplace_back(row, col, normalized);
    }
    return moves;
}

// ==================== FourInARowMinimaxPlayer ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(std::move(name), normalize_xo(symbol), level),
      self_probe(this->name, normalize_xo(symbol), bgf::PlayerType::AI),
      opponent_probe("Opponent", normalize_xo(symbol) == 'X' ? 'O' : 'X',
                     bgf::PlayerType::HUMAN) {}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return this->symbol == 'X' ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::search_depth() const {
    switch (level) {
    case AILevel::EASY:   return 2;
    case AILevel::MEDIUM: return 4;
    case AILevel::HARD:   return 6;
    }
    return 4;
}

double FourInARowMinimaxPlayer::mistake_chance() const {
    if (level == AILevel::EASY) return 0.30;
    if (level == AILevel::MEDIUM) return 0.10;
    return 0.0;
}

int FourInARowMinimaxPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    const auto& matrix = sim_board.get_board_matrix();
    const int weights[5] = {0, 2, 15, 100, 10000};
    int score = 0;

    // Prefer the center column because it participates in more possible winning lines.
    for (int row = 0; row < 6; ++row) {
        if (matrix[row][3] == this->symbol) score += 4;
        else if (matrix[row][3] == opponent_symbol()) score -= 4;
    }

    // Evaluate every possible group of four cells.
    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    for (int row = 0; row < 6; ++row) {
        for (int col = 0; col < 7; ++col) {
            for (const auto& direction : directions) {
                int self_count = 0;
                int opponent_count = 0;
                bool valid = true;

                for (int k = 0; k < 4; ++k) {
                    int r = row + k * direction[0];
                    int c = col + k * direction[1];
                    if (r < 0 || r >= 6 || c < 0 || c >= 7) {
                        valid = false;
                        break;
                    }
                    if (matrix[r][c] == this->symbol) ++self_count;
                    else if (matrix[r][c] == opponent_symbol()) ++opponent_count;
                }

                // A line containing both players cannot become a four-in-a-row.
                if (!valid || (self_count > 0 && opponent_count > 0)) continue;
                if (self_count > 0) score += weights[self_count];
                if (opponent_count > 0) score -= weights[opponent_count];
            }
        }
    }
    return score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& sim_board,
                                    int depth_left, int ply, bool is_maximizing,
                                    int alpha, int beta) const {
    if (sim_board.is_win(self_probe)) return 100000 - ply;
    if (sim_board.is_win(opponent_probe)) return -100000 + ply;
    if (sim_board.is_draw(self_probe)) return 0;
    if (depth_left == 0) return evaluate_board(sim_board);

    char current_symbol = is_maximizing ? this->symbol : opponent_symbol();
    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth_left - 1, ply + 1,
                                false, alpha, beta);
            sim_board.undo_move(move);
            best_score = max(best_score, score);
            alpha = max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }

    int best_score = numeric_limits<int>::max();
    for (const auto& move : moves) {
        if (!sim_board.update_board(move)) continue;
        int score = minimax(sim_board, depth_left - 1, ply + 1,
                            true, alpha, beta);
        sim_board.undo_move(move);
        best_score = min(best_score, score);
        beta = min(beta, best_score);
        if (beta <= alpha) break;
    }
    return best_score;
}

optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, search_depth() - 1, 1, false,
                            numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        } else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    if (best_moves.empty()) return nullopt;
    uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>(3) {}

bgf::PlayerType FourInARowConsoleUI::prompt_player_type(const string& player_label) {
    while (true) {
        cout << "Choose " << player_label << " type:\n"
             << "1. Human\n2. Random Computer\n3. Smart AI\n> ";
        string line;
        if (!getline(cin, line)) return bgf::PlayerType::HUMAN;

        istringstream iss(line);
        int choice;
        char extra;
        if (iss >> choice && !(iss >> extra)) {
            if (choice == 1) return bgf::PlayerType::HUMAN;
            if (choice == 2) return bgf::PlayerType::RANDOM;
            if (choice == 3) return bgf::PlayerType::AI;
        }
        cout << "Invalid choice. Please enter 1, 2 or 3.\n";
    }
}

array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    string name1 = prompt_player_name("Player 1 (X)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");
    if (type1 == bgf::PlayerType::RANDOM) {
        players[0] = make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    } else if (type1 == bgf::PlayerType::AI) {
        AILevel level = read_ai_level("Player 1");
        players[0] = make_shared<FourInARowMinimaxPlayer>(name1, 'X', level);
    } else {
        players[0] = make_shared<bgf::Player<char>>(name1, 'X', bgf::PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2 (O)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");
    if (type2 == bgf::PlayerType::RANDOM) {
        players[1] = make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    } else if (type2 == bgf::PlayerType::AI) {
        AILevel level = read_ai_level("Player 2");
        players[1] = make_shared<FourInARowMinimaxPlayer>(name2, 'O', level);
    } else {
        players[1] = make_shared<bgf::Player<char>>(name2, 'O', bgf::PlayerType::HUMAN);
    }

    return players;
}

optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    char symbol = normalize_xo(player.get_symbol());
    while (true) {
        cout << player.get_name() << " ('" << symbol << "') - enter column (0-6): ";
        string line;
        if (!getline(cin, line)) return nullopt;

        istringstream iss(line);
        int col;
        char extra;
        if (iss >> col && !(iss >> extra) && col >= 0 && col < 7) {
            // update_board uses only the column; x is irrelevant for a human placement.
            return bgf::Move<char>(0, col, symbol);
        }
        cout << "Invalid column. Enter a single number from 0 to 6.\n";
    }
}
