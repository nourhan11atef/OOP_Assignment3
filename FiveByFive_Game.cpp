#include "FiveByFive_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== FiveByFiveBoard ====================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

int FiveByFiveBoard::count_three_in_a_row(char sym) const {
    int count = 0;

    // Horizontal 3-in-a-row windows
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym) {
                ++count;
            }
        }
    }

    // Vertical 3-in-a-row windows
    for (int c = 0; c < columns; ++c) {
        for (int r = 0; r <= rows - 3; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    // Diagonal 3-in-a-row windows (both directions)
    for (int r = 0; r <= rows - 3; ++r) {
        for (int c = 0; c <= columns - 3; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym) {
                ++count;
            }
            if (board[r][c + 2] == sym && board[r + 1][c + 1] == sym && board[r + 2][c] == sym) {
                ++count;
            }
        }
    }

    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    if (n_moves >= MAX_MOVES) {
        return false;
    }

    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (sym != 'X' && sym != 'O') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }

    char me = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) {
        return false;
    }

    char me = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (me == 'X') ? 'O' : 'X';

    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) {
        return moves;
    }

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    moves.reserve(static_cast<std::size_t>(MAX_MOVES - n_moves));

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, sym);
            }
        }
    }
    return moves;
}

// ==================== FiveByFiveSmartAI ====================

FiveByFiveSmartAI::FiveByFiveSmartAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI) {
}

char FiveByFiveSmartAI::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveSmartAI::evaluate_board(const bgf::Board<char>& board) const {
    const auto& grid = board.get_board_matrix();
    int r_cnt = board.get_rows();
    int c_cnt = board.get_columns();
    char me = this->symbol;
    char opp = opponent_symbol();

    bgf::Player<char> self_probe(this->name, me, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opp, bgf::PlayerType::HUMAN);

    if (board.is_win(self_probe)) return 100000;
    if (board.is_win(opp_probe)) return -100000;
    if (board.is_draw(self_probe)) return 0;

    int score = 0;

    auto score_window = [&](char a, char b, char c) {
        int my_cnt = (a == me) + (b == me) + (c == me);
        int opp_cnt = (a == opp) + (b == opp) + (c == opp);

        if (my_cnt == 3) score += 1000;
        else if (my_cnt == 2 && opp_cnt == 0) score += 15;
        else if (my_cnt == 1 && opp_cnt == 0) score += 2;

        if (opp_cnt == 3) score -= 1000;
        else if (opp_cnt == 2 && my_cnt == 0) score -= 15;
        else if (opp_cnt == 1 && my_cnt == 0) score -= 2;
    };

    for (int r = 0; r < r_cnt; ++r) {
        for (int c = 0; c <= c_cnt - 3; ++c) {
            score_window(grid[r][c], grid[r][c + 1], grid[r][c + 2]);
        }
    }

    for (int c = 0; c < c_cnt; ++c) {
        for (int r = 0; r <= r_cnt - 3; ++r) {
            score_window(grid[r][c], grid[r + 1][c], grid[r + 2][c]);
        }
    }

    for (int r = 0; r <= r_cnt - 3; ++r) {
        for (int c = 0; c <= c_cnt - 3; ++c) {
            score_window(grid[r][c], grid[r + 1][c + 1], grid[r + 2][c + 2]);
            score_window(grid[r][c + 2], grid[r + 1][c + 1], grid[r + 2][c]);
        }
    }

    return score;
}

int FiveByFiveSmartAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizing) const {
    bgf::Player<char> probe(this->name, this->symbol, bgf::PlayerType::AI);
    if (sim_board.game_is_over(probe) || depth >= MAX_DEPTH) {
        return evaluate_board(sim_board);
    }

    char turn_sym = maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn_sym);
    if (moves.empty()) {
        return evaluate_board(sim_board);
    }

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int val = minimax(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);

            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            int val = minimax(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(move);

            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        if (!sim->update_board(move)) continue;
        int score = minimax(*sim, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveSmartAI>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (X)", 'X'),
        create_player("Player 2 (O)", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row and col between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
