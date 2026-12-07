#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Numerical Tic-Tac-Toe (Game 9)
//  Player 1 plays odd numbers
//  Player 2 plays even numbers

const int ODD_PLAYER = 1;
const int EVEN_PLAYER = 2;

// NumericalBoard
class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    bool is_number_used(int number) const;
    static bool line_is_15(int a, int b, int c);

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

//  NumericalConsoleUI
class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
