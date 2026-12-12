#include "Tictac5_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <cstdint>

namespace {

// The 4 directions a sequence can go: right, down, down-right, down-left
const int DIRECTIONS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

char other_symbol(char s) {
    return (s == 'X') ? 'O' : 'X';
}

// Reads the 3 cells starting at (r, c) going in direction (dr, dc).
// Returns false if the window goes outside the grid.
bool read_window(const std::vector<std::vector<char>>& grid,
    int r, int c, int dr, int dc, char out[3]) {
    int rows = static_cast<int>(grid.size());
    int cols = static_cast<int>(grid[0].size());

    for (int k = 0; k < 3; ++k) {
        int rr = r + k * dr;
        int cc = c + k * dc;
        if (rr < 0 || rr >= rows || cc < 0 || cc >= cols) return false;
        out[k] = grid[rr][cc];
    }
    return true;
}


// Quick static "how promising is this move" score, used only to order the moves
int move_order_score(const std::vector<std::vector<char>>& g, int x, int y, char mover, char other) {
    int score = 0;
    char w[3];
    for (const auto& d : DIRECTIONS) {
        for (int k = 0; k < 3; ++k) {
            if (!read_window(g, x - k * d[0], y - k * d[1], d[0], d[1], w)) continue;
            int own = 0, opp = 0;
            for (int i = 0; i < 3; ++i) {
                if (i == k) continue; // the cell itself (still empty)
                if (w[i] == mover) ++own; else if (w[i] == other) ++opp;
            }
            if (own == 2) score += 10;           // completes a sequence
            else if (opp == 2) score += 8;       // blocks an opponent sequence
            else if (own == 1 && opp == 0) score += 2;
            else if (opp == 1 && own == 0) score += 1;
        }
    }
    return score;
}

std::uint64_t board_key(const std::vector<std::vector<char>>& g) {
    std::uint64_t k = 0;
    for (const auto& row : g)
        for (char c : row) k = k * 3 + (c == 'X' ? 1 : (c == 'O' ? 2 : 0));
    return k;
}

} // namespace

// ==================== Helpers ====================

int tictac5_count_sequences(const std::vector<std::vector<char>>& grid, char symbol) {
    if (grid.empty() || grid[0].empty()) return 0;

    int total = 0;
    char w[3];
    for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
        for (int c = 0; c < static_cast<int>(grid[0].size()); ++c) {
            for (const auto& d : DIRECTIONS) {
                if (read_window(grid, r, c, d[0], d[1], w) &&
                    w[0] == symbol && w[1] == symbol && w[2] == symbol) {
                    ++total;
                }
            }
        }
    }
    return total;
}

int tictac5_count_open_pairs(const std::vector<std::vector<char>>& grid, char symbol) {
    if (grid.empty() || grid[0].empty()) return 0;

    int total = 0;
    char w[3];
    for (int r = 0; r < static_cast<int>(grid.size()); ++r) {
        for (int c = 0; c < static_cast<int>(grid[0].size()); ++c) {
            for (const auto& d : DIRECTIONS) {
                if (!read_window(grid, r, c, d[0], d[1], w)) continue;

                int mine = 0, blanks = 0;
                for (int k = 0; k < 3; ++k) {
                    if (w[k] == symbol) ++mine;
                    else if (w[k] == Tictac5Board::BLANK) ++blanks;
                }
                if (mine == 2 && blanks == 1) ++total;
            }
        }
    }
    return total;
}

// ==================== Tictac5Board ====================

Tictac5Board::Tictac5Board()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool Tictac5Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // The game is over after 24 moves (the last cell stays empty)
    if (n_moves >= MAX_MOVES) return false;
    if (sym != 'X' && sym != 'O') return false;
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool Tictac5Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Nobody wins during the game. The result is decided only when the game ends
// (24 moves), by comparing the number of sequences of both players.

bool Tictac5Board::is_win(const bgf::Player<char>& player) const {
    if (n_moves != MAX_MOVES) return false;
    char s = player.get_symbol();
    return tictac5_count_sequences(board, s) > tictac5_count_sequences(board, other_symbol(s));
}

bool Tictac5Board::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != MAX_MOVES) return false;
    char s = player.get_symbol();
    return tictac5_count_sequences(board, s) < tictac5_count_sequences(board, other_symbol(s));
}

bool Tictac5Board::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != MAX_MOVES) return false;
    char s = player.get_symbol();
    return tictac5_count_sequences(board, s) == tictac5_count_sequences(board, other_symbol(s));
}

std::unique_ptr<bgf::Board<char>> Tictac5Board::clone() const {
    return std::make_unique<Tictac5Board>(*this);
}

std::vector<bgf::Move<char>> Tictac5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) return moves; // game is over

    moves.reserve(rows * columns - n_moves);
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== Tictac5MinimaxPlayer ====================

namespace {
constexpr int WIN_SCORE = 1000;       // final win/lose score (bigger than any heuristic value)
constexpr int SEQUENCE_WEIGHT = 10;   // a completed sequence is worth 10 open pairs

// Level settings (tuned by playing the levels against each other)
constexpr double EASY_MISTAKE = 0.30; // chance that Easy plays a random move
constexpr int EASY_DEPTH = 2;         // Easy looks 2 moves ahead
constexpr int MEDIUM_DEPTH = 3;       // Medium looks 3 moves ahead (4 in the middle game)
constexpr int MEDIUM_EXACT_FROM = 7;  // Medium solves the game completely in the last 7 moves

constexpr int HARD_EXACT_FROM = 14;   // Hard solves the game completely in the last 14 moves
constexpr int HARD_MID_DEPTH = 8;     // ... looks 8 moves ahead when 15-17 moves remain
constexpr int HARD_OPENING_DEPTH = 6; // ... and 6 moves ahead in the opening
}

