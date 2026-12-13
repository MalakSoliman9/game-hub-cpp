#include "FourByFour_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>
#include<memory>
#include<string>
#include <random>
#include <utility>
#include <optinal>
#include <vector>

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
      
        for (int j =0 ; j<4;j++){
            if (j%2==0)
        {
            board[0][j]='O';
            board[3][j]='X';
        }
        else{
            board[0][j]='X';
            board[3][j]='O';}

        }
      }


bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    
    if (!move.has_origin()) {
        return false;
    }
    int fromX = move.get_from_x().value();
    int fromY = move.get_from_y().value();

    if (!in_bounds(fromX, fromY)) {
        return false;
    }

    if (board[fromX][fromY] == BLANK) {
        return false;
    }
    if (board[fromX][fromY] != move.get_symbol()) {
        return false;
    }

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;}

    if (abs(x-fromX) + abs(y-fromY)!=1 ){
            return false;
        }


    board[x][y] = sym;
    board[fromX][fromY]=BLANK;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {

      if (!move.has_origin()) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    int fromX = move.get_from_x().value();
    int fromY = move.get_from_y().value();

    if (!in_bounds(x, y) || !in_bounds(fromX, fromY)) {
        return false;
    }
    if (board[x][y] != move.get_symbol()) {
        return false;
    }
    if (board[fromX][fromY] != BLANK) {
        return false;
    }

    board[fromX][fromY] = move.get_symbol();
    board[x][y] = BLANK;
    --n_moves;
    return true;
    
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i <4; ++i) {   //row condition
        for (int j =0; j<2 ; j++){
            if (board[i][j]==s && board[i][j+1]==s && board[i][j+2]==s  )
               { return true;}
        }
    }
    for (int i =0; i<2 ; i++){   // coloumn condition
        for (int j=0; j <4 ;j++){
            if (board[i][j]==s && board[i+1][j]==s && board[i+2][j]==s)
            {return true ;}
        }
    }
    for (int i=0 ; i<2;i++){          //main diagonal
        for (int j =0 ; j<2;j++){
            if (board[i][j]==s && board[i+1][j+1]==s && board[i+2][j+2]==s )
            {return true;}

        }
    }
    for (int i = 0; i < 2; i++) {    //reverse diagonal
        for (int j = 2; j < 4; j++) {
        if (board[i][j] == s && board[i+1][j-1] == s && board[i+2][j-2] == s) 
            {return true;}
        
    }
}
    return false ;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {     //draw
    return n_moves >=50 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>>FourByFourBoard::clone() const {    //clone
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {   //get_valid moves
    std::vector<bgf::Move<char>> moves; 

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {

        
            if (board[i][j] == symbol) {

                if (in_bounds(i - 1, j) && board[i - 1][j] == BLANK) {
                    moves.emplace_back(i - 1, j, symbol, i, j);
                }
                if (in_bounds(i + 1, j) && board[i + 1][j] == BLANK) {
                    moves.emplace_back(i + 1, j, symbol, i, j);
                }
                if (in_bounds(i, j - 1) && board[i][j - 1] == BLANK) {
                    moves.emplace_back(i, j - 1, symbol, i, j);
                }
                if (in_bounds(i, j + 1) && board[i][j + 1] == BLANK) {
                    moves.emplace_back(i, j + 1, symbol, i, j);
                }
            }
        }
    }
    return moves;


}

//================================minimaxplayer=============================
FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol, AIDifficulty difficulty)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      difficulty(difficulty) {

    switch (difficulty) {
    case AIDifficulty::EASY:    max_depth = 1; break;
    case AIDifficulty::HARD:    max_depth = 2; break;
    case AIDifficulty::SO_HARD: max_depth = 4; break;
    }
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe))  return depth - 10;

    
    if (depth >= max_depth) return 0;

    char current = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current);

    
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;   

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        } else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    
    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}
// ==================== XOConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
AIDifficulty FourByFourConsoleUI::prompt_difficulty() {
    std::cout << "Choose AI difficulty:\n"
              << "1. Easy\n"
              << "2. Hard\n"
              << "3. So Hard\n> ";
    int choice = 1;
    while (!(std::cin >> choice) || choice < 1 || choice > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }
    if (choice == 2) return AIDifficulty::HARD;
    if (choice == 3) return AIDifficulty::SO_HARD;
    return AIDifficulty::EASY;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
       case bgf::PlayerType::AI: {
            AIDifficulty level = prompt_difficulty();
              return std::make_shared<FourByFourMinimaxPlayer>(name, symbol, level);
}
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    int a,b ;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter fromX,fromY of the token you want to move (0 to 3): ......enter toX ,toY of your next move (0 to 3)";

    while (!(std::cin >>a>>b >>x >> y) || x < 0 || x > 3 || y < 0 || y > 3 || a<0 || a>3 || b<0 || b>3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol() , a , b);
}


