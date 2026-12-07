#pragma once

#include "BoardGame_Framework.h"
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
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NUMConsoleUI : public bgf::ConsoleUI<int> {
public:
    NUMConsoleUI();

    bgf::PlayerType prompt_player_type(const std::string& player_label);
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};