// =====================================================================================
//  GuiWidgets.cpp  -  implementation of the custom widgets (see GuiWidgets.h)
// =====================================================================================
#include "GuiWidgets.h"

#include <QMouseEvent>
#include <QRandomGenerator>
#include <QtMath>

namespace gui {
using namespace theme;

QPointF event_pos(const QMouseEvent* e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position();
#else
    return e->localPos();
#endif
}

// small easing helpers for the animations (t goes from 0 to 1)
static qreal ease_out_back(qreal t) {
    const qreal c1 = 1.70158, c3 = c1 + 1;
    return 1 + c3 * qPow(t - 1, 3) + c1 * qPow(t - 1, 2);
}
static qreal ease_out_bounce(qreal t) {
    const qreal n = 7.5625, d = 2.75;
    if (t < 1 / d) return n * t * t;
    if (t < 2 / d) { t -= 1.5 / d; return n * t * t + 0.75; }
    if (t < 2.5 / d) { t -= 2.25 / d; return n * t * t + 0.9375; }
    t -= 2.625 / d;
    return n * t * t + 0.984375;
}

// =====================================================================================
//  GameButton
// =====================================================================================
GameButton::GameButton(const QString& text, Color color, QWidget* parent)
    : QAbstractButton(parent), color_(color) {
    setText(text);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);       // repaint when the mouse enters / leaves
}

void GameButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    QColor base;
    switch (color_) {
    case Green:  base = kGreen; break;
    case Red:    base = kRed; break;
    case Orange: base = kOrange; break;
    case Blue:   base = kBlue; break;
    case Purple: base = kPurple; break;
    default:     base = QColor(196, 128, 66); break;
    }
    const bool toggle_off = isCheckable() && !isChecked();
    if (toggle_off) base = QColor(150, 104, 66);          // un-selected toggle looks like plain wood
    if (!isEnabled()) base = QColor(128, 118, 108);

    const QRectF r = QRectF(rect()).adjusted(4, 4, -4, -4);
    const bool hover = underMouse() && isEnabled();
    const qreal radius = r.height() * 0.32;

    if (isCheckable() && isChecked()) {                   // golden glow around the chosen toggle
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 220, 90, 150));
        p.drawRoundedRect(QRectF(rect()).adjusted(0, 0, 0, 0), radius + 3, radius + 3);
    }
    draw_glossy(p, r, base, radius, hover, isDown());

    QRectF body = r.adjusted(0, 0, 0, -qMax<qreal>(4, r.height() * 0.11));
    if (isDown()) body.translate(0, 3);
    p.setOpacity(isEnabled() ? (toggle_off ? 0.85 : 1.0) : 0.55);
    draw_text(p, body.adjusted(8, 0, -8, 0), text(), ui_font(r.height() * 0.42),
              Qt::white, kInk, 2.6);
}

// =====================================================================================
//  RoundButton
// =====================================================================================
RoundButton::RoundButton(Icon icon, QWidget* parent) : QAbstractButton(parent), icon_(icon) {
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
}

