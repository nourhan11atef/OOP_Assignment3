#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Numerical Tic-Tac-Toe (Game 9)
// - Player 1 plays odd numbers (1, 3, 5, 7, 9)
// - Player 2 plays even numbers (2, 4, 6, 8)
// - Each number can be used only once
// - Whoever makes a row / column / diagonal that adds up to 15 wins
//
// Note: the board stores the numbers themselves (type int, 0 = empty cell).
// The "symbol" of a Player is just 1 (odd player) or 2 (even player).
// The "symbol" of a Move is the number that is placed in the cell.

const int ODD_PLAYER = 1;
const int EVEN_PLAYER = 2;

// ==================== NumericalBoard ====================
class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    bool is_number_used(int number) const;                 // is this number already on the board?
    static bool line_is_15(int a, int b, int c);           // 3 filled cells that add up to 15

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

// ==================== NumericalConsoleUI ====================
class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    // Overridden so empty cells (0) are shown as blank instead of "0"
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
