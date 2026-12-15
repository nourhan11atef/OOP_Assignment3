#pragma once
// =====================================================================================
//  GuiSession.h  -  the bridge between the Qt windows and bgf::GameEngine<T>.
//
//  The GUI is NOT allowed to touch BoardGame_Framework.h, so (exactly like the given
//  XO-Windows.cpp example) it drives the engine only through:
//        engine.submit_move(move)   -> when a human clicks a cell
//        engine.step_ai()           -> when it is a Random / Smart AI player's turn
//        board.get_display_matrix() -> to know what to draw
//
//  Problem: GameEngine is a template (GameEngine<char>, GameEngine<int>) but the Qt
//  widgets need ONE type to talk to.  Solution (polymorphism):
//        GameSession            = abstract, non-template interface used by the widgets
//        EngineSession<T>       = template that owns the real Board / Players / GameEngine<T>
// =====================================================================================

#include "BoardGame_Framework.h"
#include "GuiTheme.h"

#include <QString>

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace gui {

enum class BoardShape { Square, Diamond, Pyramid, Connect };   // how the board is drawn
enum class InputKind { Cell, Column, Slide, Letter, Number };   // how a human makes a move

// What one cell looks like on screen (made from get_display_matrix()).
struct CellView {
    enum Kind { Outside, Empty, Mark, Hidden };
    Kind kind = Empty;
    QString text;              // "X", "O", "S", "7", "C" ...
};

// One legal move of the current player (from board.get_valid_moves()).
struct MoveView {
    int x = 0, y = 0;
    int value = 0;             // the symbol (letter / number) as int
    bool has_origin = false;   // piece-moving games (4x4)
    int from_x = 0, from_y = 0;
};

struct PlayerSetup {
    QString name;
    bgf::PlayerType type = bgf::PlayerType::HUMAN;
};

// ------------------------------------------------------------------ abstract session
class GameSession {
public:
    virtual ~GameSession() = default;

    // ---- cached snapshot: safe to read even while the AI thinks in another thread ----
    int rows() const { return rows_; }
    int cols() const { return cols_; }
    const CellView& cell(int r, int c) const { return cells_[r * cols_ + c]; }
    const std::vector<CellView>& cells() const { return cells_; }
    int turn() const { return turn_; }                       // 0 or 1
    bgf::GameStatus status() const { return status_; }
    bool is_over() const { return status_ != bgf::GameStatus::IN_PROGRESS; }
    QString status_message() const { return status_message_; }
    int moves() const { return moves_; }
    QString extra_info() const { return extra_; }
    std::optional<std::pair<int, int>> scores() const { return scores_; }
    QString player_name(int i) const { return names_[i]; }
    bgf::PlayerType player_type(int i) const { return types_[i]; }
    bool current_is_human() const {
        return !is_over() && types_[turn_] == bgf::PlayerType::HUMAN;
    }
    // index of the winner (or -1 for draw / still playing)
    int winner() const {
        if (status_ == bgf::GameStatus::WIN) return turn_;        // engine keeps the mover as current
        if (status_ == bgf::GameStatus::LOSE) return 1 - turn_;   // mover lost -> the other one wins
        return -1;
    }

    // ---- engine operations (GUI thread only, never while the AI thread runs) ----
    virtual void refresh() = 0;                                   // copy engine state -> snapshot
    virtual bool play(int x, int y, std::optional<int> value,
                      std::optional<std::pair<int, int>> origin) = 0;   // human move
    virtual std::vector<MoveView> valid_moves() const = 0;        // moves of the current player
    virtual bool step_ai() = 0;                                   // runs in a worker thread

protected:
    int rows_ = 0, cols_ = 0;
    std::vector<CellView> cells_;
    int turn_ = 0;
    bgf::GameStatus status_ = bgf::GameStatus::IN_PROGRESS;
    QString status_message_;
    int moves_ = 0;
    QString extra_;
    std::optional<std::pair<int, int>> scores_;
    std::array<QString, 2> names_;
    std::array<bgf::PlayerType, 2> types_{ bgf::PlayerType::HUMAN, bgf::PlayerType::HUMAN };
};

// ------------------------------------------------------------------ template session
template <typename T>
class EngineSession : public GameSession {
public:
    // Small per-game facts the GUI needs to turn T values into pictures.
    struct Traits {
        T blank{};                                   // empty cell value
        std::optional<T> outside;                    // e.g. '#' outside the pyramid
        std::optional<T> hidden;                     // e.g. '#' hidden mark in Memory
        std::function<QString(T)> to_text;           // value -> text drawn in the cell
        std::function<QString(const bgf::Board<T>&)> extra;                              // optional
        std::function<std::optional<std::pair<int, int>>(const bgf::Board<T>&)> scores;  // optional
    };

    EngineSession(std::shared_ptr<bgf::Board<T>> board,
                  std::array<std::shared_ptr<bgf::Player<T>>, 2> players,
                  Traits traits)
        : board_(board), players_(players), engine_(board, players), traits_(std::move(traits)) {
        for (int i = 0; i < 2; ++i) {
            names_[i] = QString::fromStdString(players_[i]->get_name());
            types_[i] = players_[i]->get_type();
        }
        refresh();
    }

    void refresh() override {
        rows_ = board_->get_rows();
        cols_ = board_->get_columns();
        // While playing we draw get_display_matrix() (the Memory game hides marks there).
        // When the game is over we show the real board, so hidden marks are revealed.
        const auto matrix = (engine_.get_status() == bgf::GameStatus::IN_PROGRESS)
                                ? engine_.get_board().get_display_matrix()
                                : engine_.get_board().get_board_matrix();
        cells_.assign(rows_ * cols_, CellView{});
        for (int r = 0; r < rows_; ++r) {
            for (int c = 0; c < cols_; ++c) {
                const T v = matrix[r][c];
                CellView& cv = cells_[r * cols_ + c];
                if (traits_.outside && v == *traits_.outside)    cv.kind = CellView::Outside;
                else if (traits_.hidden && v == *traits_.hidden) cv.kind = CellView::Hidden;
                else if (v == traits_.blank)                     cv.kind = CellView::Empty;
                else { cv.kind = CellView::Mark; cv.text = traits_.to_text(v); }
            }
        }
        turn_ = (&engine_.get_current_player() == players_[0].get()) ? 0 : 1;
        status_ = engine_.get_status();
        status_message_ = QString::fromStdString(engine_.get_status_message());
        moves_ = board_->get_n_moves();
        extra_ = traits_.extra ? traits_.extra(*board_) : QString();
        scores_ = traits_.scores ? traits_.scores(*board_) : std::nullopt;
    }

    bool play(int x, int y, std::optional<int> value,
              std::optional<std::pair<int, int>> origin) override {
        const bgf::Player<T>& p = engine_.get_current_player();
        const T sym = value ? static_cast<T>(*value) : p.get_symbol();
        const bgf::Move<T> move = origin ? bgf::Move<T>(x, y, sym, origin->first, origin->second)
                                         : bgf::Move<T>(x, y, sym);
        const bool ok = engine_.submit_move(move);     // the engine + board decide if it is legal
        refresh();
        return ok;
    }

    std::vector<MoveView> valid_moves() const override {
        std::vector<MoveView> out;
        if (engine_.get_status() != bgf::GameStatus::IN_PROGRESS) return out;
        for (const auto& m : board_->get_valid_moves(engine_.get_current_player().get_symbol())) {
            MoveView mv;
            mv.x = m.get_x();
            mv.y = m.get_y();
            mv.value = static_cast<int>(m.get_symbol());
            mv.has_origin = m.has_origin();
            if (mv.has_origin) {
                mv.from_x = *m.get_from_x();
                mv.from_y = *m.get_from_y();
            }
            out.push_back(mv);
        }
        return out;
    }

    bool step_ai() override { return engine_.step_ai(); }

private:
    std::shared_ptr<bgf::Board<T>> board_;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
    bgf::GameEngine<T> engine_;
    Traits traits_;
};

// ------------------------------------------------------------------ game catalogue
struct GameInfo {
    int number = 0;                 // number of the game in the assignment PDF
    QString title;
    QString tagline;
    QString rules;
    BoardShape shape = BoardShape::Square;
    InputKind input = InputKind::Cell;
    MarkStyle style = MarkStyle::XO;
    bool smart_ai = false;          // does the game have its own Smart AI class?
    bool fades_oldest = false;      // Infinity: show which mark will vanish next
    bool group_game = false;
    std::array<QString, 2> symbols; // what each player plays with ("X"/"O", "ODD"/"EVEN" ...)
    std::function<std::shared_ptr<GameSession>(const PlayerSetup&, const PlayerSetup&)> create;
};

const std::vector<GameInfo>& all_games();   // defined in GuiGames.cpp

} // namespace gui