void RoundButton::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal s = qMin(width(), height()) - 8;
    QRectF r((width() - s) / 2, (height() - s) / 2 - 2, s, s);
    if (isDown()) r.translate(0, 3);

    p.setPen(QPen(kInk, 3));
    p.setBrush(QColor(110, 60, 22));
    p.drawEllipse(r.translated(0, 4));                      // 3D bottom
    QRadialGradient g(r.center() - QPointF(s * 0.15, s * 0.2), s * 0.7);
    QColor base = underMouse() ? QColor(255, 196, 90) : kOrange;
    g.setColorAt(0, base.lighter(140));
    g.setColorAt(0.6, base);
    g.setColorAt(1, base.darker(130));
    p.setBrush(g);
    p.drawEllipse(r);
    p.setPen(QPen(QColor(255, 255, 255, 110), 2));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(r.adjusted(5, 5, -5, -5));

    // the icon is built as a path, then stroked thick-dark then white
    QPainterPath icon;
    const QPointF c = r.center();
    const qreal k = s * 0.22;
    if (icon_ == Home) {
        icon.moveTo(c + QPointF(-k * 1.2, -k * 0.05));
        icon.lineTo(c + QPointF(0, -k * 1.15));
        icon.lineTo(c + QPointF(k * 1.2, -k * 0.05));
        icon.moveTo(c + QPointF(-k * 0.8, -k * 0.35));
        icon.lineTo(c + QPointF(-k * 0.8, k * 0.95));
        icon.lineTo(c + QPointF(k * 0.8, k * 0.95));
        icon.lineTo(c + QPointF(k * 0.8, -k * 0.35));
    } else if (icon_ == Restart) {
        QRectF arc(c.x() - k, c.y() - k, 2 * k, 2 * k);
        icon.arcMoveTo(arc, 60);
        icon.arcTo(arc, 60, 280);
        QPointF end = icon.currentPosition();
        icon.moveTo(end + QPointF(-k * 0.55, -k * 0.15));
        icon.lineTo(end);
        icon.lineTo(end + QPointF(k * 0.05, -k * 0.6));
    } else { // Back
        icon.moveTo(c + QPointF(k * 1.0, 0));
        icon.lineTo(c + QPointF(-k * 1.0, 0));
        icon.moveTo(c + QPointF(-k * 0.2, -k * 0.85));
        icon.lineTo(c + QPointF(-k * 1.05, 0));
        icon.lineTo(c + QPointF(-k * 0.2, k * 0.85));
    }
    p.strokePath(icon, QPen(kInk, s * 0.15, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.strokePath(icon, QPen(Qt::white, s * 0.08, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
}

// =====================================================================================
//  BoardView
// =====================================================================================
BoardView::BoardView(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    clock_.start();
    ticker_.setInterval(16);                 // ~60 fps, but we only repaint while animating
    connect(&ticker_, &QTimer::timeout, this, [this] {
        const qint64 now = clock_.elapsed();
        for (auto it = pop_start_.begin(); it != pop_start_.end();)
            it = (now - it->second > 700) ? pop_start_.erase(it) : std::next(it);
        const bool animating = !pop_start_.empty() || now - shake_start_ < 450 ||
                               selected_ >= 0 || !targets_.empty() || fading_ >= 0;
        if (animating) update();
    });
    ticker_.start();
}

void BoardView::set_game(const GameInfo* info, std::shared_ptr<GameSession> session) {
    info_ = info;
    session_ = std::move(session);
    owners_.assign(session_ ? session_->rows() * session_->cols() : 0, -1);
    clickable_.clear();
    targets_.clear();
    last_move_.clear();
    pop_start_.clear();
    selected_ = fading_ = hover_ = -1;
    ghost_text_.clear();
    compute_geometry();
    update();
}

void BoardView::set_last_move(const std::vector<int>& cells) {
    last_move_ = cells;
    for (int idx : cells) pop_start_[idx] = clock_.elapsed();
    update();
}

void BoardView::shake() {
    shake_start_ = clock_.elapsed();
    update();
}

void BoardView::resizeEvent(QResizeEvent*) { compute_geometry(); }

void BoardView::compute_geometry() {
    geo_.clear();
    if (!session_ || !info_) return;
    const int R = session_->rows(), C = session_->cols();
    geo_.assign(R * C, Geo{});
    const QRectF area = QRectF(rect()).adjusted(16, 16, -16, -16);

    if (info_->shape == BoardShape::Diamond) {
        // the 5x5 matrix is turned 45 degrees: u = r - c goes left/right, v = r + c goes down
        const qreal s = qMin(area.width(), area.height()) / ((R + C) / 2.0 + 0.7);
        cell_ = s;
        const QPointF ctr = area.center();
        const qreal top = ctr.y() - (R + C) * s / 4.0;
        board_rect_ = QRectF(ctr.x() - (R + C) * s / 4.0, top, (R + C) * s / 2.0, (R + C) * s / 2.0);
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                Geo& g = geo_[r * C + c];
                g.exists = true;
                const QPointF cc(ctr.x() + (r - c) * s / 2.0 + (C - R) * s / 4.0,
                                 top + s / 2.0 + (r + c) * s / 2.0);
                const qreal h = s / 2.0 * 0.92;
                QPolygonF poly;
                poly << cc + QPointF(0, -h) << cc + QPointF(h, 0) << cc + QPointF(0, h) << cc + QPointF(-h, 0);
                g.shape.addPolygon(poly);
                g.shape.closeSubpath();
                const qreal m = s * 0.56;
                g.mark = QRectF(cc.x() - m / 2, cc.y() - m / 2, m, m);
            }
        }
        return;
    }

    const qreal frame = 26;
    const qreal s = qMin((area.width() - 2 * frame) / C, (area.height() - 2 * frame) / R);
    cell_ = s;
    board_rect_ = QRectF(0, 0, C * s, R * s);
    board_rect_.moveCenter(area.center());
    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            Geo& g = geo_[r * C + c];
            g.exists = session_->cell(r, c).kind != CellView::Outside;
            const QRectF cr(board_rect_.left() + c * s, board_rect_.top() + r * s, s, s);
            const qreal gap = s * 0.06;
            if (info_->shape == BoardShape::Connect)
                g.shape.addEllipse(cr.adjusted(s * 0.09, s * 0.09, -s * 0.09, -s * 0.09));
            else
                g.shape.addRoundedRect(cr.adjusted(gap, gap, -gap, -gap), s * 0.14, s * 0.14);
            g.mark = cr.adjusted(s * 0.03, s * 0.03, -s * 0.03, -s * 0.03);
        }
    }
}

