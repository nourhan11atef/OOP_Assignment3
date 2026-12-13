#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ==================== Game #3: 5x5 Tic-Tac-Toe Board ====================
class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 24;

    int count_three_in_a_row(char sym) const;

public:
    FiveByFiveBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ==================== Game #3: Smart AI (Minimax + Alpha-Beta) ====================
class FiveByFiveSmartAI : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 4;

    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& board) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizing) const;

public:
    FiveByFiveSmartAI(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== Game #3: Console UI ====================
class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
