#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Memory Tic-Tac-Toe: marks are hidden on screen right after being placed.
class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDDEN = '#'; // what the players see for an occupied cell

public:
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // The key override of this game: hides placed marks from the screen
    std::vector<std::vector<char>> get_display_matrix() const override;
};

// Smart AI: Minimax on a cloned copy of the board, but the level controls its MEMORY.
//   Easy   : forgets about half of the hidden marks every turn + 25% random moves
//   Medium : forgets about 10% of the hidden marks every turn
//   Hard   : perfect memory (never forgets, never makes mistakes)
class MemoryMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    bgf::Player<char> self_probe; // used only to ask the board "is this symbol winning?"
    bgf::Player<char> opp_probe;

    char opponent_symbol() const;
    double forget_chance() const;
    int minimax(bgf::Board<char>& sim_board, int ply, bool is_maximizing) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    MemoryMinimaxPlayer(std::string name, char symbol, AILevel level = AILevel::HARD);
};

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
