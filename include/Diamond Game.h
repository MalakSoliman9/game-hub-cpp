#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ==================== DiamondBoard ====================

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    bool is_valid_cell(int x, int y) const;

    bool has_line(
        char symbol,
        int length,
        int dx,
        int dy
    ) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;

    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>>
        get_valid_moves(char symbol) const override;
};


// ==================== DiamondMinimaxPlayer ====================

class DiamondMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;

    char opponent_symbol() const;

    int search_depth() const;

    int evaluate_board(const bgf::Board<char>& sim_board) const;

    int minimax(
        bgf::Board<char>& sim_board,
        int depth_left,
        int ply,
        bool is_maximizing,
        int alpha,
        int beta
    ) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;

    double mistake_chance() const override;

public:
    DiamondMinimaxPlayer(
        std::string name,
        char symbol,
        AILevel level = AILevel::HARD
    );
};


// ==================== DiamondConsoleUI ====================

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(
        const std::vector<std::vector<char>>& matrix
    ) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player
    ) override;
};