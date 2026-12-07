#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "numerical.h"
#include "Memory_Game.h"

#include <cctype>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

template <typename T, typename BoardT, typename UIT>
void play_game() {
    auto ui = make_shared<UIT>();
    auto board = make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

struct GameEntry {
    string name;
    string rules;
    function<void()> launch;
};

vector<GameEntry> build_games() {
    return {
        { "Classic X-O (3x3)",
          "Players take turns placing X or O on a 3x3 grid.\n"
          "The first player to get three marks in a row, column or diagonal wins.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, XOBoard, XOConsoleUI> },

        { "Numerical Tic-Tac-Toe",
          "Player 1 plays the odd numbers (1, 3, 5, 7, 9), Player 2 plays the even numbers (2, 4, 6, 8).\n"
          "Players alternate placing one number in an empty cell, and each number can be used only once.\n"
          "The first player to complete a row, column or diagonal that sums to exactly 15 wins.\n"
          "If the board fills up and no line sums to 15, the game is a draw.\n"
          "Enter your move as: row column number (for example: 0 1 5).",
          play_game<int, NUMBoard, NUMConsoleUI> },

        { "Memory Tic-Tac-Toe",
          "Same as classic X-O, but every mark is HIDDEN (shown as #) once it is placed.\n"
          "Remember where everything is! Trying an occupied cell does not cost you your turn.\n"
          "The first player to align three of their marks wins; a full board is a draw.\n"
          "Enter your move as: row column (each from 0 to 2).",
          play_game<char, MemoryBoard, MemoryConsoleUI> },
    };
}

// Input helpers (always read whole lines, never leave junk behind)
static bool is_blank(const string& s) {
    return s.find_first_not_of(" \t\r\n") == string::npos;
}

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
            // not a number --> fall through to the error message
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

        do {
            game.launch();
        } while (ask_yes_no("\nPlay again? (y/n): "));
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