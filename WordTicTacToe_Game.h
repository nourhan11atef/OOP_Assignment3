#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// ==================== Game #4: Word Tic-Tac-Toe Board ====================
class WordTicTacToeBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);
    bool is_dictionary_word(const std::string& word) const;
    bool line_forms_valid_word() const;

public:
    explicit WordTicTacToeBoard(const std::string& dict_path = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ==================== Game #4: Smart AI (Minimax + Alpha-Beta) ====================
class WordSmartAI : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 3;
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);
    bool is_word_in_dict(const std::string& s) const;
    bool board_has_win(const bgf::Board<char>& board) const;
    int evaluate_position(const bgf::Board<char>& board, int depth, bool ai_turn) const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizing) const;

public:
    explicit WordSmartAI(std::string name, char symbol = 'A', const std::string& dict_path = "dic.txt");

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== Game #4: Console UI ====================
class WordTicTacToeConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordTicTacToeConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
