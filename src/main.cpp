#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Tictac5_Game.h"
#include "Word_Game.h"
#include "numerical.h"
#include "Memory_Game.h"
#include "Misere Game.h"
#include "Diamond Game.h"
#include "Infinity Game.h"
#include "pyramids.h"
#include "FourByFour.h"

#include <cctype>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std; // safe here: main.cpp only, after all includes

// ============================================================
// Generic launcher: every game is wired exactly the same way.
//   T      -> cell type of the game (char, int, ...)
//   BoardT -> the game's Board class
//   UIT    -> the game's ConsoleUI class
// ============================================================
template <typename T, typename BoardT, typename UIT>
void play_game() {
    auto ui = make_shared<UIT>();
    auto board = make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

// ============================================================
// One entry in the menu
// ============================================================
struct GameEntry {
    string name;
    string rules;
    function<void()> launch;
};

// ============================================================
// THE GAME REGISTRY - to add a game, add ONE entry here.
// (If a game needs special setup, write its own function and
//  put it in `launch` instead of play_game<...>.)
// ============================================================
vector<GameEntry> build_games() {
    return {
        { "Classic X-O",
          "Players take turns placing X or O on a 3x3 grid.\n"
          "The first player to get three marks in a row, column or diagonal wins.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, XOBoard, XOConsoleUI> },

        { "5x5 Tic-Tac-Toe",
          "Players take turns placing X or O on a 5x5 grid until only one cell is left empty (24 moves).\n"
          "Every three-in-a-row sequence scores a point for its owner (horizontal, vertical or diagonal).\n"
          "A row of four counts as two sequences, a row of five as three.\n"
          "The player with the most sequences wins; equal scores are a draw.\n"
          "Enter your move as: row column (each from 0 to 4).",
          play_game<char, Tictac5Board, Tictac5ConsoleUI> },

        { "Word Tic-Tac-Toe",
          "Players take turns placing ANY letter in an empty cell of a 3x3 grid.\n"
          "The first player who forms a valid 3-letter word (listed in dic.txt) in a row, column\n"
          "or diagonal wins. Words are read left-to-right and top-to-bottom.\n"
          "If the board fills up without a word, the game is a draw.\n"
          "Enter your move as: row column letter (for example: 1 2 T).\n"
          "Needs dic.txt in the project folder (or next to the .exe).",
          play_game<char, WordBoard, WordConsoleUI> },
        
        { "Misere Tic-Tac-Toe",
          "Players take turns placing X or O on a 3x3 grid.\n"
          "The player who completes three marks in a row, column or diagonal LOSES.\n"
          "If the board fills up without either player completing three in a line, the game is a draw.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, MisereBoard, MisereConsoleUI> },
        
        { "Diamond Tic-Tac-Toe",
          "Players take turns placing X or O on a 5x5 grid arranged in a diamond shape.\n"
          "The board contains 13 playable cells.\n"
          "A player wins by completing a line of 3 and a line of 4 marks.\n"
          "The two lines must be in different directions.\n"
          "Enter your move as: row column (from 0 to 4).",
          play_game<char, DiamondBoard, DiamondConsoleUI> },

        { "Pyramids Tic-Tac-Toe",
          "Played on a pyramid board: 1 square at the top, 3 in the middle row, and 5 at the base.\n"
          "Players take turns placing X or O in an empty square.\n"
          "The first player to align three marks horizontally, vertically, or diagonally wins.\n"
          "Enter your move as: row column (check the board coordinates for each row).",
          play_game<char, pyramidsBoard, pyramidsConsoleUI> },

        { "Four by Four Tic-Tac-Toe",
          "Extended version on a 4x4 grid where each player starts with 4 tokens.\n"
          "Players take turns moving one of their tokens to an adjacent horizontal or vertical empty square.\n"
          "Diagonal moves and jumping over other tokens are not allowed.\n"
          "The first player to align three tokens in a row, column, or diagonal wins.\n"
          "Enter your move as: from_row from_col to_row to_col (each from 0 to 3).",
          play_game<char, FourByFourBoard, FourByFourConsoleUI> },

        { "Numerical Tic-Tac-Toe",
          "Player 1 plays the odd numbers (1, 3, 5, 7, 9), Player 2 plays the even numbers (2, 4, 6, 8).\n"
          "Players alternate placing one number in an empty cell, and each number can be used only once.\n"
          "The first player to complete a row, column or diagonal that sums to exactly 15 wins.\n"
          "If the board fills up and no line sums to 15, the game is a draw.\n"
          "Enter your move as: row column number (for example: 0 1 5).",
          play_game<int, NUMBoard, NUMConsoleUI> },

        { "Infinity Tic-Tac-Toe",
          "Players take turns placing X or O on a 3x3 grid.\n"
          "The first six moves remain on the board.\n"
          "Starting from the 7th move, the oldest mark is automatically removed.\n"
          "The first player to get three marks in a row, column or diagonal wins.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, InfinityBoard, InfinityConsoleUI> },

        { "Memory Tic-Tac-Toe",
          "Same as classic X-O, but every mark is HIDDEN (shown as #) once it is placed.\n"
          "Remember where everything is! Trying an occupied cell does not cost you your turn.\n"
          "The first player to align three of their marks wins; a full board is a draw.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, MemoryBoard, MemoryConsoleUI> },

        // Example for a new game:
        // { "My new game", "rules text...", play_game<char, MyBoard, MyConsoleUI> },
    };
}

// ============================================================
// Input helpers (always read whole lines, never leave junk behind)
// ============================================================
static bool is_blank(const string& s) {
    return s.find_first_not_of(" \t\r\n") == string::npos;
}

// Reads an integer in [lo, hi]. Returns false if the input stream is closed.
bool read_choice(const string& prompt, int lo, int hi, int& out) {
    cout << prompt;
    string line;
    while (getline(cin, line)) {
        if (is_blank(line)) continue; // leftover newline from a previous cin >> ...

        try {
            size_t pos = 0;
            int value = stoi(line, &pos);
            if (is_blank(line.substr(pos)) && value >= lo && value <= hi) {
                out = value;
                return true;
            }
        }
        catch (...) {
            // not a number -> fall through to the error message
        }
        cout << "Invalid choice. Enter a number from " << lo << " to " << hi << ": ";
    }
    return false;
}

bool ask_yes_no(const string& prompt) {
    cout << prompt;
    string line;
    while (getline(cin, line)) {
        size_t i = line.find_first_not_of(" \t\r\n");
        if (i == string::npos) continue;

        char c = static_cast<char>(tolower(static_cast<unsigned char>(line[i])));
        if (c == 'y') return true;
        if (c == 'n') return false;
        cout << "Please answer y or n: ";
    }
    return false;
}

// ============================================================
// Menus
// ============================================================
void print_main_menu(const vector<GameEntry>& games) {
    cout << "\n==============================\n"
        << "   FCAI Board Games Menu\n"
        << "==============================\n";
    for (size_t i = 0; i < games.size(); ++i)
        cout << i + 1 << ". " << games[i].name << "\n";
    cout << "0. Exit\n";
}

void game_menu(const GameEntry& game) {
    while (true) {
        cout << "\n--- " << game.name << " ---\n"
            << "1. Play\n"
            << "2. Rules\n"
            << "0. Back to main menu\n";

        int choice;
        if (!read_choice("> ", 0, 2, choice) || choice == 0) return;

        if (choice == 2) {
            cout << "\n" << game.rules << "\n";
            continue;
        }

        bool failed = false;
        do {
            try {
                game.launch();
            }
            catch (const exception& e) {
                // e.g. Word Tic-Tac-Toe could not find dic.txt
                cout << "\nCould not start the game: " << e.what() << "\n";
                failed = true;
            }
        } while (!failed && ask_yes_no("\nPlay again? (y/n): "));
    }
}

int main() {
    const vector<GameEntry> games = build_games();

    while (true) {
        print_main_menu(games);

        int choice;
        if (!read_choice("Choose a game: ", 0, static_cast<int>(games.size()), choice) || choice == 0)
            break;

        game_menu(games[choice - 1]);
    }

    cout << "Goodbye!\n";
    return 0;
}
