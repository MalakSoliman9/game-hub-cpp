#include "pyramids_Game.h"
#include <algorithm>   
#include <array>
#include <iostream>
#include <limits>
#include <memory>      
#include <optional>
#include <random>      
#include <string>
#include <utility>  
#include <vector>

// ==================== pyramidsBoard ====================

pyramidsBoard::pyramidsBoard()
    : bgf::Board<char>(3, 5, BLANK) {
        board[0][0]='#';
        board[0][1]='#';
        board[0][3]='#';
        board[0][4]='#';
        board[1][0]='#';
        board[1][4]='#';

}

bool pyramidsBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool pyramidsBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || board[x][y] =='#') {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool pyramidsBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i =0 ; i<3;i++)    //FOR ROWS
    {
        for (int j =0;j<3 ;j++)
        {
         if (board[i][j] == s && board[i][j+1] == s && board[i][j+2] == s) 
            {return true;}
        }
    }
    if ((board[0][2]==s && board[1][1]==s && board[2][0]==s) 
     ||( board[0][2]==s && board[1][3]==s && board[2][4]==s) 
     ||(board[0][2]==s && board[1][2]==s && board[2][2]==s) )
   { return true ;}
   return false ;
}
bool pyramidsBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> pyramidsBoard::clone() const {
    return std::make_unique<pyramidsBoard>(*this);
}

std::vector<bgf::Move<char>> pyramidsBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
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
// =====================================================
//                 pyramidsMinimaxPlayer
// =====================================================

pyramidsMinimaxPlayer::pyramidsMinimaxPlayer(std::string name, char symbol, AIDifficulty difficulty)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
      difficulty(difficulty) {
    
    switch (difficulty) {
    case AIDifficulty::EASY:    max_depth = 1; break;
    case AIDifficulty::HARD:    max_depth = 3; break;
    case AIDifficulty::SO_HARD: max_depth = 9; break;  
    }
}

char pyramidsMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int pyramidsMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe))  return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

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

std::optional<bgf::Move<char>> pyramidsMinimaxPlayer::choose_move() {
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

//========================consoleUI ====================

pyramidsConsoleUI::pyramidsConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
AIDifficulty pyramidsConsoleUI::prompt_difficulty() {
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

std::array<std::shared_ptr<bgf::Player<char>>, 2> pyramidsConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI: {
    AIDifficulty level = prompt_difficulty();
    return std::make_shared<pyramidsMinimaxPlayer>(name, symbol, level);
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

std::optional<bgf::Move<char>> pyramidsConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x (0 to 2) and y (0 to 4) : ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter x (0 to 2) and y (0 to 4): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
