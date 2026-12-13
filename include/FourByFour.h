#pragma once
#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

enum class AIDifficulty { EASY, HARD, SO_HARD };

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class FourByFourMinimaxPlayer : public bgf::Player<char> {
private:
    AIDifficulty difficulty;
    int max_depth = 1;
    std::mt19937 rng{ std::random_device{}() };

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    FourByFourMinimaxPlayer(std::string name, char symbol, AIDifficulty difficulty);
    std::optional<bgf::Move<char>> choose_move() override;
}


class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
private:
    AIDifficulty prompt_difficulty();   

public:
    FourByFourConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};