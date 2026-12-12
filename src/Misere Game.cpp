#include "Misere Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

//=============== MisereBoard ==================== 

MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;

    return true;
}
bool MisereBoard::has_three_in_row(char symbol) const {

    // Check rows and columns
    for (int i = 0; i < 3; ++i) {

        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol) {
            return true;
        }

        if (board[0][i] == symbol &&
            board[1][i] == symbol &&
            board[2][i] == symbol) {
            return true;
        }
    }

    // Check main diagonal
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol) {
        return true;
    }

    // Check secondary diagonal
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol) {
        return true;
    }

    return false;
}
bool MisereBoard::is_win(const bgf::Player<char>& player) const {
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    char opponent = (player.get_symbol() == 'X') ? 'O' : 'X';

    return n_moves == 9 &&
           !has_three_in_row(player.get_symbol()) &&
           !has_three_in_row(opponent);
}
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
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


//=============== MisereMinimaxPlayer ====================

MisereMinimaxPlayer::MisereMinimaxPlayer(
    std::string name,
    char symbol,
    AILevel level
)
    : LeveledAIPlayer<char>(name, symbol, level),
      self_probe(name, symbol, bgf::PlayerType::AI),
      opp_probe(
          "Opponent",
          (symbol == 'X') ? 'O' : 'X',
          bgf::PlayerType::HUMAN
      ) {
}

//Opponent Symbol

char MisereMinimaxPlayer::opponent_symbol() const {
    return (this->get_symbol() == 'X') ? 'O' : 'X';
}

//Search Depth

int MisereMinimaxPlayer::search_depth() const {
    switch (level) {
    case AILevel::EASY:
        return 2;

    case AILevel::MEDIUM:
        return 5;

    case AILevel::HARD:
        return 9;
    }

    return 9;
}

//Mistake Chance 

double MisereMinimaxPlayer::mistake_chance() const {
    if (level == AILevel::EASY) {
        return 0.30;
    }

    return 0.0;
}

//=========== Minimax ============ 

int MisereMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth_left,
    int ply,
    bool is_maximizing
) const {

    // AI made three in a row, so AI loses
    if (sim_board.is_lose(self_probe)) {
        return ply - 10;
    }

    // Opponent made three in a row, so opponent loses
    if (sim_board.is_lose(opp_probe)) {
        return 10 - ply;
    }

    // No winner: draw
    if (sim_board.is_draw(self_probe)) {
        return 0;
    }

    // Stop searching when depth is reached
    if (depth_left == 0) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        auto moves = sim_board.get_valid_moves(this->get_symbol());

        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                false
            );

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();

        auto moves = sim_board.get_valid_moves(opponent_symbol());

        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) {
                continue;
            }

            int score = minimax(
                sim_board,
                depth_left - 1,
                ply + 1,
                true
            );

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>>
MisereMinimaxPlayer::choose_best_move() {

    auto board_ptr = this->get_board_ptr();

    if (!board_ptr) {
        return std::nullopt;
    }

    // Create a copy of the current board
    auto sim_board = board_ptr->clone();

    if (!sim_board) {
        return std::nullopt;
    }

    // Get all possible moves
    auto moves = sim_board->get_valid_moves(this->get_symbol());

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();

    std::vector<bgf::Move<char>> best_moves;

    // Try every possible move
    for (const auto& move : moves) {

        if (!sim_board->update_board(move)) {
            continue;
        }

        int score = minimax(
            *sim_board,
            search_depth() - 1,
            1,
            false
        );

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
            best_moves.push_back(move);
        }
        else if (score == best_score) {
            best_moves.push_back(move);
        }
    }

    if (best_moves.empty()) {
        return std::nullopt;
    }

    // Randomly choose between equally good moves
    std::uniform_int_distribution<int> dist(
        0,
        static_cast<int>(best_moves.size()) - 1
    );

    return best_moves[dist(rng)];
}

// ==================== MisereConsoleUI ====================

MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players() {

    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    auto create_player = [&](char symbol) -> std::shared_ptr<bgf::Player<char>> {

        std::string name;
        std::cout << "Enter Player " << symbol << " name: ";
        std::getline(std::cin >> std::ws, name);

        int choice;
        std::cout << "Choose player type:\n";
        std::cout << "1. Human\n";
        std::cout << "2. Random\n";
        std::cout << "3. AI\n";
        std::cout << "Your choice: ";
        std::cin >> choice;

        while (choice < 1 || choice > 3) {
            std::cout << "Invalid choice. Enter 1, 2, or 3: ";
            std::cin >> choice;
        }

        if (choice == 1) {
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<char>>(
                name, symbol
            );
        }

        AILevel level = prompt_ai_level(name);

        return std::make_shared<MisereMinimaxPlayer>(
            name, symbol, level
        );
    };

    players[0] = create_player('X');
    players[1] = create_player('O');

    return players;
}

std::optional<bgf::Move<char>>
MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int x, y;

    std::cout << player.get_name() << " (" << player.get_symbol() << ")\n";

    std::cout << "Enter row (0-2): ";
    std::cin >> x;

    std::cout << "Enter column (0-2): ";
    std::cin >> y;

    if (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input!\n";
        return std::nullopt;
    }

    if (x < 0 || x > 2 || y < 0 || y > 2) {
        std::cout << "Coordinates must be between 0 and 2.\n";
        return std::nullopt;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