int BoardView::hit(const QPointF& pt) const {
    if (!session_ || geo_.empty()) return -1;
    if (info_->shape == BoardShape::Connect) {      // anywhere inside a column counts
        if (!board_rect_.adjusted(0, -20, 0, 20).contains(pt)) return -1;
        const int c = qBound(0, int((pt.x() - board_rect_.left()) / cell_), session_->cols() - 1);
        const int r = qBound(0, int((pt.y() - board_rect_.top()) / cell_), session_->rows() - 1);
        return r * session_->cols() + c;
    }
    for (int i = 0; i < int(geo_.size()); ++i)
        if (geo_[i].exists && geo_[i].shape.contains(pt)) return i;
    return -1;
}

int BoardView::hover_cell() const {
    if (!interactive_ || hover_ < 0 || !session_) return -1;
    if (info_->shape == BoardShape::Connect) {       // ghost disc lands on the clickable cell of the column
        const int c = hover_ % session_->cols();
        for (int idx : clickable_)
            if (idx % session_->cols() == c) return idx;
        return -1;
    }
    return clickable_.count(hover_) ? hover_ : -1;
}

void BoardView::mouseMoveEvent(QMouseEvent* e) {
    const int h = hit(event_pos(e));
    if (h != hover_) {
        hover_ = h;
        setCursor(hover_cell() >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void BoardView::leaveEvent(QEvent*) {
    hover_ = -1;
    update();
}

void BoardView::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !interactive_) return;
    const int idx = hit(event_pos(e));
    if (idx >= 0 && on_click) on_click(idx / session_->cols(), idx % session_->cols());
}

// one wooden shape (used for the pyramid steps and the diamond plate)
static void draw_wood_path(QPainter& p, const QPainterPath& path) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 80));
    p.drawPath(path.translated(0, 8));
    const QRectF b = path.boundingRect();
    QLinearGradient g(b.topLeft(), b.bottomLeft());
    g.setColorAt(0, kWoodLight);
    g.setColorAt(1, kWoodMid);
    p.setBrush(g);
    p.setPen(QPen(kInk, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    p.setClipPath(path);
    for (qreal y = b.top() + 40; y < b.bottom(); y += 44) {     // plank seams
        p.fillRect(QRectF(b.left(), y - 1.5, b.width(), 2.5), QColor(95, 50, 18, 150));
        p.fillRect(QRectF(b.left(), y + 1, b.width(), 1.5), QColor(255, 210, 150, 60));
    }
    p.setClipping(false);
    p.restore();
}

void BoardView::draw_frame(QPainter& p) {
    const qreal f = 22;
    if (info_->shape == BoardShape::Diamond) {
        const QPointF c = board_rect_.center();
        const qreal h = board_rect_.width() / 2 + f * 1.3;
        QPainterPath path;
        QPolygonF poly;
        poly << c + QPointF(0, -h) << c + QPointF(h, 0) << c + QPointF(0, h) << c + QPointF(-h, 0);
        path.addPolygon(poly);
        path.closeSubpath();
        draw_wood_path(p, path);
        return;
    }
    if (info_->shape == BoardShape::Pyramid) {
        // union of one rounded rectangle per row -> stepped pyramid
        QPainterPath path;
        const int C = session_->cols();
        for (int r = 0; r < session_->rows(); ++r) {
            int lo = C, hi = -1;
            for (int c = 0; c < C; ++c)
                if (geo_[r * C + c].exists) { lo = qMin(lo, c); hi = qMax(hi, c); }
            if (hi < 0) continue;
            QRectF row(board_rect_.left() + lo * cell_ - f, board_rect_.top() + r * cell_ - f * 0.6,
                       (hi - lo + 1) * cell_ + 2 * f, cell_ + f * 1.2);
            QPainterPath one;
            one.addRoundedRect(row, 16, 16);
            path = path.united(one);
        }
        draw_wood_path(p, path.simplified());
        return;
    }
    draw_wood_panel(p, board_rect_.adjusted(-f, -f, f, f), 24, true);
}

void BoardView::draw_slot(QPainter& p, int idx) {
    const Geo& g = geo_[idx];
    const bool hovered = (idx == hover_cell());
    if (info_->shape == BoardShape::Connect) {         // a hole in the wood
        const QRectF b = g.shape.boundingRect();
        QRadialGradient rg(b.center() + QPointF(0, -b.height() * 0.15), b.width() * 0.6);
        rg.setColorAt(0, QColor(70, 36, 12));
        rg.setColorAt(1, QColor(30, 14, 4));
        p.setPen(QPen(QColor(255, 214, 160, 120), 2));
        p.setBrush(rg);
        p.drawPath(g.shape);
        return;
    }
    const QRectF b = g.shape.boundingRect();
    QLinearGradient lg(b.topLeft(), b.bottomLeft());
    lg.setColorAt(0, hovered ? QColor(255, 248, 222) : kParchDark);
    lg.setColorAt(0.35, hovered ? QColor(255, 246, 214) : kParchLight);
    lg.setColorAt(1, kParchLight);
    p.setPen(QPen(kInk, 3));
    p.setBrush(lg);
    p.drawPath(g.shape);
}

void BoardView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!session_ || !info_) return;
    compute_geometry();

    const qint64 now = clock_.elapsed();
    const qreal pulse = 0.5 + 0.5 * qSin(now / 180.0);

    // shake the whole board after an invalid move
    const qint64 st = now - shake_start_;
    if (st < 450) p.translate(qSin(st / 22.0) * 10.0 * (1.0 - st / 450.0), 0);

    draw_frame(p);
    const int C = session_->cols();
    const int N = int(geo_.size());

    // Connect-4: light up the hovered column
    if (info_->shape == BoardShape::Connect && hover_cell() >= 0) {
        const int c = hover_cell() % C;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 240, 180, 45));
        p.drawRoundedRect(QRectF(board_rect_.left() + c * cell_, board_rect_.top() - 6, cell_, board_rect_.height() + 12), 12, 12);
    }

    for (int i = 0; i < N; ++i)
        if (geo_[i].exists) draw_slot(p, i);

    // glow under the last move
    for (int idx : last_move_) {
        if (idx < 0 || idx >= N) continue;
        const QRectF b = geo_[idx].mark;
        QRadialGradient rg(b.center(), b.width() * 0.6);
        rg.setColorAt(0, QColor(255, 230, 120, 170));
        rg.setColorAt(1, QColor(255, 230, 120, 0));
        p.setPen(Qt::NoPen);
        p.setBrush(rg);
        p.drawEllipse(b.center(), b.width() * 0.6, b.height() * 0.6);
    }

    // valid targets (4x4 after choosing a token)
    for (int idx : targets_) {
        if (idx < 0 || idx >= N) continue;
        p.setPen(QPen(QColor(90, 200, 70, int(140 + 100 * pulse)), 4));
        p.setBrush(QColor(140, 230, 110, int(40 + 50 * pulse)));
        p.drawPath(geo_[idx].shape);
        p.setPen(QPen(kInk, 2));
        p.setBrush(QColor(110, 210, 80));
        p.drawEllipse(geo_[idx].mark.center(), cell_ * 0.08, cell_ * 0.08);
    }

    // the marks themselves
    for (int i = 0; i < N; ++i) {
        if (!geo_[i].exists) continue;
        const CellView& cv = session_->cells()[i];
        if (cv.kind != CellView::Mark && cv.kind != CellView::Hidden) continue;

        p.save();
        QRectF mr = geo_[i].mark;
        auto it = pop_start_.find(i);
        if (it != pop_start_.end()) {
            if (info_->shape == BoardShape::Connect) {             // falling disc
                const qreal t = qBound<qreal>(0, (now - it->second) / 520.0, 1);
                const qreal fall = (mr.top() - board_rect_.top() + cell_) * (1 - ease_out_bounce(t));
                mr.translate(0, -fall);
            } else {                                               // pop in
                const qreal t = qBound<qreal>(0, (now - it->second) / 320.0, 1);
                const qreal sc = qMax<qreal>(0.05, ease_out_back(t));
                p.translate(mr.center());
                p.scale(sc, sc);
                p.translate(-mr.center());
            }
        }
        qreal opacity = 1.0;
        if (i == fading_) opacity = 0.32 + 0.18 * pulse;          // Infinity: about to vanish
        if (cv.kind == CellView::Hidden) draw_card_back(p, mr);
        else draw_mark(p, mr, cv.text, owners_.size() > size_t(i) ? owners_[i] : -1, info_->style, opacity);
        if (i == fading_) {
            p.setPen(QPen(QColor(230, 60, 50, 200), 3, Qt::DashLine));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(mr.center(), mr.width() * 0.44, mr.height() * 0.44);
        }
        p.restore();
    }

    // chosen token (4x4)
    if (selected_ >= 0 && selected_ < N) {
        p.setPen(QPen(QColor(255, 214, 60, int(160 + 90 * pulse)), 6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(geo_[selected_].shape);
    }

    // preview of the move under the mouse
    const int hc = hover_cell();
    if (hc >= 0 && !ghost_text_.isEmpty() && session_->cells()[hc].kind == CellView::Empty)
        draw_mark(p, geo_[hc].mark, ghost_text_, ghost_owner_, info_->style, 0.38);
}

// =====================================================================================
//  PlayerCard
// =====================================================================================
PlayerCard::PlayerCard(int index, QWidget* parent) : QWidget(parent), index_(index) {
    clock_.start();
    ticker_.setInterval(60);
    connect(&ticker_, &QTimer::timeout, this, [this] { if (active_ || thinking_) update(); });
    ticker_.start();
}

void PlayerCard::set_info(const GameInfo* info, const QString& name, bgf::PlayerType type) {
    info_ = info;
    name_ = name;
    type_ = type;
    update();
}

void PlayerCard::set_state(bool active, bool thinking, int wins, std::optional<int> points) {
    active_ = active;
    thinking_ = thinking;
    wins_ = wins;
    points_ = points;
    update();
}

void PlayerCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (!info_) return;
    const qreal pulse = 0.5 + 0.5 * qSin(clock_.elapsed() / 200.0);
    QRectF r = QRectF(rect()).adjusted(10, 10, -10, -10);

    if (active_) {     // glowing border for the player whose turn it is
        p.setPen(Qt::NoPen);
        for (int k = 4; k >= 1; --k) {
            p.setBrush(QColor(255, 214, 70, int((25 + 30 * pulse) / k * 2)));
            p.drawRoundedRect(r.adjusted(-k * 2.5, -k * 2.5, k * 2.5, k * 2.5), 24 + k * 2, 24 + k * 2);
        }
    }
    draw_wood_panel(p, r, 22, false);
    if (active_) {
        p.setPen(QPen(QColor(255, 220, 80, int(170 + 80 * pulse)), 4));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r.adjusted(2, 2, -2, -2), 20, 20);
    }

    const qreal w = r.width();
    // header
    draw_text(p, QRectF(r.left(), r.top() + 10, w, 26), QString("PLAYER %1").arg(index_ + 1),
              ui_font(18), QColor(255, 236, 190), kInk, 2.2);
    // avatar
    const qreal av = qMin(w * 0.58, r.height() * 0.32);
    QRectF avatar(r.center().x() - av / 2, r.top() + 42, av, av);
    QRadialGradient g(avatar.center(), av / 2);
    g.setColorAt(0, QColor(120, 70, 30));
    g.setColorAt(1, QColor(70, 36, 12));
    p.setPen(QPen(kInk, 4));
    p.setBrush(g);
    p.drawEllipse(avatar);
    p.setPen(QPen(player_color(index_), 5));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(avatar.adjusted(5, 5, -5, -5));
    draw_mark(p, avatar.adjusted(av * 0.12, av * 0.12, -av * 0.12, -av * 0.12),
              info_->symbols[index_], index_, info_->style);

    qreal y = avatar.bottom() + 8;
    draw_text(p, QRectF(r.left() + 8, y, w - 16, 34), name_, title_font(24), Qt::white, kInk, 3);
    y += 38;

    // type pill
    QString type_text = "HUMAN";
    QColor type_color = kBlue;
    if (type_ == bgf::PlayerType::RANDOM) { type_text = "RANDOM BOT"; type_color = kPurple; }
    if (type_ == bgf::PlayerType::AI) { type_text = "SMART AI"; type_color = kRed; }
    QRectF pill(r.center().x() - w * 0.36, y, w * 0.72, 30);
    draw_glossy(p, pill, type_color, 14, false, false);
    draw_text(p, pill.adjusted(0, -2, 0, -4), type_text, ui_font(16), Qt::white, kInk, 2);
    y += 42;

    // wins + points
    QRectF stat(r.left() + 16, y, w - 32, 40);
    draw_inset(p, stat, 12);
    draw_star(p, QPointF(stat.left() + 24, stat.center().y()), 13, true);
    draw_text(p, stat.adjusted(44, 0, -8, 0), QString("WINS  %1").arg(wins_), ui_font(19),
              QColor(255, 232, 160), kInk, 2, Qt::AlignLeft);
    y += 48;
    if (points_) {
        QRectF pt(r.left() + 16, y, w - 32, 40);
        draw_inset(p, pt, 12);
        draw_text(p, pt.adjusted(10, 0, -10, 0), QString("POINTS  %1").arg(*points_), ui_font(19),
                  QColor(170, 230, 255), kInk, 2);
        y += 48;
    }

    // turn status at the bottom
    QRectF bottom(r.left() + 8, r.bottom() - 52, w - 16, 40);
    if (thinking_) {
        const int dots = int(clock_.elapsed() / 350) % 4;
        draw_text(p, bottom, "THINKING" + QString(".").repeated(dots), ui_font(21),
                  QColor(255, 220, 90), kInk, 2.5);
    } else if (active_) {
        QFont f = ui_font(22 + 2 * pulse);
        draw_text(p, bottom, "YOUR TURN!", f, kGold, kInk, 2.8);
    }
}

