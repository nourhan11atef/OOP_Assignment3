// =====================================================================================
//  GuiScreens.cpp  -  pages of the app + main window (see GuiScreens.h)
// =====================================================================================
#include "GuiScreens.h"

#include <QApplication>
#include <algorithm>
#include <QKeyEvent>
#include <QtMath>

namespace gui {
using namespace theme;

static PlayerSetup human(const QString& name) { return { name, bgf::PlayerType::HUMAN }; }

// =====================================================================================
//  mini board preview
// =====================================================================================
void draw_preview(QPainter& p, const QRectF& area, const GameInfo& info, const GameSession& fresh) {
    const int R = fresh.rows(), C = fresh.cols();
    p.save();
    p.setRenderHint(QPainter::Antialiasing);

    // a few sample marks so the preview does not look empty
    std::vector<QString> text(R * C);
    std::vector<int> owner(R * C, -1);
    for (int i = 0; i < R * C; ++i) {
        const CellView& cv = fresh.cells()[i];
        if (cv.kind == CellView::Mark) {
            text[i] = cv.text;
            owner[i] = (cv.text == info.symbols[0]) ? 0 : 1;
        }
    }
    int placed = 0;
    if (info.style == MarkStyle::Tile && R == 3 && C == 3) {     // spell CAT on the diagonal
        text[0] = "C"; text[4] = "A"; text[8] = "T";
        owner[0] = 0; owner[4] = 1; owner[8] = 0;
        placed = 4;
    }
    for (int i = 0; i < R * C && placed < 4; ++i) {
        int idx = (info.shape == BoardShape::Connect) ? (R - 1) * C + (i * 3) % C : (i * 7 + 1) % (R * C);
        if (info.shape == BoardShape::Connect && i >= 2) idx -= C;     // stack two discs
        if (fresh.cells()[idx].kind != CellView::Empty || !text[idx].isEmpty()) continue;
        const int who = placed % 2;
        if (info.style == MarkStyle::Tile) text[idx] = QString("CAT").mid(placed % 3, 1);
        else if (info.style == MarkStyle::Number) text[idx] = QString::number(who == 0 ? 2 * placed + 3 : 2 * placed + 2);
        else text[idx] = info.symbols[who];
        owner[idx] = who;
        ++placed;
    }

    auto draw_cell = [&](const QPainterPath& slot, const QRectF& mark, int i, bool hole) {
        if (hole) {
            p.setPen(QPen(QColor(255, 214, 160, 90), 1));
            p.setBrush(QColor(40, 18, 6));
        } else {
            p.setPen(QPen(kInk, 1.6));
            p.setBrush(kParchLight);
        }
        p.drawPath(slot);
        if (fresh.cells()[i].kind == CellView::Hidden || (info.number == 13 && !text[i].isEmpty()))
            draw_card_back(p, mark);
        else if (!text[i].isEmpty())
            draw_mark(p, mark, text[i], owner[i], info.style);
    };

    if (info.shape == BoardShape::Diamond) {
        const qreal s = qMin(area.width(), area.height()) / ((R + C) / 2.0);
        const QPointF ctr = area.center();
        const qreal top = ctr.y() - (R + C) * s / 4.0;
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c) {
                const QPointF cc(ctr.x() + (r - c) * s / 2.0, top + s / 2.0 + (r + c) * s / 2.0);
                const qreal h = s / 2.0 * 0.9;
                QPainterPath path;
                QPolygonF poly;
                poly << cc + QPointF(0, -h) << cc + QPointF(h, 0) << cc + QPointF(0, h) << cc + QPointF(-h, 0);
                path.addPolygon(poly);
                path.closeSubpath();
                draw_cell(path, QRectF(cc.x() - s * 0.3, cc.y() - s * 0.3, s * 0.6, s * 0.6), r * C + c, false);
            }
    } else {
        const qreal s = qMin(area.width() / C, area.height() / R);
        QRectF b(0, 0, C * s, R * s);
        b.moveCenter(area.center());
        if (info.shape == BoardShape::Connect) {
            p.setPen(QPen(kInk, 2));
            p.setBrush(kWoodMid);
            p.drawRoundedRect(b.adjusted(-3, -3, 3, 3), 6, 6);
        }
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c) {
                if (fresh.cell(r, c).kind == CellView::Outside) continue;
                const QRectF cr(b.left() + c * s, b.top() + r * s, s, s);
                QPainterPath path;
                if (info.shape == BoardShape::Connect) path.addEllipse(cr.adjusted(s * 0.1, s * 0.1, -s * 0.1, -s * 0.1));
                else path.addRoundedRect(cr.adjusted(s * 0.06, s * 0.06, -s * 0.06, -s * 0.06), s * 0.15, s * 0.15);
                draw_cell(path, cr, r * C + c, info.shape == BoardShape::Connect);
            }
    }
    p.restore();
}

