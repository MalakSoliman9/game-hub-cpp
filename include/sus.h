#pragma once

#include "BoardGame_Framework.h"
#include "AILevel.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';
    int s_score = 0;
    int u_score = 0;

    int count_sus_sequences() const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_s_score() const { return s_score; }
    int get_u_score() const { return u_score; }
    int score_difference_for(char symbol) const;
};

// Smart AI: depth-limited Minimax with Alpha-Beta pruning.
// Hard searches all remaining moves; Easy and Medium search fewer moves.
class SUSMinimaxPlayer : public LeveledAIPlayer<char> {
private:
    char opponent_symbol() const;
    int search_depth(int remaining_moves) const;
    int evaluate_board(const SUSBoard& sim_board) const;
    int minimax(SUSBoard& sim_board, int depth_left, bool is_maximizing,
                int alpha, int beta) const;

protected:
    std::optional<bgf::Move<char>> choose_best_move() override;
    double mistake_chance() const override;

public:
    SUSMinimaxPlayer(std::string name, char symbol,
                     AILevel level = AILevel::HARD);
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    char prompt_player1_symbol();
    bgf::PlayerType prompt_player_type(const std::string& player_label);

public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
