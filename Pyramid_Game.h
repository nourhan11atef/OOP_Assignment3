#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';       // empty cell
    static constexpr char NOT_A_CELL = '#';  // matrix cell outside the pyramid

    bool is_cell(int x, int y) const;
    bool has_line(char sym) const;

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// PyramidConsoleUI
class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

// PyramidMinimaxPlayer: Smart AI
class PyramidMinimaxPlayer : public bgf::Player<char> {
private:
    bgf::Player<char> opponent;   // used only to ask the board "did the opponent win?"

    char other(char sym) const { return sym == symbol ? opponent.get_symbol() : symbol; }
    int minimax(bgf::Board<char>& board, char turn, int depth);

public:
    PyramidMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
