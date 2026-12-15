// =====================================================================================
//  GuiTheme.cpp  -  implementation of all the painting helpers (see GuiTheme.h)
// =====================================================================================
#include "GuiTheme.h"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPixmap>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QtMath>

namespace gui {
namespace theme {

// ------------------------------------------------------------------ fonts
static QString g_title_family = "Arial Black";   // used if the .ttf could not be loaded
static QString g_ui_family = "Arial Black";

void load_fonts() {
    int id = QFontDatabase::addApplicationFont(":/fonts/LuckiestGuy-Regular.ttf");
    if (id >= 0 && !QFontDatabase::applicationFontFamilies(id).isEmpty())
        g_title_family = QFontDatabase::applicationFontFamilies(id).first();

    id = QFontDatabase::addApplicationFont(":/fonts/LilitaOne-Regular.ttf");
    if (id >= 0 && !QFontDatabase::applicationFontFamilies(id).isEmpty())
        g_ui_family = QFontDatabase::applicationFontFamilies(id).first();
}

QFont title_font(qreal px) {
    QFont f(g_title_family);
    f.setPixelSize(qMax(6, qRound(px)));
    return f;
}

QFont ui_font(qreal px) {
    QFont f(g_ui_family);
    f.setPixelSize(qMax(6, qRound(px)));
    return f;
}

QColor player_color(int owner) {
    if (owner == 0) return kP1;
    if (owner == 1) return kP2;
    return QColor(150, 92, 44);
}

// ------------------------------------------------------------------ text
// Shrinks the font until the text fits the given width.
static QFont fit_font(QFont f, const QString& text, qreal max_w) {
    while (f.pixelSize() > 8 && QFontMetricsF(f).horizontalAdvance(text) > max_w)
        f.setPixelSize(f.pixelSize() - 1);
    return f;
}

void draw_text(QPainter& p, const QRectF& r, const QString& text, QFont font,
               const QColor& fill, const QColor& outline, qreal ow,
               Qt::Alignment align, bool shadow) {
    if (text.isEmpty()) return;
    font = fit_font(font, text, r.width() - 2 * ow);

    // Turn the text into a vector path so we can draw a thick outline around it
    QPainterPath path;
    path.addText(0, 0, font, text);
    QRectF br = path.boundingRect();

    QFontMetricsF fm(font);
    qreal x;
    if (align & Qt::AlignLeft)       x = r.left() + ow - br.left();
    else if (align & Qt::AlignRight) x = r.right() - ow - br.right();
    else                             x = r.center().x() - br.center().x();
    qreal y = r.center().y() + (fm.ascent() - fm.descent()) / 2.0;   // baseline, vertically centred
    path.translate(x, y);

    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(outline, ow * 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    if (shadow) {
        QPainterPath sh = path.translated(0, ow * 0.9 + 1);
        p.strokePath(sh, QPen(QColor(0, 0, 0, 90), ow * 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    if (ow > 0) p.strokePath(path, pen);
    p.fillPath(path, fill);
    p.restore();
}

// ------------------------------------------------------------------ background
static QPixmap make_pattern_tile() {
    const int S = 240;
    QPixmap tile(S, S);
    tile.fill(Qt::transparent);
    QPainter p(&tile);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(QColor(255, 255, 255, 20), 7, Qt::SolidLine, Qt::RoundCap);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    // a few faint game icons: X, O, star, small grid
    p.drawLine(QPointF(30, 30), QPointF(70, 70));
    p.drawLine(QPointF(70, 30), QPointF(30, 70));
    p.drawEllipse(QPointF(170, 60), 22, 22);
    p.drawEllipse(QPointF(60, 175), 18, 18);
    p.drawLine(QPointF(150, 150), QPointF(190, 190));
    p.drawLine(QPointF(190, 150), QPointF(150, 190));
    pen.setWidth(4);
    p.setPen(pen);
    for (int i = 1; i < 3; ++i) {     // tiny # grid
        p.drawLine(QPointF(110 + i * 12, 105), QPointF(110 + i * 12, 141));
        p.drawLine(QPointF(110, 105 + i * 12), QPointF(146, 105 + i * 12));
    }
    QPainterPath star;
    for (int i = 0; i < 10; ++i) {
        qreal a = -M_PI / 2 + i * M_PI / 5;
        qreal rr = (i % 2 == 0) ? 14 : 6;
        QPointF pt(215 + rr * qCos(a), 222 + rr * qSin(a));
        if (i == 0) star.moveTo(pt); else star.lineTo(pt);
    }
    star.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 22));
    p.drawPath(star);
    return tile;
}

void draw_background(QPainter& p, const QRectF& r) {
    static const QPixmap tile = make_pattern_tile();
    p.save();
    QRadialGradient g(r.center(), qMax(r.width(), r.height()) * 0.75);
    g.setColorAt(0.0, QColor(58, 96, 196));
    g.setColorAt(0.6, QColor(38, 66, 150));
    g.setColorAt(1.0, QColor(20, 34, 88));
    p.fillRect(r, g);
    p.setOpacity(1.0);
    p.drawTiledPixmap(r, tile);
    p.restore();
}

// ------------------------------------------------------------------ wood
static void draw_nail(QPainter& p, const QPointF& c, qreal rad) {
    QRadialGradient g(c - QPointF(rad * 0.3, rad * 0.3), rad);
    g.setColorAt(0, QColor(255, 236, 190));
    g.setColorAt(0.5, QColor(196, 150, 90));
    g.setColorAt(1, QColor(110, 66, 28));
    p.setPen(QPen(kInk, 1.2));
    p.setBrush(g);
    p.drawEllipse(c, rad, rad);
}

void draw_wood_panel(QPainter& p, const QRectF& r, qreal radius, bool nails, bool shadow) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    if (shadow) {
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawRoundedRect(r.translated(0, 7), radius, radius);
    }
    // dark rim
    p.setBrush(kInk);
    p.drawRoundedRect(r, radius, radius);

    // planks
    QRectF in = r.adjusted(5, 5, -5, -5);
    QPainterPath clip;
    clip.addRoundedRect(in, radius - 4, radius - 4);
    p.setClipPath(clip);
    QLinearGradient g(in.topLeft(), in.bottomLeft());
    g.setColorAt(0, kWoodLight);
    g.setColorAt(1, kWoodMid);
    p.fillRect(in, g);

    // the same panel always gets the same grain (seed from its size)
    QRandomGenerator rng(quint32(in.width() * 7 + in.height() * 13));
    const qreal plank = 44;
    for (qreal y = in.top(); y < in.bottom(); y += plank) {
        // grain lines
        for (int k = 0; k < 4; ++k) {
            QPainterPath grain;
            qreal gy = y + 6 + rng.bounded(int(plank - 12));
            grain.moveTo(in.left(), gy);
            qreal step = 60 + rng.bounded(60);
            for (qreal x = in.left(); x < in.right(); x += step) {
                qreal dy = (rng.bounded(9) - 4.0);
                grain.quadTo(x + step / 2, gy + dy, x + step, gy);
            }
            p.strokePath(grain, QPen(QColor(120, 64, 24, 45 + rng.bounded(30)), 1.4));
        }
        // a knot sometimes
        if (rng.bounded(3) == 0) {
            QPointF kc(in.left() + rng.bounded(int(qMax<qreal>(10, in.width() - 20))) + 10, y + plank / 2);
            p.setPen(QPen(QColor(110, 58, 20, 90), 1.5));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(kc, 7, 3.5);
            p.drawEllipse(kc, 3, 1.5);
            p.setPen(Qt::NoPen);
        }
        // seam between planks
        if (y > in.top()) {
            p.fillRect(QRectF(in.left(), y - 1.5, in.width(), 2.5), QColor(95, 50, 18, 170));
            p.fillRect(QRectF(in.left(), y + 1, in.width(), 1.5), QColor(255, 210, 150, 70));
        }
    }
    p.setClipping(false);

    // bevel highlight + inner dark line
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 222, 170, 150), 2));
    p.drawRoundedRect(in.adjusted(1.5, 1.5, -1.5, -1.5), radius - 5, radius - 5);

