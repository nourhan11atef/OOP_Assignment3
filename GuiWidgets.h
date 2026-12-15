#pragma once
// =====================================================================================
//  GuiWidgets.h  -  reusable custom-painted Qt widgets:
//     GameButton   : glossy candy button (green / red / orange / blue / wood)
//     RoundButton  : round wooden icon button (home, restart, back)
//     BoardView    : draws ANY board shape (square, diamond, pyramid, connect-4) + clicks
//     PlayerCard   : wooden card with the player's avatar, name, type, wins, turn glow
//     Palette      : row of letter tiles / number coins (Word and Numerical games)
//     ResultOverlay: "VICTORY / DRAW" pop-up with stars and confetti
// =====================================================================================

#include "GuiSession.h"
#include "GuiTheme.h"

#include <QAbstractButton>
#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <map>
#include <set>
#include <vector>

namespace gui {

// ------------------------------------------------------------------ GameButton
class GameButton : public QAbstractButton {
public:
    enum Color { Green, Red, Orange, Blue, Wood, Purple };
    GameButton(const QString& text, Color color, QWidget* parent = nullptr);
    void set_color(Color c) { color_ = c; update(); }
    QSize sizeHint() const override { return { 220, 66 }; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    Color color_;
};

// ------------------------------------------------------------------ RoundButton
class RoundButton : public QAbstractButton {
public:
    enum Icon { Home, Restart, Back };
    RoundButton(Icon icon, QWidget* parent = nullptr);
    QSize sizeHint() const override { return { 64, 64 }; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    Icon icon_;
};

// ------------------------------------------------------------------ BoardView
class BoardView : public QWidget {
public:
    explicit BoardView(QWidget* parent = nullptr);

    void set_game(const GameInfo* info, std::shared_ptr<GameSession> session);
    void set_owners(const std::vector<int>& owners) { owners_ = owners; update(); }
    void set_interactive(bool on) { interactive_ = on; update(); }
    void set_clickable(const std::set<int>& cells) { clickable_ = cells; update(); }
    void set_ghost(const QString& text, int owner) { ghost_text_ = text; ghost_owner_ = owner; update(); }
    void set_selected(int idx) { selected_ = idx; update(); }
    void set_targets(const std::set<int>& cells) { targets_ = cells; update(); }
    void set_fading(int idx) { fading_ = idx; update(); }
    void set_last_move(const std::vector<int>& cells);   // glow + pop/drop animation
    void shake();

    std::function<void(int r, int c)> on_click;

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    struct Geo {
        bool exists = false;     // false for cells outside the pyramid
        QPainterPath shape;      // the slot outline
        QRectF mark;             // where the mark is drawn
    };
    void compute_geometry();
    int hit(const QPointF& pt) const;     // cell index under the mouse or -1
    int hover_cell() const;               // cell that the hover preview belongs to
    void draw_frame(QPainter& p);
    void draw_slot(QPainter& p, int idx);

    const GameInfo* info_ = nullptr;
    std::shared_ptr<GameSession> session_;
    std::vector<Geo> geo_;
    QRectF board_rect_;
    qreal cell_ = 0;

    std::vector<int> owners_;
    bool interactive_ = false;
    std::set<int> clickable_;
    QString ghost_text_;
    int ghost_owner_ = -1;
    int selected_ = -1;
    std::set<int> targets_;
    int fading_ = -1;
    std::vector<int> last_move_;
    int hover_ = -1;

    QElapsedTimer clock_;
    std::map<int, qint64> pop_start_;
    qint64 shake_start_ = -100000;
    QTimer ticker_;
};

// ------------------------------------------------------------------ PlayerCard
class PlayerCard : public QWidget {
public:
    explicit PlayerCard(int index, QWidget* parent = nullptr);
    void set_info(const GameInfo* info, const QString& name, bgf::PlayerType type);
    void set_state(bool active, bool thinking, int wins, std::optional<int> points);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    int index_;
    const GameInfo* info_ = nullptr;
    QString name_;
    bgf::PlayerType type_ = bgf::PlayerType::HUMAN;
    bool active_ = false, thinking_ = false;
    int wins_ = 0;
    std::optional<int> points_;
    QElapsedTimer clock_;
    QTimer ticker_;
};

// ------------------------------------------------------------------ Palette
class Palette : public QWidget {
public:
    struct Item {
        QString label;
        int value = 0;
        bool enabled = true;
    };
    explicit Palette(QWidget* parent = nullptr);
    void set_items(const std::vector<Item>& items, MarkStyle style, int owner);
    void set_selected(std::optional<int> value) { selected_ = value; update(); }
    std::optional<int> selected() const { return selected_; }
    int preferred_height(int width) const;

    std::function<void(int value)> on_pick;

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    std::vector<QRectF> layout_rects() const;
    std::vector<Item> items_;
    MarkStyle style_ = MarkStyle::Tile;
    int owner_ = 0;
    std::optional<int> selected_;
    int hover_ = -1;
};

// ------------------------------------------------------------------ ResultOverlay
class ResultOverlay : public QWidget {
public:
    explicit ResultOverlay(QWidget* parent = nullptr);
    void show_result(const QString& banner, const QString& message, int stars, int owner);
    GameButton* replay_button() const { return replay_; }
    GameButton* menu_button() const { return menu_; }

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    QRectF panel_rect() const;
    struct Particle { QPointF pos, vel; QColor color; qreal size, angle, spin; };
    QString banner_, message_;
    int stars_ = 0, owner_ = -1;
    std::vector<Particle> confetti_;
    QElapsedTimer clock_;
    QTimer ticker_;
    GameButton* replay_;
    GameButton* menu_;
};

// Qt 5 / Qt 6 compatible mouse position
QPointF event_pos(const QMouseEvent* e);

} // namespace gui