// =====================================================================================
//  Palette (letters / numbers to choose from)
// =====================================================================================
Palette::Palette(QWidget* parent) : QWidget(parent) { setMouseTracking(true); }

void Palette::set_items(const std::vector<Item>& items, MarkStyle style, int owner) {
    items_ = items;
    style_ = style;
    owner_ = owner;
    if (selected_) {     // forget a selection that is no longer allowed
        bool still_ok = false;
        for (const auto& it : items_) if (it.value == *selected_ && it.enabled) still_ok = true;
        if (!still_ok) selected_.reset();
    }
    update();
}

std::vector<QRectF> Palette::layout_rects() const {
    std::vector<QRectF> out;
    const int n = int(items_.size());
    if (n == 0) return out;
    const int per_row = n <= 10 ? n : (n + 1) / 2;
    const int rows = (n + per_row - 1) / per_row;
    const qreal gap = 6;
    const qreal t = qMin<qreal>(style_ == MarkStyle::Number ? 62 : 50, (width() - gap * (per_row + 1)) / per_row);
    for (int i = 0; i < n; ++i) {
        const int row = i / per_row, col = i % per_row;
        const int in_row = qMin(per_row, n - row * per_row);
        const qreal row_w = in_row * t + (in_row - 1) * gap;
        const qreal x0 = (width() - row_w) / 2;
        const qreal y0 = (height() - (rows * t + (rows - 1) * gap)) / 2;
        out.emplace_back(x0 + col * (t + gap), y0 + row * (t + gap), t, t);
    }
    (void)rows;
    return out;
}