    if (nails && r.width() > 80 && r.height() > 80) {
        qreal o = 16;
        draw_nail(p, in.topLeft() + QPointF(o, o), 5);
        draw_nail(p, in.topRight() + QPointF(-o, o), 5);
        draw_nail(p, in.bottomLeft() + QPointF(o, -o), 5);
        draw_nail(p, in.bottomRight() + QPointF(-o, -o), 5);
    }
    p.restore();
}

void draw_inset(QPainter& p, const QRectF& r, qreal radius) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, QColor(96, 52, 20));
    g.setColorAt(1, QColor(140, 82, 38));
    p.setPen(QPen(QColor(255, 214, 160, 110), 2));
    p.setBrush(g);
    p.drawRoundedRect(r, radius, radius);
    p.setPen(QPen(QColor(50, 22, 6, 160), 3));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(2, 2, -2, -2), radius - 2, radius - 2);
    p.restore();
}

void draw_parchment(QPainter& p, const QRectF& r, qreal radius) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, kParchLight);
    g.setColorAt(1, kParchDark);
    p.setPen(QPen(kInk, 3));
    p.setBrush(g);
    p.drawRoundedRect(r, radius, radius);
    p.setPen(QPen(QColor(190, 140, 70, 160), 1.5, Qt::DashLine));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(6, 6, -6, -6), radius - 4, radius - 4);
    p.restore();
}