// =====================================================================================
//  MenuScreen
// =====================================================================================
MenuScreen::MenuScreen(QWidget* parent) : QWidget(parent) {
    play_ = new GameButton("PLAY", GameButton::Green, this);
    exit_ = new GameButton("EXIT", GameButton::Red, this);
    connect(play_, &QAbstractButton::clicked, this, [this] { if (on_play) on_play(); });
    connect(exit_, &QAbstractButton::clicked, this, [this] { if (on_exit) on_exit(); });
    clock_.start();
    ticker_.setInterval(33);
    connect(&ticker_, &QTimer::timeout, this, [this] { if (isVisible()) update(); });
    ticker_.start();
}

QRectF MenuScreen::sign_rect() const {
    const qreal w = qMin<qreal>(640, width() * 0.62);
    const qreal h = qMin<qreal>(470, height() * 0.66);
    return QRectF((width() - w) / 2, height() * 0.5 - h / 2 + 30, w, h);
}

void MenuScreen::resizeEvent(QResizeEvent*) {
    const QRectF s = sign_rect();
    const int bw = int(qMin<qreal>(300, s.width() * 0.5));
    play_->setGeometry(int(s.center().x() - bw / 2), int(s.bottom() - 190), bw, 78);
    exit_->setGeometry(int(s.center().x() - bw * 0.35), int(s.bottom() - 100), int(bw * 0.7), 62);
}

void MenuScreen::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    draw_background(p, rect());
    const qreal t = clock_.elapsed() / 1000.0;

    // floating decorations around the sign
    struct Deco { qreal fx, fy, size; const char* text; int owner; bool star; };
    static const Deco decos[] = {
        { 0.10, 0.22, 110, "X", 0, false }, { 0.88, 0.20, 100, "O", 1, false },
        { 0.08, 0.72, 90, "O", 1, false },  { 0.91, 0.70, 115, "X", 0, false },
        { 0.20, 0.47, 54, "", 0, true },    { 0.80, 0.46, 60, "", 0, true },
        { 0.17, 0.90, 46, "", 0, true },    { 0.84, 0.92, 50, "X", 0, false },
    };
    int k = 0;
    for (const Deco& d : decos) {
        const qreal bob = qSin(t * 1.6 + k * 1.3) * 10;
        const QPointF c(width() * d.fx, height() * d.fy + bob);
        p.save();
        p.translate(c);
        p.rotate(qSin(t + k) * 8);
        if (d.star) draw_star(p, QPointF(0, 0), d.size / 2, true);
        else draw_mark(p, QRectF(-d.size / 2, -d.size / 2, d.size, d.size), d.text, d.owner, MarkStyle::XO);
        p.restore();
        ++k;
    }

    const QRectF s = sign_rect();
    // two ropes holding the sign
    p.setPen(QPen(QColor(120, 80, 40), 6, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(s.left() + 90, 0), QPointF(s.left() + 90, s.top() + 20));
    p.drawLine(QPointF(s.right() - 90, 0), QPointF(s.right() - 90, s.top() + 20));
    draw_wood_panel(p, s, 30, true);
    draw_ribbon(p, QRectF(s.left() + 60, s.top() - 44, s.width() - 120, 88), "BOARD GAMES", kRibbon, 52);

    QRectF title(s.left() + 30, s.top() + 62, s.width() - 60, 96);
    draw_text(p, title, "TIC  TAC  TOE", title_font(qMin<qreal>(74, s.width() * 0.12)), kGold, kInk, 5);
    draw_text(p, QRectF(s.left() + 30, s.top() + 150, s.width() - 60, 40), "11 GAMES  -  ONE FRAMEWORK",
              ui_font(26), QColor(255, 240, 210), kInk, 2.8);

    // three little tiles (X O X) that bounce one after the other
    const qreal gap_top = s.top() + 196, gap_bottom = s.bottom() - 196;
    const qreal ts = qMin<qreal>(66, gap_bottom - gap_top - 6);
    if (ts > 30) {
        const char* marks[3] = { "X", "O", "X" };
        for (int i = 0; i < 3; ++i) {
            const qreal jump = qMax<qreal>(0, qSin(t * 3.0 - i * 0.9)) * 8;
            QRectF tile(s.center().x() - ts / 2 + (i - 1) * (ts + 16),
                        (gap_top + gap_bottom) / 2 - ts / 2 - jump, ts, ts);
            p.setPen(QPen(kInk, 3));
            p.setBrush(kParchLight);
            p.drawRoundedRect(tile, 12, 12);
            draw_mark(p, tile, marks[i], i % 2, MarkStyle::XO);
        }
    }

    draw_text(p, QRectF(0, height() - 46, width(), 34), "CS213 OOP  -  ASSIGNMENT 3  -  FCAI CAIRO UNIVERSITY",
              ui_font(18), QColor(220, 230, 255), QColor(20, 30, 80), 2);
}

