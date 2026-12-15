#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ==================== Game #11: Infinity Tic-Tac-Toe ====================
// 3x3 board where, starting after 6 total moves (on the 7th move and every
// subsequent move), the oldest mark placed on the board vanishes.
class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_ACTIVE_MARKS = 6;
    std::deque<std::pair<int, int>> move_history;

    bool has_three_in_a_row(char sym) const;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
