#pragma once

// Shared by every game that offers AI difficulty levels.
// This file is NOT part of the framework: it only EXTENDS it (Open/Closed Principle).

#include "BoardGame_Framework.h"
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <string>
#include <vector>

enum class AILevel {
    EASY,
    MEDIUM,
    HARD
};

inline std::string ai_level_name(AILevel level) {
    switch (level) {
    case AILevel::EASY:   return "Easy";
    case AILevel::MEDIUM: return "Medium";
    default:              return "Hard";
    }
}

// Console prompt used by the games' ConsoleUI classes right after the user picks "Smart AI"
inline AILevel prompt_ai_level(const std::string& label) {
    std::cout << "Choose " << label << " AI level:\n"
        << "1. Easy\n"
        << "2. Medium\n"
        << "3. Hard\n> ";

    int choice = 3;
    while (!(std::cin >> choice) || choice < 1 || choice > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 1, 2, or 3: ";
    }

    if (choice == 1) return AILevel::EASY;
    if (choice == 2) return AILevel::MEDIUM;
    return AILevel::HARD;
}

// Base class for every Smart AI that has difficulty levels (Template Method pattern).
//
//   choose_move()       -> FIXED part, written once here: with some probability that
//                          depends on the level, the AI "makes a mistake" and plays a
//                          random valid move.
//   choose_best_move()  -> CHANGING part: each game writes its own AI here
//                          (Minimax, Alpha-Beta, memory limits, ...) and decides what
//                          the level means for that game (search depth, forgetting, ...).
template <typename T>
class LeveledAIPlayer : public bgf::Player<T> {
protected:
    AILevel level;
    std::mt19937 rng{ std::random_device{}() };

    // The game-specific AI. Must return the best move it can find (or nullopt).
    virtual std::optional<bgf::Move<T>> choose_best_move() = 0;

    // Chance (0..1) that the AI plays a random move instead of its best one
    virtual double mistake_chance() const {
        switch (level) {
        case AILevel::EASY:   return 0.35;
        case AILevel::MEDIUM: return 0.10;
        default:              return 0.0;
        }
    }

public:
    LeveledAIPlayer(std::string name, T symbol, AILevel level)
        : bgf::Player<T>(std::move(name), symbol, bgf::PlayerType::AI), level(level) {
    }

    AILevel get_level() const { return level; }

    std::optional<bgf::Move<T>> choose_move() override {
        double chance = mistake_chance();
        if (chance > 0.0) {
            std::uniform_real_distribution<double> roll(0.0, 1.0);
            if (roll(rng) < chance) {
                const bgf::Board<T>* board = this->get_board_ptr();
                if (board) {
                    std::vector<bgf::Move<T>> moves = board->get_valid_moves(this->symbol);
                    if (!moves.empty()) {
                        std::uniform_int_distribution<int> pick(0, static_cast<int>(moves.size()) - 1);
                        return moves[pick(rng)];
                    }
                }
            }
        }
        return choose_best_move();
    }
};
