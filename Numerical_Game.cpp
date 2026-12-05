#include "Numerical_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

// Check if a number (1 to 9) is already placed somewhere on the board
bool NumericalBoard::is_number_used(int number) const {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == number) {
                return true;
            }
        }
    }
    return false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    // The cell must be inside the board and empty
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    // The number must be from 1 to 9 and not used before
    if (number < 1 || number > 9 || is_number_used(number)) {
        return false;
    }

    // Player 1 moves first, so when n_moves is even it is the odd player's turn
    bool odd_turn = (n_moves % 2 == 0);
    bool number_is_odd = (number % 2 == 1);
    if (odd_turn != number_is_odd) {
        return false;
    }

    board[x][y] = number;
    ++n_moves;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// Three cells are a winning line if all of them are filled and they add up to 15
bool NumericalBoard::line_is_15(int a, int b, int c) {
    return a != BLANK && b != BLANK && c != BLANK && a + b + c == 15;
}

// The game stops as soon as a line reaches 15, so if a line sums to 15
// it must have been made by the player who just moved.
// That's why we don't need to look at which player is asking.
bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; ++i) {
        // row i and column i
        if (line_is_15(board[i][0], board[i][1], board[i][2]) ||
            line_is_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    // the two diagonals
    return line_is_15(board[0][0], board[1][1], board[2][2]) ||
        line_is_15(board[0][2], board[1][1], board[2][0]);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

// symbol is ODD_PLAYER or EVEN_PLAYER, so we try every unused number of that kind
// in every empty cell
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    for (int number = 1; number <= 9; ++number) {
        bool number_is_odd = (number % 2 == 1);
        if (number_is_odd != (symbol == ODD_PLAYER)) continue;
        if (is_number_used(number)) continue;

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    moves.emplace_back(i, j, number);
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

// Same layout as the framework's version, but empty cells (0) are left blank
void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n    ";
    for (int j = 0; j < cols; ++j)
        std::cout << std::setw(cell_width + 1) << j;
    std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0)
                std::cout << std::setw(cell_width) << ' ' << " |";
            else
                std::cout << std::setw(cell_width) << matrix[i][j] << " |";
        }
        std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::AI:
            // There is no smart AI for this game yet, so we use a random player
            std::cout << "Smart AI is not available for this game. Using Random Computer.\n";
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player 1 (odd numbers)", ODD_PLAYER),
        create_player("Player 2 (even numbers)", EVEN_PLAYER)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    bool is_odd_player = (player.get_symbol() == ODD_PLAYER);

    // Show the numbers this player can still use
    std::cout << "\n" << player.get_name() << ", your available numbers:";
    const bgf::Board<int>* board = player.get_board_ptr();
    for (int number = (is_odd_player ? 1 : 2); number <= 9; number += 2) {
        bool used = false;
        for (const auto& row : board->get_board_matrix()) {
            for (int cell : row) {
                if (cell == number) used = true;
            }
        }
        if (!used) std::cout << " " << number;
    }

    std::cout << "\nEnter x y number (x and y from 0 to 2): ";

    int x, y, number;
    while (!(std::cin >> x >> y >> number) ||
        x < 0 || x > 2 || y < 0 || y > 2 || number < 1 || number > 9) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x y (0 to 2) and a number (1 to 9): ";
    }

    // Wrong kind of number (odd/even): the engine will print "Invalid move" and ask again
    if ((number % 2 == 1) != is_odd_player) {
        std::cout << (is_odd_player ? "You must use an odd number.\n" : "You must use an even number.\n");
        return std::nullopt;
    }

    return bgf::Move<int>(x, y, number);
}
