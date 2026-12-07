#include "numerical.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>

using namespace std;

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
    if (n_moves % 2 == 0) {
        if (sym % 2 == 0) {
            return false;
        }
    } else {
        if (sym % 2 != 0) {
            return false;
        }
    }

    board[x][y] = sym;
    used_numbers[sym] = true;
    ++n_moves;
    return true;
}

bool NUMBoard::is_win(const bgf::Player<int>& player) const {
    (void)player;

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] != BLANK && board[i][1] != BLANK && board[i][2] != BLANK &&
             board[i][0] + board[i][1] + board[i][2] == 15) ||
            (board[0][i] != BLANK && board[1][i] != BLANK && board[2][i] != BLANK &&
             board[0][i] + board[1][i] + board[2][i] == 15)) {
            return true;
        }
    }

    if ((board[0][0] != BLANK && board[1][1] != BLANK && board[2][2] != BLANK &&
         board[0][0] + board[1][1] + board[2][2] == 15) ||
        (board[0][2] != BLANK && board[1][1] != BLANK && board[2][0] != BLANK &&
         board[0][2] + board[1][1] + board[2][0] == 15)) {
        return true;
    }

    return false;
}

bool NUMBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

vector<bgf::Move<int>> NUMBoard::get_valid_moves(int symbol) const {
    (void)symbol;
    vector<bgf::Move<int>> moves;
    bool need_odd = (n_moves % 2 == 0);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (int num = 1; num <= 9; ++num) {
                    if (!used_numbers[num] && ((num % 2 != 0) == need_odd)) {
                        moves.emplace_back(i, j, num);
                    }
                }
            }
        }
    }
    return moves;
}


NUMConsoleUI::NUMConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

bgf::PlayerType NUMConsoleUI::prompt_player_type(const string& player_label) {
    while (true) {
        cout << "Choose " << player_label << " type:\n"
             << "1. Human\n"
             << "2. Random Computer\n"
             << "> ";

        string line;
        if (!getline(cin, line)) {
            return bgf::PlayerType::HUMAN;
        }

        istringstream iss(line);
        int choice;
        char extra;
        if (iss >> choice && !(iss >> extra)) {
            if (choice == 1) {
                return bgf::PlayerType::HUMAN;
            }
            if (choice == 2) {
                return bgf::PlayerType::RANDOM;
            }
        }

        cout << "Invalid choice. Please enter 1 or 2.\n";
    }
}

array<shared_ptr<bgf::Player<int>>, 2> NUMConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players;

    string name1 = prompt_player_name("Player 1 (Odd: 1, 3, 5, 7, 9)");
    bgf::PlayerType type1 = prompt_player_type("Player 1");
    if (type1 == bgf::PlayerType::RANDOM) {
        players[0] = make_shared<bgf::RandomPlayer<int>>(name1, 1);
    } else {
        players[0] = make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    }

    string name2 = prompt_player_name("Player 2 (Even: 2, 4, 6, 8)");
    bgf::PlayerType type2 = prompt_player_type("Player 2");
    if (type2 == bgf::PlayerType::RANDOM) {
        players[1] = make_shared<bgf::RandomPlayer<int>>(name2, 2);
    } else {
        players[1] = make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    }

    return players;
}

optional<bgf::Move<int>> NUMConsoleUI::get_human_move(const bgf::Player<int>& player) {
    string parity_hint = (player.get_symbol() % 2 != 0)
        ? "odd (1, 3, 5, 7, 9)"
        : "even (2, 4, 6, 8)";

    while (true) {
        cout << player.get_name() << " - enter row (0-2), col (0-2), and "
             << parity_hint << " number: ";

        string line;
        if (!getline(cin, line)) {
            return {};
        }

        istringstream iss(line);
        int x, y, num;
        char extra;
        if (iss >> x >> y >> num && !(iss >> extra)) {
            return bgf::Move<int>(x, y, num);
        }

        cout << "Invalid input format. Please enter three integers separated by spaces like (0 0 1).\n";
    }
}