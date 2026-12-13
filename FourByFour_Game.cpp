#include "FourByFour_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// The 4 directions
static const int DIRECTIONS[4][2] =
{ {0, 1}, {1, 0}, {1, 1}, {1, -1} };

// The 4 moving directions of a token
static const int STEPS[4][2] =
{ {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

// ============================== FourByFourBoard ==============================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4] = { 'O', 'X', 'O', 'X' };
    const char bottom[4] = { 'X', 'O', 'X', 'O' };
    for (int j = 0; j < 4; ++j) {
        board[0][j] = top[j];
        board[3][j] = bottom[j];
    }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (sym != 'X' && sym != 'O') return false;

    if (board[from_x][from_y] != sym) return false;
    if (board[to_x][to_y] != BLANK) return false;

    int distance = std::abs(to_x - from_x) + std::abs(to_y - from_y);
    if (distance != 1) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

// Undo = move the token back
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int to_x = move.get_x();
    int to_y = move.get_y();
    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[to_x][to_y] != move.get_symbol() || board[from_x][from_y] != BLANK) return false;

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = move.get_symbol();
    --n_moves;
    return true;
}

bool FourByFourBoard::has_three(char sym) const {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            for (const auto& d : DIRECTIONS) {
                // last cell of the line (2 steps from the start) must be inside the board
                if (!in_bounds(i + 2 * d[0], j + 2 * d[1])) continue;

                if (board[i][j] == sym &&
                    board[i + d[0]][j + d[1]] == sym &&
                    board[i + 2 * d[0]][j + 2 * d[1]] == sym) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    if (n_moves >= MAX_MOVES) return true;

    char opponent_symbol = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(opponent_symbol).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            for (const auto& s : STEPS) {
                int nx = i + s[0];
                int ny = j + s[1];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                    moves.emplace_back(nx, ny, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ============================= FourByFourConsoleUI ============================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ")\n"
        << "Enter: from_row from_col to_row to_col (numbers from 0 to 3): ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y) ||
        from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3 ||
        to_x < 0 || to_x > 3 || to_y < 0 || to_y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers between 0 and 3: ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}

// ========================== FourByFourMinimaxPlayer ===========================

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
    opponent("Opponent", symbol == 'X' ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& board) const {
    const auto& grid = board.get_board_matrix();
    char opp = opponent.get_symbol();
    int score = 0;

    for (int i = 0; i < board.get_rows(); ++i) {
        for (int j = 0; j < board.get_columns(); ++j) {
            for (const auto& d : DIRECTIONS) {
                if (!board.in_bounds(i + 2 * d[0], j + 2 * d[1])) continue;

                int mine = 0, theirs = 0, empty = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = grid[i + k * d[0]][j + k * d[1]];
                    if (cell == symbol) ++mine;
                    else if (cell == opp) ++theirs;
                    else ++empty;
                }
                if (mine == 2 && empty == 1) ++score;
                if (theirs == 2 && empty == 1) --score;
            }
        }
    }
    return score;
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& board, char turn, int depth, int alpha, int beta) {

    if (board.is_win(*this)) return WIN_SCORE + depth;
    if (board.is_win(opponent)) return -WIN_SCORE - depth;

    std::vector<bgf::Move<char>> moves = board.get_valid_moves(turn);
    if (depth == 0 || moves.empty()) return evaluate(board);

    bool my_turn = (turn == symbol);
    int best = my_turn ? -std::numeric_limits<int>::max() : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        board.update_board(move);                                   // try the move
        int score = minimax(board, other(turn), depth - 1, alpha, beta);
        board.undo_move(move);                                      // take it back

        if (my_turn) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (beta <= alpha) break;   // pruning: the other player will never allow this branch
    }
    return best;
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> board = real_board->clone();

    std::vector<bgf::Move<char>> moves = board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    std::optional<bgf::Move<char>> best_move;
    int best_score = -std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        board->update_board(move);
        int score = minimax(*board, other(symbol), MAX_DEPTH - 1,
            -std::numeric_limits<int>::max(), std::numeric_limits<int>::max());
        board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