// ------------------------------------------------------------------ ribbon
void draw_ribbon(QPainter& p, const QRectF& r, const QString& text, const QColor& base, qreal font_px) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const qreal h = r.height();
    const qreal tail = h * 0.75;     // how far the tails stick out
    const qreal drop = h * 0.28;     // how much lower the tails are
    const QColor dark = base.darker(150);
    const QPen outline(kInk, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    // tails (behind the band)
    auto tail_poly = [&](bool left) {
        qreal x0 = left ? r.left() + h * 0.35 : r.right() - h * 0.35;
        qreal x1 = left ? r.left() - tail : r.right() + tail;
        qreal notch = left ? x1 + h * 0.3 : x1 - h * 0.3;
        QPolygonF poly;
        poly << QPointF(x0, r.top() + drop) << QPointF(x1, r.top() + drop)
             << QPointF(notch, r.top() + drop + h / 2) << QPointF(x1, r.bottom() + drop)
             << QPointF(x0, r.bottom() + drop);
        return poly;
    };
    p.setPen(outline);
    p.setBrush(dark);
    p.drawPolygon(tail_poly(true));
    p.drawPolygon(tail_poly(false));

    // little dark folds that connect band and tails
    p.setBrush(base.darker(230));
    QPolygonF fl, fr;
    fl << QPointF(r.left(), r.bottom()) << QPointF(r.left() + h * 0.35, r.bottom() + drop)
       << QPointF(r.left() + h * 0.35, r.bottom());
    fr << QPointF(r.right(), r.bottom()) << QPointF(r.right() - h * 0.35, r.bottom() + drop)
       << QPointF(r.right() - h * 0.35, r.bottom());
    p.drawPolygon(fl);
    p.drawPolygon(fr);

    // main band
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, base.lighter(130));
    g.setColorAt(0.5, base);
    g.setColorAt(1, base.darker(120));
    p.setBrush(g);
    p.drawRoundedRect(r, 6, 6);
    // stitching
    p.setPen(QPen(QColor(255, 255, 255, 110), 1.5, Qt::DashLine));
    p.drawLine(QPointF(r.left() + 8, r.top() + 6), QPointF(r.right() - 8, r.top() + 6));
    p.drawLine(QPointF(r.left() + 8, r.bottom() - 6), QPointF(r.right() - 8, r.bottom() - 6));
    p.restore();

    draw_text(p, r.adjusted(10, 2, -10, 0), text, title_font(font_px > 0 ? font_px : h * 0.55),
              Qt::white, kInk, 3.0);
}

