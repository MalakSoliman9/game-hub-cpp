#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ------------------------------------------------------------
// Dictionary of valid 3-letter words (loaded once from dic.txt).
// Besides a plain "is this a word?" table, it keeps a second table that answers
// the question the AI needs most:
//     "if a line has two letters and one empty cell, which letters complete a word?"
// ------------------------------------------------------------
class WordDictionary {
private:
    bool word_[26][26][26] = {};
    std::uint32_t completion_[3][26][26] = {}; // [missing position][first known][second known] -> bit mask of letters
    std::size_t count_ = 0;

    void add_word(const std::string& word);

public:
    // Loads dic.txt (tries ".", "..", "../.." and "../../.." relative to the working folder).
    // Throws std::runtime_error with a clear message if the file cannot be found.
    static std::shared_ptr<const WordDictionary> load_shared(const std::string& file_name = "dic.txt");

    bool is_word(char a, char b, char c) const;

    // Letters (as a bit mask, 'A' = bit 0) that complete a word when the cell at `missing`
    // (0, 1 or 2 inside the line) is empty and the other two cells contain `first` then `second`.
    std::uint32_t completions(int missing, char first, char second) const;

    std::size_t size() const { return count_; }
};

// ------------------------------------------------------------
// Word Tic-Tac-Toe board: 3x3 grid, players place ANY letter in an empty cell.
// The first player who makes a valid 3-letter word in a row, column or diagonal wins.
// Words are read left-to-right, top-to-bottom (both diagonals read from the top row).
// ------------------------------------------------------------
class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static const int LINES[8][3][2]; // the 8 lines of the grid, each cell is {row, column}

    std::shared_ptr<const WordDictionary> dictionary;

    char cell_of(int line, int k) const { return board[LINES[line][k][0]][LINES[line][k][1]]; }
    std::uint32_t line_completions(int line) const;

    enum class MoveKind { COMPLETES_WORD, SAFE, GIVES_OPPONENT_A_WIN };
    MoveKind classify_move(int x, int y, char letter) const;

public:
    WordBoard(); // throws std::runtime_error if dic.txt is not found

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // ---- Helpers for the AI (rules live in the board, decisions live in the player) ----

    // True if the player who is about to move can complete a word right now
    bool has_winning_move() const;

    // Every move that completes a word right now
    std::vector<bgf::Move<char>> get_winning_moves() const;

    // Moves that do not complete a word AND do not let the opponent complete one on the next turn.
    // (Meant to be used when the player to move has no winning move.)
    std::vector<bgf::Move<char>> get_safe_moves() const;
};

// ------------------------------------------------------------
// Smart AI with levels. With 26 letters to choose from, perfect play almost always ends in a
// draw, so a win only comes from the opponent running out of SAFE moves (moves that do not
// hand the other player a word) or blundering. The levels:
//   Easy   : takes a win if it sees one, otherwise plays random letters (+ 30% random mistakes)
//   Medium : takes a win, otherwise plays a random SAFE move (+ 15% random mistakes)
//   Hard   : takes a win, otherwise Minimax-searches the SAFE moves and plays the one that
//            leaves the opponent with the FEWEST safe replies (sets traps), never makes mistakes
// ------------------------------------------------------------
class WordMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    int negamax(WordBoard& board, int depth, int alpha, int beta) const;
    std::optional<bgf::Move<char>> search_best_safe_move(WordBoard& board,
        const std::vector<bgf::Move<char>>& safe_moves);
    bgf::Move<char> pick_random(const std::vector<bgf::Move<char>>& moves);

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    WordMinimaxPlayer(std::string name, char symbol, AILevel level = AILevel::HARD);
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
