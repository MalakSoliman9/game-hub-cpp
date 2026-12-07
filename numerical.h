#pragma once
 
#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <vector>
         //      =================BOARD===============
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
        //       =================CONSOLEUI=================