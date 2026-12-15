#include "sus.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>

using namespace std;

namespace {
char normalize_symbol(char ch) {
    char up = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    if (up == 'S' || up == 'U') return up;
    return '\0';
}

AILevel read_ai_level(const string& label) {
    AILevel level = prompt_ai_level(label);
    // prompt_ai_level uses operator>>, while this UI reads human moves with getline.
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return level;
}
}

// ==================== SUSBoard ====================

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

int SUSBoard::count_sus_sequences() const {
    int count = 0;

    // Rows and columns.
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S') ++count;
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S') ++count;
    }

    // Main diagonal and opposite diagonal.
    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S') ++count;
    if (board[0][2] == 'S' && board[1][1] == 'U' && board[2][0] == 'S') ++count;

    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = normalize_symbol(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'S' && sym != 'U') return false;

    int before = count_sus_sequences();
    board[x][y] = sym;
    ++n_moves;
    int after = count_sus_sequences();
    int gained = max(0, after - before);

    if (sym == 'S') s_score += gained;
    else u_score += gained;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = normalize_symbol(move.get_symbol());

    if (!in_bounds(x, y) || board[x][y] != sym || (sym != 'S' && sym != 'U')) {
        return false;
    }

    // Every sequence created by this move disappears when this cell is removed.
    int before = count_sus_sequences();
    board[x][y] = BLANK;
    int after = count_sus_sequences();
    int lost = max(0, before - after);

    if (sym == 'S') s_score -= lost;
    else u_score -= lost;
    --n_moves;
    return true;
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;

    char symbol = normalize_symbol(player.get_symbol());
    if (symbol == 'S') return s_score > u_score;
    if (symbol == 'U') return u_score > s_score;
    return false;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    char symbol = normalize_symbol(player.get_symbol());
    if (symbol == 'S') return s_score < u_score;
    if (symbol == 'U') return u_score < s_score;
    return false;
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return n_moves == 9 && s_score == u_score;
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    char sym = normalize_symbol(symbol);
    if (sym != 'S' && sym != 'U') return moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) moves.emplace_back(i, j, sym);
        }
    }
    return moves;
}

int SUSBoard::score_difference_for(char symbol) const {
    char sym = normalize_symbol(symbol);
    if (sym == 'S') return s_score - u_score;
    if (sym == 'U') return u_score - s_score;
    return 0;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(std::move(name), normalize_symbol(symbol), level) {}

char SUSMinimaxPlayer::opponent_symbol() const {
    return this->symbol == 'S' ? 'U' : 'S';
}

int SUSMinimaxPlayer::search_depth(int remaining_moves) const {
    switch (level) {
    case AILevel::EASY:   return min(2, remaining_moves);
    case AILevel::MEDIUM: return min(5, remaining_moves);
    case AILevel::HARD:   return remaining_moves;
    }
    return remaining_moves;
}

double SUSMinimaxPlayer::mistake_chance() const {
    if (level == AILevel::EASY) return 0.30;
    if (level == AILevel::MEDIUM) return 0.10;
    return 0.0;
}

int SUSMinimaxPlayer::evaluate_board(const SUSBoard& sim_board) const {
    // Positive values favor this AI; negative values favor its opponent.
    return sim_board.score_difference_for(this->symbol) * 100;
}

int SUSMinimaxPlayer::minimax(SUSBoard& sim_board, int depth_left,
                              bool is_maximizing, int alpha, int beta) const {
    if (sim_board.get_n_moves() == 9) return evaluate_board(sim_board);
    if (depth_left == 0) return evaluate_board(sim_board);

    char current_symbol = is_maximizing ? this->symbol : opponent_symbol();
    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);
    if (moves.empty()) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth_left - 1, false, alpha, beta);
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
        int score = minimax(sim_board, depth_left - 1, true, alpha, beta);
        sim_board.undo_move(move);
        best_score = min(best_score, score);
        beta = min(beta, best_score);
        if (beta <= alpha) break;
    }
    return best_score;
}

optional<bgf::Move<char>> SUSMinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board) return nullopt;

    unique_ptr<bgf::Board<char>> base_copy = current_board->clone();
    if (!base_copy) return nullopt;

    auto* sim_board = dynamic_cast<SUSBoard*>(base_copy.get());
    if (!sim_board) return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return nullopt;

    int depth = search_depth(9 - sim_board->get_n_moves());
    int best_score = numeric_limits<int>::min();
    vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        int score = minimax(*sim_board, depth - 1, false,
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

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}

char SUSConsoleUI::prompt_player1_symbol() {
    while (true) {
        cout << "Choose Player 1 symbol (S or U): ";
        string line;
        if (!getline(cin, line)) return 'S';

        istringstream iss(line);
        char ch, extra;
        if (iss >> ch && !(iss >> extra)) {
            char normalized = normalize_symbol(ch);
            if (normalized == 'S' || normalized == 'U') return normalized;
        }
        cout << "Invalid symbol. Please enter S or U (case-insensitive).\n";
    }
}

bgf::PlayerType SUSConsoleUI::prompt_player_type(const string& player_label) {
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

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    string name1 = prompt_player_name("Player 1");
    char symbol1 = prompt_player1_symbol();
    char symbol2 = symbol1 == 'S' ? 'U' : 'S';
    cout << "Player 1 (" << name1 << ") is assigned symbol '" << symbol1 << "'.\n";

    bgf::PlayerType type1 = prompt_player_type("Player 1");
    if (type1 == bgf::PlayerType::RANDOM) {
        players[0] = make_shared<bgf::RandomPlayer<char>>(name1, symbol1);
    } else if (type1 == bgf::PlayerType::AI) {
        AILevel level = read_ai_level("Player 1");
        players[0] = make_shared<SUSMinimaxPlayer>(name1, symbol1, level);
    } else {
        players[0] = make_shared<bgf::Player<char>>(name1, symbol1, bgf::PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2");
    cout << "Player 2 (" << name2 << ") is automatically assigned the remaining symbol '"
         << symbol2 << "'.\n";
    bgf::PlayerType type2 = prompt_player_type("Player 2");
    if (type2 == bgf::PlayerType::RANDOM) {
        players[1] = make_shared<bgf::RandomPlayer<char>>(name2, symbol2);
    } else if (type2 == bgf::PlayerType::AI) {
        AILevel level = read_ai_level("Player 2");
        players[1] = make_shared<SUSMinimaxPlayer>(name2, symbol2, level);
    } else {
        players[1] = make_shared<bgf::Player<char>>(name2, symbol2, bgf::PlayerType::HUMAN);
    }

    return players;
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    char assigned_symbol = normalize_symbol(player.get_symbol());
    while (true) {
        cout << player.get_name() << " (fixed symbol: '" << assigned_symbol
             << "') - enter row (0-2) and col (0-2): ";
        string line;
        if (!getline(cin, line)) return nullopt;

        istringstream iss(line);
        int x, y;
        char extra;
        if (iss >> x >> y && !(iss >> extra)) return bgf::Move<char>(x, y, assigned_symbol);
        cout << "Invalid input. Enter row and col only (e.g., 0 1). Your symbol is fixed as '"
             << assigned_symbol << "'.\n";
    }
}
