#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::vector<bgf::Move<char>> move_history;

    char winning_symbol = BLANK;
    struct Snapshot {
        std::vector<std::vector<char>> board;
        std::vector<bgf::Move<char>> history;
        int n_moves;
        char winner;
    };
    std::vector<Snapshot> undo_stack;
    bool simulation_mode = false;
    bool has_winning_line(char symbol) const;
public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class InfinityMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;

    char opponent_symbol() const;
    int search_depth() const;

    int minimax(
        bgf::Board<char>& sim_board,
        int depth_left,
        int ply,
        bool is_maximizing
    ) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    InfinityMinimaxPlayer(
        std::string name,
        char symbol,
        AILevel level = AILevel::HARD
    );
};


class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};
