
#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class NUMBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    std::array<bool, 10> used_numbers{false};

public:
    NUMBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    std::unique_ptr<bgf::Board<int>> clone() const override;

    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};


class NUMMinimaxPlayer : public LeveledAIPlayer<int> {
private:
    int search_depth() const;

    double evaluate_board(const bgf::Board<int>& board) const;

    double minimax(
        bgf::Board<int>& board,
        int depth,
        double alpha,
        double beta,
        bool is_maximizing,
        int ply
    ) const;

protected:
    std::optional<bgf::Move<int>> choose_best_move() override;

public:
    NUMMinimaxPlayer(
        std::string name,
        int symbol,
        AILevel level
    );
};


class NUMConsoleUI : public bgf::ConsoleUI<int> {
public:
    NUMConsoleUI();

    bgf::PlayerType prompt_player_type(const std::string& player_label);

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;

    std::optional<bgf::Move<int>> get_human_move(
        const bgf::Player<int>& player
    ) override;
};
