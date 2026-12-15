/* Native right-click menu for Clockwise.
 * A tiny Qt helper (built for Qt6 and Qt5) so the pet's context menu is drawn by the user's own
 * desktop theme (KDE Plasma: Breeze, fonts, animations, scaling ...), exactly like any other KDE
 * right-click menu. Clockwise starts it, writes the items on stdin and reads the chosen id on stdout.
 *
 *   usage:  clockwise-menu X Y            (X,Y = screen position of the click)
 *   stdin:  one item per line, tab separated:
 *             T <tab> title                    heading (disabled, bold)
 *             S                                separator
 *             M <tab> title                    start a submenu (items until the matching E go inside it)
 *             E                                end the submenu
 *             I <tab> id <tab> flags <tab> text   flags: c = checked, d = disabled
 *   stdout: "R" once the menu is showing, then the chosen id (nothing if dismissed)
 */
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QFont>
#include <QPoint>
#include <QString>
#include <QTextStream>
#include <QTimer>
#include <QList>
#include <QScreen>
#include <QGuiApplication>
#include <QWindow>
#include <QRect>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv)
{
    if (argc < 3) return 2;
    /* the pet's window lives on X11 (XWayland on Wayland), and a popup can only be placed at global
       coordinates there, so use the xcb platform when X is reachable */
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM") && qEnvironmentVariableIsSet("DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "xcb");
    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setApplicationName("Clockwise");

    QMenu menu;
    QList<QMenu *> stack; stack << &menu;
    QTextStream in(stdin);
    int n = 0;
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.isEmpty()) continue;
        QStringList f = line.split('\t');
        QMenu *cur = stack.last();
        if (f[0] == "M" && f.size() >= 2) { QMenu *sm = cur->addMenu(f[1]); stack << sm; continue; }
        if (f[0] == "E") { if (stack.size() > 1) stack.removeLast(); continue; }
        if (f[0] == "S") { cur->addSeparator(); continue; }
        if (f[0] == "T" && f.size() >= 2) {
            QAction *a = cur->addAction(f[1]);
            QFont bf = a->font(); bf.setBold(true); a->setFont(bf);
            a->setEnabled(false); n++; continue;
        }
        if (f[0] == "I" && f.size() >= 4) {
            QAction *a = cur->addAction(f.mid(3).join('\t'));
            a->setData(f[1].toInt());
            if (f[2].contains('c')) { a->setCheckable(true); a->setChecked(true); }
            if (f[2].contains('d')) a->setEnabled(false);
            n++;
        }
    }
    if (!n) return 0;
    /* argv holds X (physical) pixels. Qt positions popups in logical coordinates, i.e. native / devicePixelRatio:
       on a scaled display (KDE 125%..200%) passing physical pixels throws the menu far down-right. */
    double dpr = 1.0;
    if (QScreen *sc = QGuiApplication::primaryScreen()) dpr = sc->devicePixelRatio();
    if (dpr < 1.0) dpr = 1.0;
    QPoint p((int)(atoi(argv[1]) / dpr), (int)(atoi(argv[2]) / dpr));
    {   /* keep it fully on the screen it opens on */
        QScreen *sc = QGuiApplication::screenAt(p);
        if (!sc) sc = QGuiApplication::primaryScreen();
        if (sc) {
            QRect g = sc->geometry(); QSize sz = menu.sizeHint();
            if (p.x() + sz.width() > g.right()) p.setX(qMax(g.left(), g.right() - sz.width()));
            if (p.y() + sz.height() > g.bottom()) p.setY(qMax(g.top(), g.bottom() - sz.height()));
        }
    }
    QTimer::singleShot(0, [] { printf("R\n"); fflush(stdout); });      /* ready: the menu is up */
    /* dismiss when the menu stops being the focused window (clicking another app / the desktop) */
    QObject::connect(&app, &QGuiApplication::focusWindowChanged, [&menu](QWindow *w) {
        if (!w) QTimer::singleShot(120, &menu, [&menu] { if (!QGuiApplication::focusWindow()) menu.close(); });
    });
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, [&menu](Qt::ApplicationState st) {
        if (st == Qt::ApplicationInactive) menu.close();
    });
    QAction *chosen = menu.exec(p);
    if (chosen && chosen->data().isValid()) { printf("%d\n", chosen->data().toInt()); fflush(stdout); }
    return 0;
}