// ------------------------------------------------------------------ glossy button
void draw_glossy(QPainter& p, const QRectF& r, QColor base, qreal radius, bool hover, bool pressed) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    if (hover) base = base.lighter(112);
    const qreal lip = qMax<qreal>(4, r.height() * 0.11);
    QRectF body = r.adjusted(0, 0, 0, -lip);
    if (pressed) body.translate(0, lip * 0.8);

    p.setPen(QPen(kInk, 3));
    p.setBrush(base.darker(190));                 // the "3D" lip under the button
    p.drawRoundedRect(r.adjusted(0, lip * 0.5, 0, 0), radius, radius);

    QLinearGradient g(body.topLeft(), body.bottomLeft());
    g.setColorAt(0, base.lighter(135));
    g.setColorAt(0.55, base);
    g.setColorAt(1, base.darker(118));
    p.setBrush(g);
    p.drawRoundedRect(body, radius, radius);

    // gloss on top half
    QRectF gloss = body.adjusted(6, 4, -6, -body.height() * 0.52);
    QLinearGradient gg(gloss.topLeft(), gloss.bottomLeft());
    gg.setColorAt(0, QColor(255, 255, 255, 150));
    gg.setColorAt(1, QColor(255, 255, 255, 25));
    p.setPen(Qt::NoPen);
    p.setBrush(gg);
    p.drawRoundedRect(gloss, radius * 0.6, radius * 0.6);
    p.restore();
}

