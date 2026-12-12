#include "Word_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

inline bool is_upper_letter(char c) { return c >= 'A' && c <= 'Z'; }
inline int idx(char c) { return c - 'A'; }

} // namespace

// ==================== WordDictionary ====================

void WordDictionary::add_word(const std::string& word) {
    int l[3] = { idx(word[0]), idx(word[1]), idx(word[2]) };

    if (!word_[l[0]][l[1]][l[2]]) {
        word_[l[0]][l[1]][l[2]] = true;
        ++count_;
    }

    // For each position that could be the empty one, remember which letter completes the word
    for (int missing = 0; missing < 3; ++missing) {
        int first = (missing == 0) ? 1 : 0;   // the two OTHER positions, in order
        int second = (missing == 2) ? 1 : 2;
        completion_[missing][l[first]][l[second]] |= (1u << l[missing]);
    }
}

std::shared_ptr<const WordDictionary> WordDictionary::load_shared(const std::string& file_name) {
    static std::shared_ptr<const WordDictionary> cached; // loaded only once for the whole program
    if (cached) return cached;

    const char* prefixes[] = { "", "../", "../../", "../../../" };
    std::ifstream in;
    for (const char* prefix : prefixes) {
        in.open(std::string(prefix) + file_name);
        if (in.is_open()) break;
        in.clear();
    }
    if (!in.is_open()) {
        throw std::runtime_error("Could not find '" + file_name +
            "'. Put it in the project folder (next to the .cpp files) or next to the .exe.");
    }

    auto dictionary = std::make_shared<WordDictionary>();
    std::string line;
    while (std::getline(in, line)) {
        std::string word;
        for (char ch : line) {
            if (std::isalpha(static_cast<unsigned char>(ch))) {
                word += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
        }
        if (word.size() == 3) dictionary->add_word(word); // only valid 3-letter words
    }

    if (dictionary->count_ == 0) {
        throw std::runtime_error("'" + file_name + "' does not contain any 3-letter words.");
    }

    cached = dictionary;
    return cached;
}

bool WordDictionary::is_word(char a, char b, char c) const {
    if (!is_upper_letter(a) || !is_upper_letter(b) || !is_upper_letter(c)) return false;
    return word_[idx(a)][idx(b)][idx(c)];
}

std::uint32_t WordDictionary::completions(int missing, char first, char second) const {
    if (!is_upper_letter(first) || !is_upper_letter(second)) return 0;
    return completion_[missing][idx(first)][idx(second)];
}

// ==================== WordBoard ====================

const int WordBoard::LINES[8][3][2] = {
    { {0, 0}, {0, 1}, {0, 2} },  // rows
    { {1, 0}, {1, 1}, {1, 2} },
    { {2, 0}, {2, 1}, {2, 2} },
    { {0, 0}, {1, 0}, {2, 0} },  // columns
    { {0, 1}, {1, 1}, {2, 1} },
    { {0, 2}, {1, 2}, {2, 2} },
    { {0, 0}, {1, 1}, {2, 2} },  // diagonal
    { {0, 2}, {1, 1}, {2, 0} }   // anti-diagonal
};

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK),
    dictionary(WordDictionary::load_shared()) {
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!is_upper_letter(letter)) return false;
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// A word exists on the board => the player who made the last move won
// (the game stops at the first word, so there is never a word before the last move).
bool WordBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;
    for (int line = 0; line < 8; ++line) {
        char a = cell_of(line, 0), b = cell_of(line, 1), c = cell_of(line, 2);
        if (a != BLANK && b != BLANK && c != BLANK && dictionary->is_word(a, b, c)) {
            return true;
        }
    }
    return false;
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

// Every empty cell with every letter (26 moves per empty cell)
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const {
    (void)symbol; // in this game the "symbol" of a move is the letter, chosen by the player
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char letter = 'A'; letter <= 'Z'; ++letter) {
                    moves.emplace_back(i, j, letter);
                }
            }
        }
    }
    return moves;
}

// If the line has exactly one empty cell: the letters that would complete a word there
std::uint32_t WordBoard::line_completions(int line) const {
    int empty_pos = -1;
    int filled = 0;
    for (int k = 0; k < 3; ++k) {
        if (cell_of(line, k) == BLANK) empty_pos = k;
        else ++filled;
    }
    if (filled != 2) return 0;

    int first = (empty_pos == 0) ? 1 : 0;
    int second = (empty_pos == 2) ? 1 : 2;
    return dictionary->completions(empty_pos, cell_of(line, first), cell_of(line, second));
}

bool WordBoard::has_winning_move() const {
    for (int line = 0; line < 8; ++line) {
        if (line_completions(line) != 0) return true;
    }
    return false;
}

std::vector<bgf::Move<char>> WordBoard::get_winning_moves() const {
    std::vector<bgf::Move<char>> moves;

    for (int line = 0; line < 8; ++line) {
        std::uint32_t mask = line_completions(line);
        if (mask == 0) continue;

        for (int k = 0; k < 3; ++k) {
            if (cell_of(line, k) != BLANK) continue;
            for (int letter = 0; letter < 26; ++letter) {
                if (mask & (1u << letter)) {
                    moves.emplace_back(LINES[line][k][0], LINES[line][k][1], static_cast<char>('A' + letter));
                }
            }
        }
    }
    return moves;
}

