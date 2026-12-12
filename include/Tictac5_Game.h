#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

// 5x5 Tic-Tac-Toe: play until only ONE cell is left empty (24 moves).
// The player with the most three-in-a-row sequences wins.
class Tictac5Board : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr int SIZE = 5;
    static constexpr int MAX_MOVES = 24; // 12 moves for each player

    Tictac5Board();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Helpers that work on any grid (shared by the Board, the AI and the UI)

// Number of three-in-a-row sequences of `symbol` (overlapping ones all count:
// 4 in a row = 2 sequences, 5 in a row = 3 sequences).
int tictac5_count_sequences(const std::vector<std::vector<char>>& grid, char symbol);

// Number of "open pairs": 3-cell windows with two `symbol` marks and one blank
// (one more move completes a sequence). Used by the AI heuristic.
int tictac5_count_open_pairs(const std::vector<std::vector<char>>& grid, char symbol);

// Smart AI: depth-limited Minimax + Alpha-Beta pruning + heuristic evaluation.
// The level controls how deep it searches (and Easy also makes random mistakes).
// Hard cannot be "unbeatable" here (the game is too big to solve from the start),
// but it solves the last 14 moves exactly.
class Tictac5MinimaxPlayer : public LeveledAIPlayer<char> {
private:
    // Transposition table entry: flag 0 = exact value, 1 = lower bound, 2 = upper bound
    struct TTEntry { int depth; int value; int flag; };
    mutable std::unordered_map<std::uint64_t, TTEntry> transposition_table;

    char opponent_symbol() const;
    int search_depth(int remaining_moves) const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    Tictac5MinimaxPlayer(std::string name, char symbol, AILevel level = AILevel::HARD);
};

class Tictac5ConsoleUI : public bgf::ConsoleUI<char> {
public:
    Tictac5ConsoleUI();

    // Prints the grid and then the current score of both players
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
