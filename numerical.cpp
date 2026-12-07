#include "numerical.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== Board ====================

NUMBoard::NUMBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NUMBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym < 1 || sym > 9 || used_numbers[sym]) {
        return false;
    }
    if (n_moves %2==0)
    {
        if( sym %2==0){
        return false;}
    }
    if (n_moves %2!=0)
    {
        if (sym %2!=0){return false ;}
        
    }

    board[x][y] = sym;
    used_numbers[sym] = true;
    ++n_moves;
    return true;
}

bool NUMBoard::is_win(const bgf::Player<int>& player) const {
    
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] !=BLANK && board[i][1] !=BLANK && board[i][2] !=BLANK && board[i][0]+board[i][1]+board[i][2]==15 ) ||
            (board[0][i] !=BLANK && board[1][i] !=BLANK && board[2][i] !=BLANK && board[0][i]+board[1][i]+board[2][i]==15) {
            return true;
        }
    }

    if((board[0][0] !=BLANK && board[1][1] !=BLANK && board[2][2] !=BLANK && board[0][0]+board[1][1]+board[2][2]==15) ||
        (board[0][2] !=BLANK && board[1][1] !=BLANK && board[2][0] !=BLANK && board[0][2]+board[1][1]+board[2][0]==15)){
            return true;
        } 
        return false;
        
}

bool NUMBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NUMBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

            //=========================consoleUI===========================