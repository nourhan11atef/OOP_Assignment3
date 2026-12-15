#pragma once
// =====================================================================================
//  GuiTheme.h  -  "Wooden cartoon" look of the whole GUI.
//  Every picture in the app (wood panels, ribbons, glossy buttons, X / O marks, stars...)
//  is DRAWN with QPainter here, so the project needs no image files at all.
//  Nothing in this file knows about game rules - it only paints.
// =====================================================================================

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>
#include <QString>

namespace gui {

// How a symbol of a game is drawn on the board.
enum class MarkStyle {
    XO,      // blue X / orange O
    Disc,    // Four-in-a-row coloured discs
    Letter,  // big coloured letters (SUS)
    Tile,    // wooden letter tiles, scrabble style (Word Tic-Tac-Toe)
    Number   // gold coins with a number (Numerical Tic-Tac-Toe)
};

namespace theme {

// ---------------- colour palette ----------------
inline const QColor kInk{ 70, 34, 10 };           // dark brown outline used everywhere
inline const QColor kWoodLight{ 222, 152, 84 };
inline const QColor kWoodMid{ 186, 115, 56 };
inline const QColor kWoodDark{ 128, 72, 32 };
inline const QColor kParchLight{ 250, 236, 196 };
inline const QColor kParchDark{ 233, 204, 145 };
inline const QColor kRibbon{ 226, 64, 52 };
inline const QColor kGreen{ 118, 192, 60 };
inline const QColor kRed{ 228, 72, 56 };
inline const QColor kOrange{ 245, 170, 45 };
inline const QColor kBlue{ 60, 164, 226 };
inline const QColor kPurple{ 150, 96, 210 };
inline const QColor kGold{ 255, 210, 63 };
inline const QColor kP1{ 46, 160, 255 };          // player 1 (X)
inline const QColor kP2{ 255, 128, 38 };          // player 2 (O)

// ---------------- fonts ----------------
void load_fonts();                 // registers the .ttf files from resources.qrc
QFont title_font(qreal pixel_size); // big cartoon titles  (Luckiest Guy)
QFont ui_font(qreal pixel_size);    // buttons / labels     (Lilita One)

QColor player_color(int owner);     // 0 -> blue, 1 -> orange, anything else -> brown

// ---------------- painting helpers ----------------
void draw_background(QPainter& p, const QRectF& r);                       // blue patterned screen background
void draw_wood_panel(QPainter& p, const QRectF& r, qreal radius = 22,
                     bool nails = true, bool shadow = true);              // wooden board with planks
void draw_inset(QPainter& p, const QRectF& r, qreal radius = 14);         // dark carved area inside wood
void draw_parchment(QPainter& p, const QRectF& r, qreal radius = 14);     // light paper area
void draw_ribbon(QPainter& p, const QRectF& r, const QString& text,
                 const QColor& base = kRibbon, qreal font_px = 0);        // red title banner
void draw_text(QPainter& p, const QRectF& r, const QString& text, QFont font,
               const QColor& fill = Qt::white, const QColor& outline = kInk,
               qreal outline_w = 3.0, Qt::Alignment align = Qt::AlignCenter,
               bool shadow = true);                                       // outlined cartoon text
void draw_glossy(QPainter& p, const QRectF& r, QColor base, qreal radius,
                 bool hover, bool pressed);                               // 3D candy button body
void draw_star(QPainter& p, const QPointF& c, qreal radius, bool gold);   // result stars
void draw_mark(QPainter& p, const QRectF& r, const QString& text, int owner,
               MarkStyle style, qreal opacity = 1.0);                     // X, O, letters, numbers...
void draw_card_back(QPainter& p, const QRectF& r);                        // hidden cell (Memory game)

} // namespace theme
} // namespace gui