// =====================================================================================
//  GameTile + SelectScreen
// =====================================================================================
GameTile::GameTile(const GameInfo& info, QWidget* parent) : QAbstractButton(parent), info_(info) {
    sample_ = info.create(human("P1"), human("P2"));
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
    setToolTip(info.tagline);
}

void GameTile::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = QRectF(rect()).adjusted(8, 12, -8, -10);
    const bool hover = underMouse();
    if (hover) {
        r.translate(0, -6);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 220, 90, 110));
        p.drawRoundedRect(r.adjusted(-6, -6, 6, 6), 26, 26);
    }
    if (isDown()) r.translate(0, 4);
    draw_wood_panel(p, r, 20, false);

    QRectF pv = r.adjusted(18, 16, -18, -58);
    draw_inset(p, pv, 14);
    draw_preview(p, pv.adjusted(12, 10, -12, -10), info_, *sample_);

    draw_text(p, QRectF(r.left() + 8, r.bottom() - 54, r.width() - 16, 42), info_.title.toUpper(),
              ui_font(qMin<qreal>(23, r.width() * 0.1)), Qt::white, kInk, 2.6);

    // number badge (number of the game in the assignment PDF)
    const QRectF badge(r.left() - 6, r.top() - 8, 40, 40);
    draw_glossy(p, badge, kRed, 20, false, false);
    draw_text(p, badge.adjusted(0, -3, 0, -3), QString::number(info_.number), title_font(20), Qt::white, kInk, 2);

    if (info_.smart_ai) {
        const QRectF ai(r.right() - 52, r.top() - 6, 58, 30);
        draw_glossy(p, ai, kOrange, 12, false, false);
        draw_text(p, ai.adjusted(0, -2, 0, -3), "AI", title_font(17), Qt::white, kInk, 2);
    }
}

SelectScreen::SelectScreen(QWidget* parent) : QWidget(parent) {
    const auto& games = all_games();
    for (int i = 0; i < int(games.size()); ++i) {
        auto* t = new GameTile(games[i], this);
        connect(t, &QAbstractButton::clicked, this, [this, i] { if (on_pick) on_pick(i); });
        tiles_.push_back(t);
    }
    back_ = new RoundButton(RoundButton::Back, this);
    back_->setToolTip("Back");
    connect(back_, &QAbstractButton::clicked, this, [this] { if (on_back) on_back(); });
}

QRectF SelectScreen::panel_rect() const {
    const qreal w = qMin<qreal>(1180, width() - 60);
    const qreal h = height() - 150;
    return QRectF((width() - w) / 2, 118, w, h);
}

void SelectScreen::resizeEvent(QResizeEvent*) {
    back_->setGeometry(22, 22, 70, 70);
    const QRectF pr = panel_rect().adjusted(28, 34, -28, -24);
    const int cols = 4, rows = 3;
    const qreal tw = pr.width() / cols, th = pr.height() / rows;
    for (int i = 0; i < int(tiles_.size()); ++i) {
        const int r = i / cols, c = i % cols;
        // the last row has 3 tiles -> centre it
        const int in_row = qMin(cols, int(tiles_.size()) - r * cols);
        const qreal x0 = pr.left() + (cols - in_row) * tw / 2;
        tiles_[i]->setGeometry(int(x0 + c * tw), int(pr.top() + r * th), int(tw), int(th));
    }
}

void SelectScreen::paintEvent(QPaintEvent*) {
    QPainter p(this);
    draw_background(p, rect());
    draw_wood_panel(p, panel_rect(), 28, true);
    draw_ribbon(p, QRectF(width() / 2.0 - 300, 26, 600, 80), "CHOOSE A GAME", kRibbon, 46);
}

