#include "WordTicTacToe_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

// ==================== WordTicTacToeBoard ====================

WordTicTacToeBoard::WordTicTacToeBoard(const std::string& dict_path)
    : bgf::Board<char>(3, 3, BLANK) {
    load_dictionary(dict_path);
}

void WordTicTacToeBoard::load_dictionary(const std::string& filename) {
    dictionary.clear();

    auto open_file = [](const std::string& path) -> std::ifstream {
        return std::ifstream(path);
    };

    std::ifstream file = open_file(filename);
    if (!file.is_open()) {
        const std::array<std::string, 3> fallback_paths = {
            "../" + filename,
            "../../" + filename,
            "../../../" + filename
        };
        for (const auto& candidate : fallback_paths) {
            file = open_file(candidate);
            if (file.is_open()) break;
        }
    }

    if (!file.is_open()) {
        std::cerr << "Warning: Could not open " << filename << ".\n";
        return;
    }

    std::string raw_word;
    while (file >> raw_word) {
        std::string word;
        for (char ch : raw_word) {
            if (std::isalpha(static_cast<unsigned char>(ch))) {
                word.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        if (word.size() == 3) {
            dictionary.insert(word);
        }
    }
}

bool WordTicTacToeBoard::is_dictionary_word(const std::string& word) const {
    if (word.size() != 3) return false;
    for (char ch : word) {
        if (ch == BLANK) return false;
    }
    if (dictionary.find(word) != dictionary.end()) {
        return true;
    }
    std::string reversed(word.rbegin(), word.rend());
    return dictionary.find(reversed) != dictionary.end();
}

bool WordTicTacToeBoard::line_forms_valid_word() const {
    for (int i = 0; i < 3; ++i) {
        std::string row_word = { board[i][0], board[i][1], board[i][2] };
        std::string col_word = { board[0][i], board[1][i], board[2][i] };
        if (is_dictionary_word(row_word) || is_dictionary_word(col_word)) {
            return true;
        }
    }

    std::string main_diag = { board[0][0], board[1][1], board[2][2] };
    std::string anti_diag = { board[0][2], board[1][1], board[2][0] };
    return is_dictionary_word(main_diag) || is_dictionary_word(anti_diag);
}

bool WordTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (letter < 'A' || letter > 'Z') {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordTicTacToeBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordTicTacToeBoard::is_win(const bgf::Player<char>&) const {
    return line_forms_valid_word();
}

bool WordTicTacToeBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordTicTacToeBoard::clone() const {
    return std::make_unique<WordTicTacToeBoard>(*this);
}

std::vector<bgf::Move<char>> WordTicTacToeBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(static_cast<std::size_t>(9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return moves;
}

// ==================== WordSmartAI ====================

WordSmartAI::WordSmartAI(std::string name, char symbol, const std::string& dict_path)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI) {
    load_dictionary(dict_path);
}

void WordSmartAI::load_dictionary(const std::string& filename) {
    dictionary.clear();

    auto open_file = [](const std::string& path) -> std::ifstream {
        return std::ifstream(path);
    };

    std::ifstream file = open_file(filename);
    if (!file.is_open()) {
        const std::array<std::string, 3> fallbacks = {
            "../" + filename,
            "../../" + filename,
            "../../../" + filename
        };
        for (const auto& candidate : fallbacks) {
            file = open_file(candidate);
            if (file.is_open()) break;
        }
    }

    if (!file.is_open()) {
        return;
    }

    std::string token;
    while (file >> token) {
        std::string cleaned;
        for (char ch : token) {
            if (std::isalpha(static_cast<unsigned char>(ch))) {
                cleaned.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        if (cleaned.size() == 3) {
            dictionary.insert(cleaned);
        }
    }
}

bool WordSmartAI::is_word_in_dict(const std::string& s) const {
    if (s.size() != 3) return false;
    for (char ch : s) {
        if (ch == ' ') return false;
    }
    if (dictionary.find(s) != dictionary.end()) {
        return true;
    }
    std::string rev(s.rbegin(), s.rend());
    return dictionary.find(rev) != dictionary.end();
}

bool WordSmartAI::board_has_win(const bgf::Board<char>& board) const {
    const auto& g = board.get_board_matrix();
    if (g.size() < 3 || g[0].size() < 3) return false;

    for (int i = 0; i < 3; ++i) {
        std::string r = { g[i][0], g[i][1], g[i][2] };
        std::string c = { g[0][i], g[1][i], g[2][i] };
        if (is_word_in_dict(r) || is_word_in_dict(c)) {
            return true;
        }
    }

    std::string d1 = { g[0][0], g[1][1], g[2][2] };
    std::string d2 = { g[0][2], g[1][1], g[2][0] };
    return is_word_in_dict(d1) || is_word_in_dict(d2);
}

int WordSmartAI::evaluate_position(const bgf::Board<char>& board, int depth, bool ai_turn) const {
    if (board_has_win(board)) {
        return ai_turn ? (-10000 + depth * 100) : (10000 - depth * 100);
    }
    if (board.get_n_moves() >= 9) {
        return 0;
    }

    const auto& g = board.get_board_matrix();
    std::array<std::string, 8> lines = {
        std::string{g[0][0], g[0][1], g[0][2]},
        std::string{g[1][0], g[1][1], g[1][2]},
        std::string{g[2][0], g[2][1], g[2][2]},
        std::string{g[0][0], g[1][0], g[2][0]},
        std::string{g[0][1], g[1][1], g[2][1]},
        std::string{g[0][2], g[1][2], g[2][2]},
        std::string{g[0][0], g[1][1], g[2][2]},
        std::string{g[0][2], g[1][1], g[2][0]}
    };

    int completions = 0;
    for (const auto& line : lines) {
        int blanks = 0;
        int blank_idx = -1;
        for (int k = 0; k < 3; ++k) {
            if (line[k] == ' ') {
                ++blanks;
                blank_idx = k;
            }
        }
        if (blanks == 1) {
            for (char ch = 'A'; ch <= 'Z'; ++ch) {
                std::string candidate = line;
                candidate[blank_idx] = ch;
                if (is_word_in_dict(candidate)) {
                    ++completions;
                }
            }
        }
    }

    return ai_turn ? (-completions * 5) : (completions * 5);
}

int WordSmartAI::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool maximizing) const {
    if (board_has_win(sim_board) || sim_board.get_n_moves() >= 9 || depth >= MAX_DEPTH) {
        return evaluate_position(sim_board, depth, maximizing);
    }

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(this->symbol);
    if (moves.empty()) {
        return evaluate_position(sim_board, depth, maximizing);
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

std::optional<bgf::Move<char>> WordSmartAI::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    // Fast path: check if any candidate move immediately wins
    for (const auto& move : candidates) {
        if (!sim->update_board(move)) continue;
        bool wins = board_has_win(*sim);
        sim->undo_move(move);
        if (wins) {
            return move;
        }
    }

    const std::string common_letters = "ETAOINSHRDLUCMFWYPVBGKJQXZ";
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    const auto& grid = sim->get_board_matrix();
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (grid[r][c] != ' ') continue;
            for (char ch : common_letters) {
                bgf::Move<char> move(r, c, ch);
                if (!sim->update_board(move)) continue;
                int score = minimax(*sim, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
                sim->undo_move(move);

                if (!best_move.has_value() || score > best_score) {
                    best_score = score;
                    best_move = move;
                }
            }
        }
    }

    return best_move.has_value() ? best_move : candidates.front();
}

// ==================== WordTicTacToeConsoleUI ====================

WordTicTacToeConsoleUI::WordTicTacToeConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char default_letter) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, default_letter);
        case bgf::PlayerType::AI:
            return std::make_shared<WordSmartAI>(name, default_letter, "dic.txt");
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, default_letter, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", 'A'),
        create_player("Player 2", 'A')
    };
}

std::optional<bgf::Move<char>> WordTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;

    std::cout << "\n" << player.get_name() << ", enter row col (0 to 2) and letter (A-Z): ";
    while (!(std::cin >> x >> y >> letter) ||
           x < 0 || x > 2 || y < 0 || y > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row col (0 to 2) and a letter (A-Z): ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}
