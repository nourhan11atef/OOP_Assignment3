#pragma once
// =====================================================================================
//  GuiScreens.h  -  the 4 pages of the app and the main window that switches them:
//     MenuScreen   -> big wooden sign, PLAY / EXIT
//     SelectScreen -> 11 wooden tiles, one per game
//     SetupScreen  -> rules + names + player type (Human / Random / Smart AI)
//     GameScreen   -> board, player cards, palette, status bar, result pop-up
// =====================================================================================

#include "GuiSession.h"
#include "GuiWidgets.h"

#include <QButtonGroup>
#include <QLineEdit>
#include <QStackedLayout>
#include <QThread>

#include <deque>

namespace gui {

// mini picture of a board (used on the game tiles and the setup page)
void draw_preview(QPainter& p, const QRectF& area, const GameInfo& info, const GameSession& fresh);

// ------------------------------------------------------------------ Menu
class MenuScreen : public QWidget {
public:
    explicit MenuScreen(QWidget* parent = nullptr);
    std::function<void()> on_play, on_exit;

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    QRectF sign_rect() const;
    GameButton* play_;
    GameButton* exit_;
    QElapsedTimer clock_;
    QTimer ticker_;
};

// ------------------------------------------------------------------ Select
class GameTile : public QAbstractButton {
public:
    GameTile(const GameInfo& info, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    const GameInfo& info_;
    std::shared_ptr<GameSession> sample_;   // an empty board, only used to draw the preview
};

class SelectScreen : public QWidget {
public:
    explicit SelectScreen(QWidget* parent = nullptr);
    std::function<void(int game_index)> on_pick;
    std::function<void()> on_back;

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    QRectF panel_rect() const;
    std::vector<GameTile*> tiles_;
    RoundButton* back_;
};

// ------------------------------------------------------------------ Setup
class SetupScreen : public QWidget {
public:
    explicit SetupScreen(QWidget* parent = nullptr);
    void set_game(int game_index);
    std::function<void(int game_index, PlayerSetup p1, PlayerSetup p2)> on_start;
    std::function<void()> on_back;

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    struct Layout {
        QRectF panel, rules, box[2], start;
    };
    Layout layout() const;
    struct PlayerBox {
        QLineEdit* name;
        GameButton* type[3];      // human, random, smart ai
        QButtonGroup* group;
    };
    PlayerBox box_[2];
    GameButton* start_;
    RoundButton* back_;
    int game_ = 0;
    std::shared_ptr<GameSession> sample_;
};

// ------------------------------------------------------------------ Game
class GameScreen : public QWidget {
public:
    explicit GameScreen(QWidget* parent = nullptr);
    ~GameScreen() override;

    void start(int game_index, const PlayerSetup& p1, const PlayerSetup& p2);
    std::function<void()> on_home;

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void keyPressEvent(QKeyEvent*) override;

private:
    void new_round();
    void after_change(int mover);   // a move happened -> update owners, animations, next turn
    void prepare_turn();            // human: enable clicks / AI: start thinking
    void on_cell(int r, int c);
    void on_value(int value);       // letter / number picked from the palette
    void update_palette(const std::vector<MoveView>& moves, bool human_turn);
    void run_ai();
    void finish_round();
    void refresh_widgets();
    void toast(const QString& text);
    QString status_text() const;
    int palette_height() const;

    const GameInfo* info_ = nullptr;
    PlayerSetup setup_[2];
    std::shared_ptr<GameSession> session_;
    std::vector<CellView> prev_cells_;
    std::vector<int> owners_;          // who placed each cell (-1 nobody)
    std::deque<int> order_;            // placement order (Infinity fading)
    std::set<int> clickable_;
    int selected_ = -1;                // 4x4: chosen token
    std::optional<int> value_;         // Word / Numerical: chosen letter / number
    int wins_[2] = { 0, 0 };
    int draws_ = 0;
    bool ai_busy_ = false;
    bool stuck_ = false;               // no legal move although the game is not over
    std::set<QThread*> threads_;

    QString toast_;
    QElapsedTimer toast_clock_;

    BoardView* board_;
    PlayerCard* card_[2];
    Palette* palette_;
    RoundButton* home_;
    RoundButton* restart_;
    ResultOverlay* overlay_;
    QTimer repaint_;
};

// ------------------------------------------------------------------ Main window
class MainWindow : public QWidget {
public:
    MainWindow();

private:
    QStackedLayout* stack_;
    MenuScreen* menu_;
    SelectScreen* select_;
    SetupScreen* setup_;
    GameScreen* game_;
};

} // namespace gui