// =====================================================================================
//  SetupScreen
// =====================================================================================
static const char* kLineEditStyle =
    "QLineEdit { background: #fbeccb; border: 3px solid #46220a; border-radius: 14px;"
    " padding: 2px 14px; color: #46220a; selection-background-color: #f5aa2d; }"
    "QLineEdit:focus { border-color: #ffb92e; background: #fff6df; }";

SetupScreen::SetupScreen(QWidget* parent) : QWidget(parent) {
    const char* labels[3] = { "HUMAN", "RANDOM", "SMART AI" };
    const GameButton::Color colors[3] = { GameButton::Blue, GameButton::Purple, GameButton::Red };
    for (int i = 0; i < 2; ++i) {
        PlayerBox& b = box_[i];
        b.name = new QLineEdit(this);
        b.name->setStyleSheet(kLineEditStyle);
        b.name->setFont(ui_font(24));
        b.name->setMaxLength(14);
        b.group = new QButtonGroup(this);
        b.group->setExclusive(true);
        for (int k = 0; k < 3; ++k) {
            b.type[k] = new GameButton(labels[k], colors[k], this);
            b.type[k]->setCheckable(true);
            b.group->addButton(b.type[k], k);
        }
        b.type[0]->setChecked(true);
    }
    start_ = new GameButton("START", GameButton::Green, this);
    back_ = new RoundButton(RoundButton::Back, this);
    connect(back_, &QAbstractButton::clicked, this, [this] { if (on_back) on_back(); });
    connect(start_, &QAbstractButton::clicked, this, [this] {
        PlayerSetup ps[2];
        for (int i = 0; i < 2; ++i) {
            ps[i].name = box_[i].name->text().trimmed();
            if (ps[i].name.isEmpty()) ps[i].name = QString("Player %1").arg(i + 1);
            const int t = box_[i].group->checkedId();
            ps[i].type = t == 1 ? bgf::PlayerType::RANDOM : t == 2 ? bgf::PlayerType::AI : bgf::PlayerType::HUMAN;
        }
        if (on_start) on_start(game_, ps[0], ps[1]);
    });
}

void SetupScreen::set_game(int index) {
    game_ = index;
    const GameInfo& info = all_games()[index];
    sample_ = info.create(human("P1"), human("P2"));
    for (int i = 0; i < 2; ++i) {
        if (box_[i].name->text().isEmpty()) box_[i].name->setText(QString("Player %1").arg(i + 1));
        box_[i].type[2]->setEnabled(info.smart_ai);
        box_[i].type[2]->setToolTip(info.smart_ai ? "Minimax AI of this game" : "This game has no Smart AI");
        if (!info.smart_ai && box_[i].type[2]->isChecked()) box_[i].type[0]->setChecked(true);
    }
    update();
}

SetupScreen::Layout SetupScreen::layout() const {
    Layout L;
    const qreal w = qMin<qreal>(1120, width() - 60);
    const qreal h = qMin<qreal>(620, height() - 140);
    L.panel = QRectF((width() - w) / 2, 116, w, h);
    L.rules = QRectF(L.panel.left() + 34, L.panel.top() + 52, w * 0.42, h - 52 - 120);
    const qreal bx = L.rules.right() + 30;
    const qreal bw = L.panel.right() - 34 - bx;
    const qreal bh = (h - 52 - 120 - 22) / 2;
    L.box[0] = QRectF(bx, L.panel.top() + 52, bw, bh);
    L.box[1] = QRectF(bx, L.box[0].bottom() + 22, bw, bh);
    L.start = QRectF(L.panel.center().x() - 150, L.panel.bottom() - 100, 300, 76);
    return L;
}

void SetupScreen::resizeEvent(QResizeEvent*) {
    back_->setGeometry(22, 22, 70, 70);
    const Layout L = layout();
    for (int i = 0; i < 2; ++i) {
        const QRectF b = L.box[i];
        box_[i].name->setGeometry(int(b.left() + 20), int(b.top() + 52), int(b.width() - 40), 50);
        const qreal tw = (b.width() - 40 - 2 * 12) / 3;
        const qreal ty = qMin(b.top() + 114, b.bottom() - 70);
        for (int k = 0; k < 3; ++k)
            box_[i].type[k]->setGeometry(int(b.left() + 20 + k * (tw + 12)), int(ty), int(tw), 60);
    }
    start_->setGeometry(L.start.toRect());
}

