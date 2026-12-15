// =====================================================================================
//  main_gui.cpp  -  entry point of the Qt GUI version (Task 6 bonus).
//  The console version still uses main.cpp; this file replaces it for the GUI target.
// =====================================================================================
#include "GuiScreens.h"
#include "GuiTheme.h"

#include <QApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>

// Draws a small X/O picture to use as the window icon (no image files needed).
static QIcon make_icon() {
    QPixmap pm(128, 128);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    gui::theme::draw_glossy(p, QRectF(4, 4, 120, 120), gui::theme::kWoodMid, 28, false, false);
    gui::theme::draw_mark(p, QRectF(10, 6, 66, 66), "X", 0, gui::MarkStyle::XO);
    gui::theme::draw_mark(p, QRectF(52, 48, 66, 66), "O", 1, gui::MarkStyle::XO);
    return QIcon(pm);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    gui::theme::load_fonts();
    app.setWindowIcon(make_icon());

    gui::MainWindow window;
    window.show();
    return app.exec();
}
