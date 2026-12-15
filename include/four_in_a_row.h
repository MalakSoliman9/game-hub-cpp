#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';

    int find_lowest_empty_row(int col) const;
    bool check_direction(int start_r, int start_c, int dr, int dc, char sym) const;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI: Minimax + Alpha-Beta pruning + a four-cell-window heuristic.
class FourInARowMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opponent_probe;

    char opponent_symbol() const;
    int search_depth() const;
    int evaluate_board(const bgf::Board<char>& sim_board) const;
    int minimax(bgf::Board<char>& sim_board, int depth_left, int ply,
                bool is_maximizing, int alpha, int beta) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    FourInARowMinimaxPlayer(std::string name, char symbol,
                            AILevel level = AILevel::HARD);
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
private:
    bgf::PlayerType prompt_player_type(const std::string& player_label);

public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