void SetupScreen::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    draw_background(p, rect());
    const GameInfo& info = all_games()[game_];
    const Layout L = layout();

    draw_wood_panel(p, L.panel, 28, true);
    draw_ribbon(p, QRectF(width() / 2.0 - 330, 24, 660, 80), info.title.toUpper(), kRibbon, 40);

    // rules parchment with a preview on top
    draw_parchment(p, L.rules, 18);
    const qreal pvh = L.rules.height() * 0.42;
    QRectF pv(L.rules.center().x() - pvh * 0.75, L.rules.top() + 18, pvh * 1.5, pvh);
    if (sample_) draw_preview(p, pv, info, *sample_);
    QRectF head(L.rules.left() + 16, pv.bottom() + 8, L.rules.width() - 32, 36);
    draw_text(p, head, "HOW TO PLAY", title_font(28), kOrange, kInk, 3);
    p.setPen(kInk);
    p.setFont(ui_font(19));
    p.drawText(QRectF(L.rules.left() + 24, head.bottom() + 6, L.rules.width() - 48,
                      L.rules.bottom() - head.bottom() - 16),
               Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, QString(info.rules).replace('\n', ' '));

    // player boxes
    for (int i = 0; i < 2; ++i) {
        const QRectF b = L.box[i];
        draw_inset(p, b, 18);
        const QRectF icon(b.left() + 16, b.top() + 6, 44, 44);
        draw_mark(p, icon, info.symbols[i], i, info.style);
        draw_text(p, QRectF(icon.right() + 8, b.top() + 8, b.width() - 90, 40),
                  QString("PLAYER %1  -  %2").arg(i + 1).arg(info.symbols[i]), ui_font(24),
                  player_color(i).lighter(130), kInk, 2.6, Qt::AlignLeft);
    }
}

// =====================================================================================
//  GameScreen
// =====================================================================================
GameScreen::GameScreen(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    board_ = new BoardView(this);
    card_[0] = new PlayerCard(0, this);
    card_[1] = new PlayerCard(1, this);
    palette_ = new Palette(this);
    home_ = new RoundButton(RoundButton::Home, this);
    restart_ = new RoundButton(RoundButton::Restart, this);
    home_->setToolTip("Main menu");
    restart_->setToolTip("Restart round");
    overlay_ = new ResultOverlay(this);

    board_->on_click = [this](int r, int c) { on_cell(r, c); };
    palette_->on_pick = [this](int v) { on_value(v); };
    connect(home_, &QAbstractButton::clicked, this, [this] {
        session_.reset();                 // a running AI thread will be ignored
        overlay_->hide();
        if (on_home) on_home();
    });
    connect(restart_, &QAbstractButton::clicked, this, [this] { new_round(); });
    connect(overlay_->replay_button(), &QAbstractButton::clicked, this, [this] { new_round(); });
    connect(overlay_->menu_button(), &QAbstractButton::clicked, this, [this] {
        session_.reset();
        overlay_->hide();
        if (on_home) on_home();
    });
    repaint_.setInterval(120);            // status bar text animation (toast fading)
    connect(&repaint_, &QTimer::timeout, this, [this] { if (!toast_.isEmpty()) update(); });
    repaint_.start();
}

GameScreen::~GameScreen() {
    for (QThread* t : threads_) t->wait();    // never destroy a running thread
}

void GameScreen::start(int game_index, const PlayerSetup& p1, const PlayerSetup& p2) {
    info_ = &all_games()[game_index];
    setup_[0] = p1;
    setup_[1] = p2;
    wins_[0] = wins_[1] = draws_ = 0;
    for (int i = 0; i < 2; ++i) card_[i]->set_info(info_, setup_[i].name, setup_[i].type);
    new_round();
    setFocus();
}

void GameScreen::new_round() {
    if (!info_) return;
    overlay_->hide();
    session_ = info_->create(setup_[0], setup_[1]);     // brand new Board + Players + GameEngine
    ai_busy_ = false;
    stuck_ = false;
    selected_ = -1;
    value_.reset();
    toast_.clear();
    prev_cells_ = session_->cells();
    owners_.assign(prev_cells_.size(), -1);
    order_.clear();
    for (int i = 0; i < int(prev_cells_.size()); ++i) {    // 4x4 starts with tokens on the board
        if (prev_cells_[i].kind != CellView::Mark) continue;
        owners_[i] = prev_cells_[i].text == info_->symbols[0] ? 0 : 1;
    }
    board_->set_game(info_, session_);
    board_->set_owners(owners_);
    palette_->set_selected(std::nullopt);
    resizeEvent(nullptr);
    prepare_turn();
}

