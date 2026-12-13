#include "FourInARow_Game.h"
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, '.'), blank_symbol('.') {}

int FourInARowBoard::lowest_empty_row(int col) const {
    if (col < 0 || col >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][col] == blank_symbol) return r;
    }
    return -1;
}

bool FourInARowBoard::four_from(int r, int c, int dr, int dc, char sym) const {
    int end_r = r + 3 * dr;
    int end_c = c + 3 * dc;
    if (!in_bounds(end_r, end_c)) return false;

    for (int i = 0; i < 4; ++i) {
        if (board[r + i * dr][c + i * dc] != sym) return false;
    }
    return true;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = move.get_symbol();
    if (sym == blank_symbol) return false;

    int target_r = lowest_empty_row(col);
    if (target_r == -1) return false;

    board[target_r][col] = sym;
    ++n_moves;
    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {-1, 1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != sym) continue;
            for (int d = 0; d < 4; ++d) {
                if (four_from(r, c, dirs[d][0], dirs[d][1], sym)) return true;
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_lose(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {-1, 1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            char cell = board[r][c];
            if (cell == blank_symbol || cell == sym) continue;
            for (int d = 0; d < 4; ++d) {
                if (four_from(r, c, dirs[d][0], dirs[d][1], cell)) return true;
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves >= rows * columns && !is_win(player) && !is_lose(player);
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) return false;

    for (int r = 0; r < rows; ++r) {
        if (board[r][col] != blank_symbol) {
            board[r][col] = blank_symbol;
            if (n_moves > 0) --n_moves;
            return true;
        }
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        int r = lowest_empty_row(c);
        if (r != -1) {
            moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

FourInARowUI::FourInARowUI() : bgf::ConsoleUI<char>(1) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowUI::setup_players() {
    std::string p1_name = prompt_player_name("Player 1 (X)");
    bgf::PlayerType p1_type = prompt_player_type("Player 1 (X)");

    std::string p2_name = prompt_player_name("Player 2 (O)");
    bgf::PlayerType p2_type = prompt_player_type("Player 2 (O)");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, type);
        };

    return {
        make_player(p1_name, 'X', p1_type),
        make_player(p2_name, 'O', p2_type)
    };
}

std::optional<bgf::Move<char>> FourInARowUI::get_human_move(const bgf::Player<char>& player) {
    int col = -1;
    std::cout << player.get_name() << " (" << player.get_symbol() << ") enter column [0-6]: ";
    if (!(std::cin >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    if (col < 0 || col >= 7) {
        return std::nullopt;
    }
    return bgf::Move<char>(0, col, player.get_symbol());
}