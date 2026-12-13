#include "Pyramid_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

static const int LINES[7][3][2] = {
    // bottom row: 3 possible groups of 3 cells
    { {2, 0}, {2, 1}, {2, 2} },
    { {2, 1}, {2, 2}, {2, 3} },
    { {2, 2}, {2, 3}, {2, 4} },
    // middle row
    { {1, 1}, {1, 2}, {1, 3} },
    // vertical line from the top to the bottom
    { {0, 2}, {1, 2}, {2, 2} },
    // the two diagonals from the top
    { {0, 2}, {1, 1}, {2, 0} },
    { {0, 2}, {1, 3}, {2, 4} }
};

// ================================ PyramidBoard ================================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLANK) {
    // Mark the matrix cells that are outside the pyramid
    const int outside[6][2] = { {0, 0}, {0, 1}, {0, 3}, {0, 4}, {1, 0}, {1, 4} };
    for (const auto& cell : outside) {
        board[cell[0]][cell[1]] = NOT_A_CELL;
    }
}

bool PyramidBoard::is_cell(int x, int y) const {
    return in_bounds(x, y) && board[x][y] != NOT_A_CELL;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    // Must be a real, empty cell of the pyramid
    if (!is_cell(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Only a real cell that contains a mark can be undone
    if (!is_cell(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::has_line(char sym) const {
    for (const auto& line : LINES) {
        if (board[line[0][0]][line[0][1]] == sym &&
            board[line[1][0]][line[1][1]] == sym &&
            board[line[2][0]][line[2][1]] == sym) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

// The pyramid has 9 cells
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ============================== PyramidConsoleUI ==============================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Draw the matrix as a pyramid: cells outside the pyramid are just empty space
void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n      ";
    for (int j = 0; j < cols; ++j)
        std::cout << "  " << j << "   ";
    std::cout << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(4) << i << "  ";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == '#')
                std::cout << "      ";                         // outside the pyramid
            else
                std::cout << "[ " << matrix[i][j] << " ] ";    // real cell
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0 to 2) and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0 to 2) and column (0 to 4): ";
    }

    // A cell outside the pyramid or already used is rejected by the board
    return bgf::Move<char>(x, y, player.get_symbol());
}

// ============================ PyramidMinimaxPlayer ============================

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
    opponent("Opponent", symbol == 'X' ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

int PyramidMinimaxPlayer::minimax(bgf::Board<char>& board, char turn, int depth) {
    if (board.is_win(*this)) return 10 - depth;
    if (board.is_win(opponent)) return depth - 10;

    std::vector<bgf::Move<char>> moves = board.get_valid_moves(turn);
    if (moves.empty()) return 0;   // board is full: draw

    bool my_turn = (turn == symbol);
    int best = my_turn ? -100 : 100;

    for (const auto& move : moves) {
        board.update_board(move);                           // try the move
        int score = minimax(board, other(turn), depth + 1);
        board.undo_move(move);                              // take it back

        if (my_turn && score > best) best = score;
        if (!my_turn && score < best) best = score;
    }
    return best;
}

std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    // Think on a private copy
    std::unique_ptr<bgf::Board<char>> board = real_board->clone();

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    std::optional<bgf::Move<char>> best_move;
    int best_score = -100;

    for (const auto& move : moves) {
        board->update_board(move);
        int score = minimax(*board, other(symbol), 1);
        board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