void GameScreen::after_change(int mover) {
    const auto& now = session_->cells();
    std::vector<int> fresh;
    for (int i = 0; i < int(now.size()); ++i) {
        const CellView& a = prev_cells_[i];
        const CellView& b = now[i];
        if (a.kind == b.kind && a.text == b.text) continue;
        if (b.kind == CellView::Empty) {                       // a mark left this cell
            owners_[i] = -1;
            order_.erase(std::remove(order_.begin(), order_.end(), i), order_.end());
        } else {                                               // a mark arrived
            if (b.text == info_->symbols[0] && info_->style != MarkStyle::Tile) owners_[i] = 0;
            else if (b.text == info_->symbols[1] && info_->style != MarkStyle::Tile) owners_[i] = 1;
            else owners_[i] = mover;
            order_.push_back(i);
            fresh.push_back(i);
        }
    }
    prev_cells_ = now;
    board_->set_owners(owners_);
    board_->set_last_move(fresh);
    board_->set_fading(info_->fades_oldest && order_.size() >= 6 ? order_.front() : -1);
    selected_ = -1;

    if (session_->is_over()) {
        board_->set_interactive(false);
        board_->set_targets({});
        board_->set_selected(-1);
        refresh_widgets();
        auto s = session_;
        QTimer::singleShot(900, this, [this, s] { if (s == session_) finish_round(); });
        return;
    }
    prepare_turn();
}

void GameScreen::prepare_turn() {
    board_->set_selected(-1);
    board_->set_targets({});
    clickable_.clear();

    if (session_->current_is_human()) {
        const int turn = session_->turn();
        const auto moves = session_->valid_moves();
        for (const MoveView& m : moves) {
            if (info_->input == InputKind::Slide) clickable_.insert(m.from_x * session_->cols() + m.from_y);
            else clickable_.insert(m.x * session_->cols() + m.y);
        }
        board_->set_clickable(clickable_);
        board_->set_interactive(true);
        // Safety net: the board says "still playing" but gives no legal move.
        // The GUI cannot invent the rules, so it just reports it instead of freezing.
        stuck_ = moves.empty();

        update_palette(moves, true);
        QString ghost;
        if (info_->input == InputKind::Cell || info_->input == InputKind::Column) ghost = info_->symbols[turn];
        if (value_) ghost = info_->input == InputKind::Letter ? QString(QChar(*value_)) : QString::number(*value_);
        board_->set_ghost(ghost, turn);
    } else {
        board_->set_interactive(false);
        board_->set_clickable({});
        update_palette({}, false);
        auto s = session_;
        // small pause so people can follow the computer's moves
        QTimer::singleShot(session_->player_type(1 - session_->turn()) == bgf::PlayerType::HUMAN ? 450 : 650,
                           this, [this, s] { if (s == session_) run_ai(); });
    }
    refresh_widgets();
}

// Letters A-Z (Word) or numbers 1-9 (Numerical). A number is enabled only if the
// board says it is a legal value for the current player (odd / even, not used yet).
void GameScreen::update_palette(const std::vector<MoveView>& moves, bool human_turn) {
    if (info_->input != InputKind::Letter && info_->input != InputKind::Number) return;
    std::vector<Palette::Item> items;
    if (info_->input == InputKind::Letter) {
        for (char ch = 'A'; ch <= 'Z'; ++ch) items.push_back({ QString(QChar(ch)), ch, human_turn });
    } else {
        for (int n = 1; n <= 9; ++n) {
            bool ok = false;
            for (const MoveView& m : moves) if (m.value == n) ok = true;
            items.push_back({ QString::number(n), n, ok && human_turn });
        }
    }
    palette_->set_items(items, info_->style, session_->turn());
    value_ = palette_->selected();
}

void GameScreen::on_value(int v) {
    value_ = v;
    if (session_ && session_->current_is_human())
        board_->set_ghost(info_->input == InputKind::Letter ? QString(QChar(v)) : QString::number(v), session_->turn());
    update();
}