// ------------------------------------------------------------------ star
void draw_star(QPainter& p, const QPointF& c, qreal R, bool gold) {
    QPainterPath star;
    for (int i = 0; i < 10; ++i) {
        qreal a = -M_PI / 2 + i * M_PI / 5;
        qreal rr = (i % 2 == 0) ? R : R * 0.48;
        QPointF pt(c.x() + rr * qCos(a), c.y() + rr * qSin(a));
        if (i == 0) star.moveTo(pt); else star.lineTo(pt);
    }
    star.closeSubpath();
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QRadialGradient g(c - QPointF(0, R * 0.4), R * 1.3);
    if (gold) {
        g.setColorAt(0, QColor(255, 248, 190));
        g.setColorAt(0.5, kGold);
        g.setColorAt(1, QColor(232, 140, 20));
    } else {
        g.setColorAt(0, QColor(170, 140, 110));
        g.setColorAt(1, QColor(110, 80, 55));
    }
    p.setPen(QPen(kInk, qMax<qreal>(2, R * 0.09), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(g);
    p.drawPath(star);
    p.restore();
}

// ------------------------------------------------------------------ marks
static void stroke3(QPainter& p, const QPainterPath& path, const QColor& c, qreal w) {
    // 3 passes: dark outline, colour, small highlight  -> cartoon look
    const qreal outline = qMin<qreal>(7.0, w * 0.8);     // thinner outline for tiny marks
    p.strokePath(path, QPen(theme::kInk, w + outline, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.strokePath(path, QPen(c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.strokePath(path.translated(-w * 0.12, -w * 0.18),
                 QPen(QColor(255, 255, 255, 110), w * 0.28, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
}

void draw_mark(QPainter& p, const QRectF& rect, const QString& text, int owner,
               MarkStyle style, qreal opacity) {
    if (text.isEmpty()) return;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setOpacity(p.opacity() * opacity);
    const qreal s = qMin(rect.width(), rect.height());
    const QRectF r(rect.center().x() - s / 2, rect.center().y() - s / 2, s, s);
    const QColor col = player_color(owner);

    switch (style) {
    case MarkStyle::XO: {
        const qreal w = s * 0.16;
        QRectF in = r.adjusted(s * 0.22, s * 0.22, -s * 0.22, -s * 0.22);
        QPainterPath path;
        if (text == "X") {
            path.moveTo(in.topLeft());
            path.lineTo(in.bottomRight());
            path.moveTo(in.topRight());
            path.lineTo(in.bottomLeft());
            stroke3(p, path, owner < 0 ? kP1 : col, w);
        } else if (text == "O") {
            path.addEllipse(in);
            stroke3(p, path, owner < 0 ? kP2 : col, w);
        } else {
            draw_text(p, r, text, title_font(s * 0.6), col, kInk, 3);
        }
        break;
    }
    case MarkStyle::Disc: {
        QRectF d = r.adjusted(s * 0.08, s * 0.08, -s * 0.08, -s * 0.08);
        QColor c = owner < 0 ? (text == "X" ? kP1 : kP2) : col;
        QRadialGradient g(d.center() - QPointF(s * 0.12, s * 0.16), s * 0.55);
        g.setColorAt(0, c.lighter(150));
        g.setColorAt(0.6, c);
        g.setColorAt(1, c.darker(150));
        p.setPen(QPen(kInk, 3));
        p.setBrush(g);
        p.drawEllipse(d);
        p.setPen(QPen(c.darker(140), 2.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(d.adjusted(s * 0.13, s * 0.13, -s * 0.13, -s * 0.13));
        draw_text(p, d, text, title_font(s * 0.36), Qt::white, c.darker(220), 2, Qt::AlignCenter, false);
        break;
    }
    case MarkStyle::Letter:
        draw_text(p, r.adjusted(0, s * 0.04, 0, 0), text, title_font(s * 0.66), col, kInk, 3.5);
        break;
    case MarkStyle::Tile: {
        QRectF t = r.adjusted(s * 0.12, s * 0.12, -s * 0.12, -s * 0.12);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 70));
        p.drawRoundedRect(t.translated(0, s * 0.05), s * 0.1, s * 0.1);
        QLinearGradient g(t.topLeft(), t.bottomLeft());
        g.setColorAt(0, QColor(255, 244, 214));
        g.setColorAt(1, QColor(236, 206, 150));
        p.setPen(QPen(owner < 0 ? kInk : col.darker(130), 3.5));
        p.setBrush(g);
        p.drawRoundedRect(t, s * 0.1, s * 0.1);
        draw_text(p, t, text, title_font(s * 0.46), kInk, QColor(255, 255, 255, 0), 0, Qt::AlignCenter, false);
        break;
    }
    case MarkStyle::Number: {
        QRectF d = r.adjusted(s * 0.12, s * 0.12, -s * 0.12, -s * 0.12);
        QRadialGradient g(d.center() - QPointF(s * 0.1, s * 0.14), s * 0.5);
        g.setColorAt(0, QColor(255, 246, 190));
        g.setColorAt(0.55, kGold);
        g.setColorAt(1, QColor(214, 128, 18));
        p.setPen(QPen(kInk, 3));
        p.setBrush(g);
        p.drawEllipse(d);
        p.setPen(QPen(owner < 0 ? QColor(190, 120, 20) : col, s * 0.05));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(d.adjusted(s * 0.07, s * 0.07, -s * 0.07, -s * 0.07));
        QFont f = title_font(text.size() > 2 ? s * 0.2 : s * 0.4);
        draw_text(p, d, text, f, Qt::white, owner < 0 ? kInk : col.darker(170), 2.5);
        break;
    }
    }
    p.restore();
}

void draw_card_back(QPainter& p, const QRectF& rect) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const qreal s = qMin(rect.width(), rect.height());
    QRectF r(rect.center().x() - s / 2, rect.center().y() - s / 2, s, s);
    r.adjust(s * 0.1, s * 0.1, -s * 0.1, -s * 0.1);
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, QColor(150, 98, 216));
    g.setColorAt(1, QColor(88, 50, 150));
    p.setPen(QPen(kInk, 3));
    p.setBrush(g);
    p.drawRoundedRect(r, s * 0.1, s * 0.1);
    // diagonal pattern
    QPainterPath clip;
    clip.addRoundedRect(r.adjusted(5, 5, -5, -5), s * 0.07, s * 0.07);
    p.setClipPath(clip);
    p.setPen(QPen(QColor(255, 255, 255, 35), 3));
    for (qreal x = r.left() - r.height(); x < r.right(); x += s * 0.14)
        p.drawLine(QPointF(x, r.bottom()), QPointF(x + r.height(), r.top()));
    p.setClipping(false);
    p.setPen(QPen(QColor(255, 255, 255, 120), 2));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(5, 5, -5, -5), s * 0.07, s * 0.07);
    draw_text(p, r, "?", title_font(s * 0.5), kGold, kInk, 3);
    p.restore();
}

} // namespace theme
} // namespace gui
