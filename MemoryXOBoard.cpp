//
// Created by REC-3 on 12/5/2026.
//
#include"MemoryXOBoard.h"
MemoryXOBoard::MemoryXOBoard() :bgf::Board<char>(3, 3, BLANK) {

}
bool MemoryXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (x < 0 || x >= 3 || y < 0 || y >= 3 || sym == BLANK) {
        return false;
    }
    if (board[x][y] != BLANK) {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;
    return true;
}
bool MemoryXOBoard::is_win(const bgf::Player<char>& player)const {
    char sym = player.get_symbol();
    for (int i = 0;i < 3;++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym)
            return true;
        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)
            return true;
    }
    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym)
        return true;
    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym)
        return true;
    return false;
}
bool MemoryXOBoard::is_draw(const bgf::Player<char>& player)const {
    if (n_moves < 9)return false;
    return n_moves>=rows*columns&& !is_win(player);

}
std::vector<std::vector<char>>MemoryXOBoard::get_display_matrix()const {
    std::vector<std::vector<char>>display(rows, std::vector<char>(columns, BLANK));
    for (int i = 0;i < rows;++i) {
        for (int j = 0;j < columns;++j) {
            if (board[i][j] != BLANK)display[i][j] = HIDDEN;
        }
    }
    return display;
}
std::vector<bgf::Move<char>>MemoryXOBoard::get_valid_moves(char symbol)const {
    std::vector<bgf::Move<char>>moves;
    for (int i = 0;i < rows;++i) {
        for (int j = 0;j < columns;++j) {
            if (board[i][j] == BLANK)moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}