void GameScreen::on_cell(int r, int c) {
    if (!session_ || ai_busy_ || !session_->current_is_human()) return;
    const int idx = r * session_->cols() + c;
    const int mover = session_->turn();
    bool ok = false;

    switch (info_->input) {
    case InputKind::Cell:
        ok = session_->play(r, c, std::nullopt, std::nullopt);
        break;
    case InputKind::Column:                    // FourInARowBoard only reads the column
        ok = session_->play(0, c, std::nullopt, std::nullopt);
        break;
    case InputKind::Letter:
    case InputKind::Number:
        if (!value_) {
            toast(info_->input == InputKind::Letter ? "PICK A LETTER FIRST!" : "PICK A NUMBER FIRST!");
            board_->shake();
            return;
        }
        ok = session_->play(r, c, *value_, std::nullopt);
        break;
    case InputKind::Slide: {
        if (clickable_.count(idx)) {           // clicked one of my movable tokens -> select it
            selected_ = idx;
            std::set<int> targets;
            for (const MoveView& m : session_->valid_moves())
                if (m.from_x == r && m.from_y == c) targets.insert(m.x * session_->cols() + m.y);
            board_->set_selected(idx);
            board_->set_targets(targets);
            board_->set_ghost(info_->symbols[mover], mover);
            refresh_widgets();
            return;
        }
        if (selected_ < 0) {
            toast("CLICK ONE OF YOUR TOKENS FIRST");
            board_->shake();
            return;
        }
        const int sr = selected_ / session_->cols(), sc = selected_ % session_->cols();
        ok = session_->play(r, c, std::nullopt, std::make_pair(sr, sc));
        break;
    }
    }

    if (!ok) {
        board_->shake();
        toast("INVALID MOVE!");
        return;
    }
    if (info_->input == InputKind::Number || info_->input == InputKind::Letter) {
        value_.reset();
        palette_->set_selected(std::nullopt);
    }
    toast_.clear();
    after_change(mover);
}

void GameScreen::run_ai() {
    if (!session_ || session_->is_over() || session_->current_is_human() || ai_busy_) return;
    ai_busy_ = true;
    const int mover = session_->turn();
    refresh_widgets();

    // The Smart AI can take a few seconds (Word game), so it runs in a worker thread.
    // While it thinks, the GUI only reads the cached snapshot of the session.
    auto s = session_;
    auto ok = std::make_shared<bool>(false);
    QThread* th = QThread::create([s, ok] { *ok = s->step_ai(); });
    threads_.insert(th);
    connect(th, &QThread::finished, this, [this, th, s, ok, mover] {
        threads_.erase(th);
        th->deleteLater();
        if (s != session_) return;           // restarted / left while the AI was thinking
        ai_busy_ = false;
        s->refresh();
        if (!*ok) {
            stuck_ = true;                   // choose_move() returned nothing
            refresh_widgets();
            return;
        }
        after_change(mover);
    });
    th->start();
}

void GameScreen::finish_round() {
    const int w = session_->winner();
    if (w >= 0) ++wins_[w]; else ++draws_;
    refresh_widgets();
    if (w >= 0)
        overlay_->show_result("VICTORY!", session_->player_name(w).toUpper() + " WINS!", 3, w);
    else
        overlay_->show_result("DRAW!", "IT'S A DRAW!", 1, -1);
}

void GameScreen::refresh_widgets() {
    if (!session_) return;
    const auto sc = session_->scores();
    for (int i = 0; i < 2; ++i) {
        const bool active = !session_->is_over() && !stuck_ && session_->turn() == i;
        std::optional<int> pts;
        if (sc) pts = (i == 0 ? sc->first : sc->second);
        card_[i]->set_state(active, active && !stuck_ && session_->player_type(i) != bgf::PlayerType::HUMAN, wins_[i], pts);
    }
    const bool pal = info_->input == InputKind::Letter || info_->input == InputKind::Number;
    palette_->setVisible(pal);
    resizeEvent(nullptr);
    update();
}

void GameScreen::toast(const QString& text) {
    toast_ = text;
    toast_clock_.restart();
    update();
}

QString GameScreen::status_text() const {
    if (!session_) return {};
    if (session_->is_over()) return session_->status_message().toUpper();
    if (stuck_) return "No legal move left - but the board did not end the game";
    const int t = session_->turn();
    const QString name = session_->player_name(t);
    if (!session_->current_is_human()) return name + " is thinking...";
    switch (info_->input) {
    case InputKind::Column: return name + ", choose a column";
    case InputKind::Letter: return name + ", pick a letter, then a square";
    case InputKind::Number:
        return name + ", pick " + (t == 0 ? "an ODD" : "an EVEN") + " number, then a square";
    case InputKind::Slide:
        return selected_ >= 0 ? name + ", click a green square to move there"
                              : name + ", click one of your " + info_->symbols[t] + " tokens";
    default: return name + ", place your " + info_->symbols[t];
    }
}

int GameScreen::palette_height() const {
    if (!info_ || (info_->input != InputKind::Letter && info_->input != InputKind::Number)) return 0;
    return info_->input == InputKind::Letter ? 120 : 84;
}

