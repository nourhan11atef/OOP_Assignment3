#include "SUS_Game.h"
#include <cctype>
#include <iostream>
#include <limits>

namespace {
    char to_upper_char(char c) {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
} 

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {
    score_p1 = 0;
    score_p2 = 0;
}

int SUSBoard::count_sus_formed(int x, int y) const {
    if (!this->in_bounds(x, y)) return 0;

    char center = this->board[x][y];
    if (center != 'S' && center != 'U') return 0;

    int count = 0;
    const int dx[4] = { 0, 1, 1, 1 };
    const int dy[4] = { 1, 0, 1, -1 };

    for (int dir = 0; dir < 4; ++dir) {
        int nx = dx[dir], ny = dy[dir];

        if (center == 'U') {
            int x1 = x - nx, y1 = y - ny;
            int x2 = x + nx, y2 = y + ny;
            if (this->in_bounds(x1, y1) && this->in_bounds(x2, y2) &&
                this->board[x1][y1] == 'S' && this->board[x2][y2] == 'S') {
                ++count;
            }
        }
        else if (center == 'S') {
            int x1 = x - nx, y1 = y - ny;
            int x2 = x - 2 * nx, y2 = y - 2 * ny;
            if (this->in_bounds(x1, y1) && this->in_bounds(x2, y2) &&
                this->board[x1][y1] == 'U' && this->board[x2][y2] == 'S') {
                ++count;
            }

            int x3 = x + nx, y3 = y + ny;
            int x4 = x + 2 * nx, y4 = y + 2 * ny;
            if (this->in_bounds(x3, y3) && this->in_bounds(x4, y4) &&
                this->board[x3][y3] == 'U' && this->board[x4][y4] == 'S') {
                ++count;
            }
        }
    }

    return count;
}
    bool SUSBoard::update_board(const bgf::Move<char>&move) {
        int x = move.get_x();
        int y = move.get_y();
        char mark = to_upper_char(move.get_symbol());

        if (!this->in_bounds(x, y) || (mark != 'S' && mark != 'U') || this->board[x][y] != BLANK) {
            return false;
        }

        this->board[x][y] = mark;
        ++this->n_moves;

        int formed = count_sus_formed(x, y);
        if (formed > 0) {
            if (this->n_moves % 2 == 1) {
                score_p1 += formed;
            }
            else {
                score_p2 += formed;
            }
        }

        return true;
    }

    bool SUSBoard::undo_move(const bgf::Move<char>&move) {
        int x = move.get_x();
        int y = move.get_y();
        char mark = to_upper_char(move.get_symbol());

        if (!this->in_bounds(x, y) ||  this->board[x][y] != mark || this->n_moves <= 0) {
            return false;
        }

        int formed = count_sus_formed(x, y);
        if (formed > 0) {
            if (this->n_moves % 2 == 1) {
                score_p1 -= formed;
            }
            else {
                score_p2 -= formed;
            }
        }

        this->board[x][y] = BLANK;
        --this->n_moves;
        return true;
    }

    bool SUSBoard::is_win(const bgf::Player<char>&player) const {
        if (this->n_moves < this->rows * this->columns || this->score_p1 == this->score_p2) {
            return false;
        }
        char sym = to_upper_char(player.get_symbol());
        return (this->score_p1 > this->score_p2) ? (sym == 'S') : (sym == 'U');
    }

    bool SUSBoard::is_draw(const bgf::Player<char>&) const {
        return (this->n_moves >= this->rows * this->columns) && (this->score_p1 == this->score_p2);
    }

    std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
        return std::make_unique<SUSBoard>(*this);
    }

    std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
        std::vector<bgf::Move<char>> moves;
        char mark = to_upper_char(symbol);

        for (int i = 0; i < this->rows; ++i) {
            for (int j = 0; j < this->columns; ++j) {
                if (this->board[i][j] == BLANK) {
                    moves.emplace_back(i, j, mark);
                }
            }
        }

        return moves;
    }
    SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
        std::string name1 = prompt_player_name("Player 1 ('S')");
        bgf::PlayerType type1 = prompt_player_type("Player 1 ('S')");

        std::string name2 = prompt_player_name("Player 2 ('U')");
        bgf::PlayerType type2 = prompt_player_type("Player 2 ('U')");

        auto make_player = [](const std::string& name, char sym, bgf::PlayerType type)
            -> std::shared_ptr<bgf::Player<char>> {
            if (type == bgf::PlayerType::RANDOM) {
                return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
            }
            return std::make_shared<bgf::Player<char>>(name, sym, type);
            };

        return {
            make_player(name1, 'S', type1),
            make_player(name2, 'U', type2)
        };
    }

    std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
        int x = 0, y = 0;
        std::cout << player.get_name() << " (" << player.get_symbol()
            << ") - Enter row and column (0 to 2): ";

        if (!(std::cin >> x >> y)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }

        if (x < 0  || x >= 3 ||  y < 0 || y >= 3) {
            return std::nullopt;
        }

        return bgf::Move<char>(x, y, player.get_symbol());
    }

          