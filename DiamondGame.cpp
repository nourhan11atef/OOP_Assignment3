#include "DiamondGame.h"
#include <algorithm>
#include <iostream>
#include <limits>


// ==================== XOBoard ====================
//logic to this class
//

diamond_board::diamond_board()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool diamond_board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool diamond_board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool diamond_board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    bool has3[4]={false,false,false,false};
    //has[0]=horizontal ,has3[1]=vertical,has3[2]=main diagonal,has3[4]=antidiagonal
    //represents 4 directions so we know the line of 3 in which direction needed for step 4
    //initialized with all false no direction still
    bool has4[4]={false,false,false,false};
    //same as has 3 but for the 4 line
    int dr[4]={0,1,1,1};
    //change in rows position
    int dc[4]={1,0,1,-1};
    //change in colums position
    //d[0]=0,1 so horizontal , d[1]=1,0 so vertical ,d[2]=1,1 so MD , d[3]=1,-1 so AD so this checks the four directions
    for (int r=0;r<rows;++r) {
        for (int c=0;c<columns;++c){
            for (int d=0;d<4;++d) {
                //chnage for change cell in rows
                int r1=r;// the cell now we are on
                int r2=r+dr[d];//the next cell in d direction (eg:h,v,md,ad)
                int r3=r+2*dr[d];//the next next  cell in d direction (eg:h,v,md,ad)
                //check for change cell in column
                int c1=c;
                int c2=c+dc[d];
                int c3=c+2*dc[d];
                //check if the 3 aside cells are in bound and store in that direction true in has3
                if (in_bounds(r1,c1)&&board[r1][c1]==s && in_bounds(r2,c2)&&board[r2][c2]==s &&in_bounds(r3,c3)&&board[r3][c3]==s) {
                    has3[d]=true;
                }
            }
        }
    }
    //------------------- 4line check ------------------

    for (int r=0;r<rows;++r) {
        for (int c=0;c<columns;++c){
            for (int d=0;d<4;++d) {
                //chnage for change cell in rows
                int r1=r;// the cell now we are on
                int r2=r+dr[d];//the next cell in d direction (eg:h,v,md,ad)
                int r3=r+2*dr[d];//the next next  cell in d direction (eg:h,v,md,ad)
                int r4=r+3*dr[d];
                //check for change cell in column
                int c1=c;
                int c2=c+dc[d];
                int c3=c+2*dc[d];
                int c4=c+3*dc[d];
                //check if the 4 aside cells are in bound and store in that direction true in has3
                if (in_bounds(r1,c1)&&board[r1][c1]==s
                    && in_bounds(r2,c2)&&board[r2][c2]==s &&
                    in_bounds(r3,c3)&&board[r3][c3]==s
                    &&in_bounds(r4,c4)&&board[r4][c4]==s) {
                    has4[d]=true;
                }
            }
        }
    }
    //check for win
    // d3 and d4 are iterators represiting direction (h=0,v=1,md=2,ad=3)
    //check if the direction d3 and d4 are different and it exist this line exist in has3 and has4 then retrun ture
    for (int d3=0;d3<4;++d3) {
        for (int d4=0;d4<4;++d4) {
            if (d3 != d4 && has3[d3]&&has4[d4]) {return true;}
        }
    }
    return false ;

}



bool diamond_board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> diamond_board::clone() const {
    return std::make_unique<diamond_board>(*this);
}

std::vector<bgf::Move<char>> diamond_board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== AIDiaomond ====================
#include <algorithm>
#include <limits>
#include <vector>

// Depth 2 is fast and safe for 5x5.
// You can try 3 later, but it will be slower.
namespace {
    constexpr int DIAMOND_AI_MAX_DEPTH = 2;
    constexpr int AI_INF = 1000000;
}

// ==================== AIDiaomond ====================