void GameScreen::resizeEvent(QResizeEvent*) {
    const int W = width(), H = height();
    home_->setGeometry(22, 18, 70, 70);
    restart_->setGeometry(W - 92, 18, 70, 70);
    overlay_->setGeometry(rect());

    const int top = 104, status_h = 62, ph = palette_height();
    const int bottom = H - 18 - status_h - (ph ? ph + 8 : 0);
    const int card_w = qBound(210, int(W * 0.18), 270);
    const int card_h = qMin(bottom - top, 460);
    const int card_y = top + (bottom - top - card_h) / 2;
    card_[0]->setGeometry(16, card_y, card_w, card_h);
    card_[1]->setGeometry(W - 16 - card_w, card_y, card_w, card_h);
    board_->setGeometry(16 + card_w + 8, top - 6, W - 2 * (16 + card_w + 8), bottom - top + 12);
    if (ph) palette_->setGeometry(16 + card_w, bottom + 4, W - 2 * (16 + card_w), ph);
}

void GameScreen::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    draw_background(p, rect());
    if (!info_) return;
    draw_ribbon(p, QRectF(width() / 2.0 - 280, 16, 560, 72), info_->title.toUpper(), kRibbon, 38);

    // status bar
    QRectF bar(width() / 2.0 - qMin(460, width() / 2 - 120), height() - 18 - 62,
               2 * qMin(460, width() / 2 - 120), 60);
    draw_parchment(p, bar, 18);
    QString text = status_text();
    QColor col = kInk;
    if (!toast_.isEmpty() && toast_clock_.elapsed() < 1600) { text = toast_; col = QColor(210, 40, 30); }
    else toast_.clear();
    QString extra = session_ ? session_->extra_info() : QString();
    if (session_ && !session_->is_over()) {
        const QString mv = QString("MOVE %1").arg(session_->moves() + 1);
        extra = extra.isEmpty() ? mv : extra + "   |   " + mv;
    }
    draw_text(p, bar.adjusted(22, 4, -22, extra.isEmpty() ? -4 : -22), text, ui_font(24),
              col == kInk ? QColor(255, 250, 235) : QColor(255, 236, 230), col, 2.2);
    if (!extra.isEmpty())
        draw_text(p, bar.adjusted(22, 34, -22, -3), extra, ui_font(15), QColor(140, 90, 40),
                  QColor(0, 0, 0, 0), 0, Qt::AlignCenter, false);
}

void GameScreen::keyPressEvent(QKeyEvent* e) {
    if (!session_ || !session_->current_is_human()) return;
    const QString t = e->text().toUpper();
    if (t.size() != 1) return;
    const QChar ch = t[0];
    if (info_->input == InputKind::Letter && ch >= 'A' && ch <= 'Z') {
        palette_->set_selected(ch.unicode());
        on_value(ch.unicode());
    } else if (info_->input == InputKind::Number && ch >= '1' && ch <= '9') {
        const int n = ch.digitValue();
        for (const MoveView& m : session_->valid_moves())
            if (m.value == n) { palette_->set_selected(n); on_value(n); break; }
    }
}

// =====================================================================================
//  MainWindow
// =====================================================================================
MainWindow::MainWindow() {
    setWindowTitle("FCAI Board Games - CS213 Assignment 3");
    setMinimumSize(1100, 720);
    resize(1280, 820);

    stack_ = new QStackedLayout(this);
    stack_->setContentsMargins(0, 0, 0, 0);
    menu_ = new MenuScreen;
    select_ = new SelectScreen;
    setup_ = new SetupScreen;
    game_ = new GameScreen;
    stack_->addWidget(menu_);
    stack_->addWidget(select_);
    stack_->addWidget(setup_);
    stack_->addWidget(game_);

    menu_->on_play = [this] { stack_->setCurrentWidget(select_); };
    menu_->on_exit = [] { QApplication::quit(); };
    select_->on_back = [this] { stack_->setCurrentWidget(menu_); };
    select_->on_pick = [this](int i) { setup_->set_game(i); stack_->setCurrentWidget(setup_); };
    setup_->on_back = [this] { stack_->setCurrentWidget(select_); };
    setup_->on_start = [this](int i, PlayerSetup a, PlayerSetup b) {
        stack_->setCurrentWidget(game_);
        game_->start(i, a, b);
    };
    game_->on_home = [this] { stack_->setCurrentWidget(select_); };
}

} // namespace gui