Tictac5MinimaxPlayer::Tictac5MinimaxPlayer(std::string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(std::move(name), symbol, level) {
}

// Only Easy plays random moves on purpose
double Tictac5MinimaxPlayer::mistake_chance() const {
    return (level == AILevel::EASY) ? EASY_MISTAKE : 0.0;
}

char Tictac5MinimaxPlayer::opponent_symbol() const {
    return other_symbol(this->symbol);
}

// How deep to search. A full search is impossible at the start (24! states),
// so every level searches deeper as the game gets closer to its end.
//   Hard   : deepest search (solves the game completely in the last 14 moves)
//   Medium : shallower search
//   Easy   : only looks 2 moves ahead (+ random mistakes)
int Tictac5MinimaxPlayer::search_depth(int remaining_moves) const {
    switch (level) {
    case AILevel::EASY:
        return std::min(remaining_moves, EASY_DEPTH);
    case AILevel::MEDIUM:
        if (remaining_moves <= MEDIUM_EXACT_FROM) return remaining_moves;
        if (remaining_moves <= 12) return MEDIUM_DEPTH + 1;
        return MEDIUM_DEPTH;
    default: // HARD
        if (remaining_moves <= HARD_EXACT_FROM) return remaining_moves;
        if (remaining_moves <= 17) return HARD_MID_DEPTH;
        return HARD_OPENING_DEPTH;
    }
}

// Heuristic value of a non-final position, from the AI's point of view
int Tictac5MinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const auto& grid = sim_board.get_board_matrix();
    char me = this->symbol;
    char opp = opponent_symbol();

    int sequences = tictac5_count_sequences(grid, me) - tictac5_count_sequences(grid, opp);
    int chances = tictac5_count_open_pairs(grid, me) - tictac5_count_open_pairs(grid, opp);

    return SEQUENCE_WEIGHT * sequences + chances;
}

int Tictac5MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
    int alpha, int beta, bool is_maximizing) const {
    if (sim_board.get_n_moves() == Tictac5Board::MAX_MOVES) {
        bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
        if (sim_board.is_win(self_probe))  return WIN_SCORE + depth;
        if (sim_board.is_lose(self_probe)) return -WIN_SCORE - depth;
        return 0;
    }
    if (depth == 0) return evaluate(sim_board);

    // Transposition table: the same position can be reached by different move orders,
    // so we remember what we already computed for it (a big speed-up).
    const auto& grid = sim_board.get_board_matrix();
    std::uint64_t key = board_key(grid);
    int alpha0 = alpha, beta0 = beta;
    auto it = transposition_table.find(key);
    if (it != transposition_table.end() && it->second.depth >= depth) {
        const TTEntry& e = it->second;
        if (e.flag == 0) return e.value;
        if (e.flag == 1) alpha = std::max(alpha, e.value); else beta = std::min(beta, e.value);
        if (alpha >= beta) return e.value;
    }

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    char other = is_maximizing ? opponent_symbol() : this->symbol;
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty()) return evaluate(sim_board);

    // Best-looking moves first => alpha-beta prunes much more
    std::vector<std::pair<int, int>> order;
    order.reserve(moves.size());
    for (int i = 0; i < (int)moves.size(); ++i)
        order.push_back({ -move_order_score(grid, moves[i].get_x(), moves[i].get_y(), mover, other), i });
    std::sort(order.begin(), order.end());

    int best_score = is_maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& o : order) {
        const auto& move = moves[o.second];
        sim_board.update_board(move);
        int score = minimax(sim_board, depth - 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) { best_score = std::max(best_score, score); alpha = std::max(alpha, best_score); }
        else { best_score = std::min(best_score, score); beta = std::min(beta, best_score); }
        if (alpha >= beta) break;
    }

    TTEntry entry{ depth, best_score, 0 };
    if (best_score <= alpha0) entry.flag = 2;        // upper bound (failed low)
    else if (best_score >= beta0) entry.flag = 1;    // lower bound (failed high)
    transposition_table[key] = entry;
    return best_score;
}

std::optional<bgf::Move<char>> Tictac5MinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    // Work on a private copy so the real game board is never touched
    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    transposition_table.clear();
    int remaining = Tictac5Board::MAX_MOVES - sim_board->get_n_moves();
    int depth = search_depth(remaining);

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves; // all moves tied for the best score

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, depth - 1,
            std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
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

    // Pick randomly among equally good moves so the AI doesn't always play the same game
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}

// ==================== Tictac5ConsoleUI ====================

Tictac5ConsoleUI::Tictac5ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void Tictac5ConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);

    std::cout << "Sequences of three -> X: " << tictac5_count_sequences(matrix, 'X')
        << " | O: " << tictac5_count_sequences(matrix, 'O') << "\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Tictac5ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI: {
            AILevel level = prompt_ai_level(label);
            return std::make_shared<Tictac5MinimaxPlayer>(name, symbol, level);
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

std::optional<bgf::Move<char>> Tictac5ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const int max_index = Tictac5Board::SIZE - 1;
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to " << max_index << "): ";

    while (!(std::cin >> x >> y) || x < 0 || x > max_index || y < 0 || y > max_index) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and " << max_index << ": ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