AIDiaomond::AIDiaomond(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char AIDiaomond::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Heuristic score for one symbol:
// rewards potential 3-lines and 4-lines, and rewards having both
// in different directions.
int AIDiaomond::evaluate(const bgf::Board<char>& b, char sym) const {
    const int rows = b.get_rows();
    const int cols = b.get_columns();
    const char oppSym = (sym == 'X') ? 'O' : 'X';

    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };

    bool pot3[4] = { false, false, false, false };
    bool pot4[4] = { false, false, false, false };

    int score = 0;

    for (int d = 0; d < 4; ++d) {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {

                for (int len = 3; len <= 4; ++len) {
                    int er = r + dr[d] * (len - 1);
                    int ec = c + dc[d] * (len - 1);

                    if (er < 0 || er >= rows || ec < 0 || ec >= cols)
                        continue;

                    int mine = 0;
                    int opp = 0;

                    for (int k = 0; k < len; ++k) {
                        int rr = r + dr[d] * k;
                        int cc = c + dc[d] * k;
                        char cell = b.get_cell(rr, cc);

                        if (cell == sym) ++mine;
                        else if (cell == oppSym) ++opp;
                    }

                    if (opp == 0) {
                        if (len == 3) {
                            score += mine * mine * 12;
                            if (mine == 3) pot3[d] = true;
                        }
                        else {
                            score += mine * mine * 25;
                            if (mine == 4) pot4[d] = true;
                        }
                    }
                }
            }
        }
    }

    // Big bonus if we can get a 3-line and 4-line in different directions.
    for (int d3 = 0; d3 < 4; ++d3) {
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d3 != d4 && pot3[d3] && pot4[d4]) {
                score += 2000;
            }
        }
    }

    return score;
}

int AIDiaomond::minimax(bgf::Board<char>& sim_board,
    int depth,
    int alpha,
    int beta,
    bool is_maximizing) const {

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Terminal states.
    if (sim_board.is_win(self_probe)) return AI_INF - depth;
    if (sim_board.is_win(opp_probe)) return -AI_INF + depth;
    if (sim_board.is_draw(self_probe)) return 0;

    // Stop recursion and use heuristic.
    if (depth >= DIAMOND_AI_MAX_DEPTH) {
        return evaluate(sim_board, this->symbol)
            - evaluate(sim_board, opponent_symbol());
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best = std::max(best,
                minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) break; // alpha-beta pruning
        }

        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best = std::min(best,
                minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best);
            if (beta <= alpha) break; // alpha-beta pruning
        }

        return best;
    }
}

std::optional<bgf::Move<char>> AIDiaomond::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(this->symbol);

    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);

        int score = minimax(*sim_board, 0, -AI_INF, AI_INF, false);

        sim_board->undo_move(move);

        if (!best_move || score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<AIDiaomond>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}


void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char> > &matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;
    std::cout<<"\n";
    // slicing to 9 diagonal row
    std::cout<<"\n";
    std::cout<<"        [" << matrix[0][0] << "] \n";
    std::cout<<"      [" << matrix[0][1] << "] [" << matrix[1][0] << "] \n";
    std::cout<<"    [" << matrix[0][2] << "] [" << matrix[1][1] << "] [" << matrix[2][0] << "] \n";
    std::cout<<"  [" << matrix[0][3] << "] [" << matrix[1][2] << "] [" << matrix[2][1] << "] [" << matrix[3][0] << "] \n";
    std::cout<<"[" << matrix[0][4] << "] [" << matrix[1][3] << "] [" << matrix[2][2] << "] [" << matrix[3][1] << "] [" << matrix[4][0] << "]\n";
    std::cout<<"  [" << matrix[1][4] << "] [" << matrix[2][3] << "] [" << matrix[3][2] << "] [" << matrix[4][1] << "] \n";
    std::cout<<"    [" << matrix[2][4] << "] [" << matrix[3][3] << "] [" << matrix[4][2] << "] \n";
    std::cout<<"      [" << matrix[3][4] << "] [" << matrix[4][3] << "]\n";
    std::cout<<"        [" << matrix[4][4] << "] \n";
}








// expexted output shape
//             []          slice 1
//           []  []        slice 2
//         []  []  []        ...
//       []  []  []  []
//     []  []  []  []  []
//       []  []  []  []
//         []  []  []
//           []  []
//             []