int Palette::preferred_height(int w) const {
    const int n = int(items_.size());
    if (n == 0) return 0;
    const int per_row = n <= 10 ? n : (n + 1) / 2;
    const int rows = (n + per_row - 1) / per_row;
    const qreal t = qMin<qreal>(style_ == MarkStyle::Number ? 62 : 50, (w - 6.0 * (per_row + 1)) / per_row);
    return int(rows * (t + 6) + 14);
}

void Palette::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto rects = layout_rects();
    for (int i = 0; i < int(items_.size()); ++i) {
        QRectF r = rects[i];
        const Item& it = items_[i];
        const bool sel = selected_ && *selected_ == it.value;
        if (sel) r.translate(0, -6);
        else if (i == hover_ && it.enabled) r.translate(0, -3);
        if (sel) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 220, 80, 200));
            p.drawEllipse(r.center(), r.width() * 0.56, r.height() * 0.56);
        }
        draw_mark(p, r, it.label, sel ? owner_ : -1, style_, it.enabled ? 1.0 : 0.25);
    }
}

void Palette::mouseMoveEvent(QMouseEvent* e) {
    const auto rects = layout_rects();
    int h = -1;
    for (int i = 0; i < int(rects.size()); ++i)
        if (rects[i].contains(event_pos(e))) h = i;
    if (h != hover_) {
        hover_ = h;
        setCursor(h >= 0 && items_[h].enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void Palette::leaveEvent(QEvent*) {
    hover_ = -1;
    update();
}

void Palette::mousePressEvent(QMouseEvent* e) {
    const auto rects = layout_rects();
    for (int i = 0; i < int(rects.size()); ++i) {
        if (rects[i].contains(event_pos(e)) && items_[i].enabled) {
            selected_ = items_[i].value;
            update();
            if (on_pick) on_pick(items_[i].value);
            return;
        }
    }
}

// =====================================================================================
//  ResultOverlay
// =====================================================================================
ResultOverlay::ResultOverlay(QWidget* parent) : QWidget(parent) {
    replay_ = new GameButton("PLAY AGAIN", GameButton::Green, this);
    menu_ = new GameButton("MENU", GameButton::Orange, this);
    replay_->hide();
    menu_->hide();
    ticker_.setInterval(16);
    connect(&ticker_, &QTimer::timeout, this, [this] {
        update();
        if (clock_.elapsed() > 450 && !replay_->isVisible()) { replay_->show(); menu_->show(); }
        if (clock_.elapsed() > 6000) ticker_.stop();
    });
    hide();
}

QRectF ResultOverlay::panel_rect() const {
    const qreal w = qMin<qreal>(600, width() * 0.8);
    const qreal h = 400;
    return QRectF((width() - w) / 2, (height() - h) / 2 + 20, w, h);
}

void ResultOverlay::resizeEvent(QResizeEvent*) {
    const QRectF pr = panel_rect();
    const qreal bw = (pr.width() - 90) / 2;
    replay_->setGeometry(int(pr.left() + 30), int(pr.bottom() - 92), int(bw), 66);
    menu_->setGeometry(int(pr.right() - 30 - bw), int(pr.bottom() - 92), int(bw), 66);
}

void ResultOverlay::show_result(const QString& banner, const QString& message, int stars, int owner) {
    banner_ = banner;
    message_ = message;
    stars_ = stars;
    owner_ = owner;
    confetti_.clear();
    if (stars >= 3) {         // confetti only for a real win
        auto* rng = QRandomGenerator::global();
        const QColor colors[] = { kGold, kP1, kP2, kGreen, kRed, kPurple };
        for (int i = 0; i < 120; ++i) {
            Particle pt;
            pt.pos = QPointF(width() / 2.0 + rng->bounded(200) - 100, height() * 0.35);
            const qreal a = -M_PI / 2 + (rng->bounded(2000) / 1000.0 - 1.0) * 1.2;
            const qreal sp = 380 + rng->bounded(520);
            pt.vel = QPointF(qCos(a) * sp, qSin(a) * sp);
            pt.color = colors[rng->bounded(6)];
            pt.size = 6 + rng->bounded(8);
            pt.angle = rng->bounded(360);
            pt.spin = rng->bounded(720) - 360;
            confetti_.push_back(pt);
        }
    }
    replay_->hide();
    menu_->hide();
    setGeometry(parentWidget()->rect());
    resizeEvent(nullptr);
    raise();
    show();
    clock_.restart();
    ticker_.start();
}

void ResultOverlay::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal t = clock_.elapsed() / 1000.0;
    p.fillRect(rect(), QColor(10, 14, 40, int(qMin<qreal>(1, t / 0.25) * 160)));

    // panel pops in
    const QRectF pr = panel_rect();
    const qreal sc = qMax<qreal>(0.05, ease_out_back(qMin<qreal>(1, t / 0.38)));
    p.save();
    p.translate(pr.center());
    p.scale(sc, sc);
    p.translate(-pr.center());
    draw_wood_panel(p, pr, 26, true);
    draw_ribbon(p, QRectF(pr.left() + 70, pr.top() - 34, pr.width() - 140, 74), banner_,
                stars_ >= 3 ? kRibbon : QColor(70, 140, 220), 44);
    // stars
    for (int i = 0; i < 3; ++i) {
        const qreal ts = t - 0.35 - i * 0.22;
        if (ts <= 0) continue;
        const qreal s = ease_out_back(qMin<qreal>(1, ts / 0.3));
        const qreal R = (i == 1 ? 46 : 36) * s;
        const QPointF c(pr.center().x() + (i - 1) * 104, pr.top() + 98 - (i == 1 ? 12 : 0));
        draw_star(p, c, R, i < stars_);
    }
    QRectF msg(pr.left() + 36, pr.top() + 150, pr.width() - 72, 132);
    draw_parchment(p, msg, 16);
    draw_text(p, msg.adjusted(14, 8, -14, -52), message_, title_font(34),
              owner_ >= 0 ? player_color(owner_) : QColor(255, 230, 160), kInk, 3.2);
    draw_text(p, msg.adjusted(14, 62, -14, -10),
              stars_ >= 3 ? "GREAT GAME!" : "NOBODY WINS THIS ROUND", ui_font(22),
              QColor(120, 70, 30), QColor(255, 255, 255, 0), 0, Qt::AlignCenter, false);
    p.restore();

    // confetti (simple physics: position = start + v*t + gravity*t^2/2)
    for (const Particle& c : confetti_) {
        const QPointF pos = c.pos + c.vel * t + QPointF(0, 900) * (t * t / 2);
        if (pos.y() > height() + 20) continue;
        p.save();
        p.translate(pos);
        p.rotate(c.angle + c.spin * t);
        p.setPen(Qt::NoPen);
        p.setBrush(c.color);
        p.drawRect(QRectF(-c.size / 2, -c.size / 4, c.size, c.size / 2));
        p.restore();
    }
}

} // namespace gui