// What would happen if `letter` was placed in the EMPTY cell (x, y)?
WordBoard::MoveKind WordBoard::classify_move(int x, int y, char letter) const {
    bool gives_win = false;

    for (int line = 0; line < 8; ++line) {
        // Look only at lines that pass through the cell, with the new letter placed
        bool contains_cell = false;
        char l[3];
        for (int k = 0; k < 3; ++k) {
            int r = LINES[line][k][0];
            int c = LINES[line][k][1];
            if (r == x && c == y) {
                contains_cell = true;
                l[k] = letter;
            }
            else {
                l[k] = board[r][c];
            }
        }
        if (!contains_cell) continue;

        int empty_pos = -1;
        int filled = 0;
        for (int k = 0; k < 3; ++k) {
            if (l[k] == BLANK) empty_pos = k;
            else ++filled;
        }

        if (filled == 3) {
            if (dictionary->is_word(l[0], l[1], l[2])) return MoveKind::COMPLETES_WORD;
        }
        else if (filled == 2) {
            // The line now needs ONE more letter: if some letter makes a word, the opponent wins
            int first = (empty_pos == 0) ? 1 : 0;
            int second = (empty_pos == 2) ? 1 : 2;
            if (dictionary->completions(empty_pos, l[first], l[second]) != 0) gives_win = true;
        }
    }

    return gives_win ? MoveKind::GIVES_OPPONENT_A_WIN : MoveKind::SAFE;
}

std::vector<bgf::Move<char>> WordBoard::get_safe_moves() const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) continue;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                if (classify_move(i, j, letter) == MoveKind::SAFE) {
                    moves.emplace_back(i, j, letter);
                }
            }
        }
    }
    return moves;
}

// ==================== WordMinimaxPlayer ====================

namespace {
constexpr double EASY_MISTAKE = 0.30;    // chance that Easy plays a random move
constexpr double MEDIUM_MISTAKE = 0.15;  // chance that Medium plays a random move
constexpr int WIN_SCORE = 10000;         // bigger than any "number of safe moves"

// How many moves Hard looks ahead. 1 = "my move, then count the opponent's safe replies".
// Deeper searches were tested and played WORSE here (they assume a perfect opponent, but
// perfect play is just a draw), and they are much slower: raise it only if you test it.
constexpr int HARD_SEARCH_DEPTH = 1;
}

WordMinimaxPlayer::WordMinimaxPlayer(std::string name, char symbol, AILevel level)
    : LeveledAIPlayer<char>(std::move(name), symbol, level) {
}

double WordMinimaxPlayer::mistake_chance() const {
    switch (level) {
    case AILevel::EASY:   return EASY_MISTAKE;
    case AILevel::MEDIUM: return MEDIUM_MISTAKE;
    default:              return 0.0;
    }
}

bgf::Move<char> WordMinimaxPlayer::pick_random(const std::vector<bgf::Move<char>>& moves) {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(moves.size()) - 1);
    return moves[dist(rng)];
}

// Negamax = Minimax written so that both players use the same code:
// the value is always "how good is this position for the player who is about to move".
int WordMinimaxPlayer::negamax(WordBoard& board, int depth, int alpha, int beta) const {
    // The player to move can complete a word => he wins (faster is better)
    if (board.has_winning_move()) return WIN_SCORE + depth;

    // Board is full and nobody made a word => draw
    if (board.get_n_moves() == 9) return 0;

    std::vector<bgf::Move<char>> moves = board.get_safe_moves();

    // Every move hands the opponent a word => the player to move loses (later is better)
    if (moves.empty()) return -(WIN_SCORE + depth);

    // Search limit reached: the more safe moves the player to move has, the better for him
    if (depth == 0) return static_cast<int>(moves.size());

    int best_score = -std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        board.update_board(move);
        int score = -negamax(board, depth - 1, -beta, -alpha); // the opponent's gain is my loss
        board.undo_move(move);

        best_score = std::max(best_score, score);
        alpha = std::max(alpha, best_score);
        if (alpha >= beta) break; // pruning
    }
    return best_score;
}

// Tries every safe move on the cloned board and keeps the best one.
// With depth 1 the best move is the one that leaves the opponent the fewest safe replies
// (or none at all: then every move of the opponent hands me a word and I win).
std::optional<bgf::Move<char>> WordMinimaxPlayer::search_best_safe_move(WordBoard& board,
    const std::vector<bgf::Move<char>>& safe_moves) {
    int best_score = -std::numeric_limits<int>::max();
    std::vector<bgf::Move<char>> best_moves; // all moves tied for the best score

    for (const auto& move : safe_moves) {
        board.update_board(move);
        int score = -negamax(board, HARD_SEARCH_DEPTH - 1, -std::numeric_limits<int>::max(),
            std::numeric_limits<int>::max());
        board.undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    return pick_random(best_moves);
}

std::optional<bgf::Move<char>> WordMinimaxPlayer::choose_best_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_base = board->clone();
    WordBoard* sim = dynamic_cast<WordBoard*>(sim_base.get());
    if (!sim) return std::nullopt;

    // 1) All levels: complete a word if possible
    std::vector<bgf::Move<char>> wins = sim->get_winning_moves();
    if (!wins.empty()) return pick_random(wins);

    std::vector<bgf::Move<char>> valid = sim->get_valid_moves(this->symbol);
    if (valid.empty()) return std::nullopt;

    // 2) Easy does not think about safety at all
    if (level == AILevel::EASY) return pick_random(valid);

    // 3) Moves that do not hand the opponent a word. If there are none, the game is lost anyway.
    std::vector<bgf::Move<char>> safe = sim->get_safe_moves();
    if (safe.empty()) return pick_random(valid);

    if (level == AILevel::MEDIUM) return pick_random(safe);

    // 4) Hard: pick the safe move that leaves the opponent the fewest safe replies
    return search_best_safe_move(*sim, safe);
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    // The player's symbol is not used in this game: every move carries the LETTER chosen
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI: {
            AILevel level = prompt_ai_level(label);
            return std::make_shared<WordMinimaxPlayer>(name, symbol, level);
        }
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row (0-2), column (0-2) and a letter (example: 1 2 T): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
        !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2) and a letter: ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}
