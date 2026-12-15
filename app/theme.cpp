/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 *
 * This file is part of Entropy Piano Tuner.
 *
 * Entropy Piano Tuner is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * Entropy Piano Tuner is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Entropy Piano Tuner. If not, see http://www.gnu.org/licenses/.
 *****************************************************************************/

#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QKeySequence>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QList>
#include <QPointer>
#include <QEvent>
#include <QWidget>
#include <QWindow>
#include <QTimer>
#include <cmath>

#ifdef Q_OS_MACOS
#include "platforms/osx/osxnativewrapper.h"
#endif

namespace Theme {

namespace {

struct Colors {
    QColor window, surface, raised, border, gridFaint, grid, gridStrong;
    QColor text, textMuted, textDisabled, onColor;
    QColor accent, good, warn, bad, info, overpull;
    QColor keyWhite, keyBlack, keyCap;
    QColor band;
};

const Colors DARK = {
    QColor(0x1a, 0x1d, 0x23), QColor(0x1f, 0x23, 0x2a), QColor(0x29, 0x2d, 0x37), QColor(0x35, 0x3a, 0x46),
    QColor(0x26, 0x2a, 0x33), QColor(0x31, 0x36, 0x41), QColor(0x6e, 0x76, 0x86),
    QColor(0xec, 0xe8, 0xdf), QColor(0x9a, 0xa1, 0xae), QColor(0x6a, 0x70, 0x7c), QColor(0x15, 0x17, 0x1c),
    QColor(0xe3, 0xb3, 0x5c), QColor(0x4f, 0xc8, 0x8d), QColor(0xf2, 0xa3, 0x3c), QColor(0xf0, 0x62, 0x62),
    QColor(0x62, 0xad, 0xf2), QColor(0xe0, 0x7c, 0xf0),
    QColor(0xf1, 0xed, 0xe4), QColor(0x0e, 0x0f, 0x12), QColor(0x3a, 0x3f, 0x4c),
    QColor(0x15, 0x17, 0x1c),
};

const Colors LIGHT = {
    QColor(0xfa, 0xf9, 0xf6), QColor(0xff, 0xff, 0xff), QColor(0xe9, 0xe6, 0xdf), QColor(0xcf, 0xcb, 0xc1),
    QColor(0xef, 0xed, 0xe8), QColor(0xdd, 0xd9, 0xd0), QColor(0x8b, 0x90, 0x9a),
    QColor(0x1e, 0x20, 0x25), QColor(0x62, 0x68, 0x74), QColor(0xa4, 0xa8, 0xb0), QColor(0xff, 0xff, 0xff),
    QColor(0xa9, 0x74, 0x0e), QColor(0x1b, 0x96, 0x5b), QColor(0xd0, 0x7a, 0x1c), QColor(0xd2, 0x40, 0x40),
    QColor(0x2a, 0x78, 0xcc), QColor(0xb0, 0x3f, 0xc4),
    QColor(0xff, 0xff, 0xff), QColor(0x1a, 0x1b, 0x1f), QColor(0xdd, 0xd9, 0xd0),
    QColor(0xf2, 0xf0, 0xeb),
};

Mode gMode = MODE_SYSTEM;
bool gDark = true;
int gGeneration = 0;
QApplication *gApp = nullptr;
QList<QPointer<QAction> > gIconActions;

const Colors &c() {return gDark ? DARK : LIGHT;}

bool systemIsDark() {
#ifdef Q_OS_MACOS
    return osxSystemIsDark();
#else
    // the palette of the platform, not the one installed by this theme
    static const bool dark = QApplication::style()
            ? QApplication::style()->standardPalette().color(QPalette::Window).lightness() < 128 : false;
    return dark;
#endif
}

bool resolveDark() {
    switch (gMode) {
    case MODE_LIGHT: return false;
    case MODE_DARK:  return true;
    default:         return systemIsDark();
    }
}

/// Give the title bar of a window the colour of the window (macOS only).
/// Returns false if the native window is not there yet.
bool blendTitleBarNow(QWidget *widget) {
#ifdef Q_OS_MACOS
    // only the cocoa platform has native views behind its windows
    if (QGuiApplication::platformName() != "cocoa") {return true;}
    if (!widget || !widget->isWindow() || !widget->windowHandle()) {return true;}
    const Qt::WindowType type = widget->windowType();
    if (type != Qt::Window && type != Qt::Dialog) {return true;}     // not for menus, tool tips and the like
    // the main window carries its title bar and its tools on one band
    const QColor color = widget->property("eptBandTitleBar").toBool() ? band() : window();
    // the title text follows the colours actually in use, also in system mode
    return osxBlendTitleBar(reinterpret_cast<void*>(widget->winId()),
                            color.redF(), color.greenF(), color.blueF(), gDark ? 2 : 1);
#else
    Q_UNUSED(widget);
    return true;
#endif
}

/// Blends the title bar now and once more when the event loop runs again.
/// Qt sends the show event before it puts the view into its native window,
/// so the first call alone can miss the window.
void blendTitleBar(QWidget *widget) {
    blendTitleBarNow(widget);
    QPointer<QWidget> guard(widget);
    QTimer::singleShot(0, gApp, [guard]() {
        if (guard && guard->isVisible()) {blendTitleBarNow(guard);}
    });
}

/// Styles the title bar of every window when it is shown or gets a new native window.
class TitleBarStyler : public QObject
{
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if ((event->type() == QEvent::Show || event->type() == QEvent::WinIdChange)
                && object->isWidgetType() && static_cast<QWidget*>(object)->isWindow()) {
            blendTitleBar(static_cast<QWidget*>(object));
        }
        return false;
    }
};

void install() {
    if (!gApp) {return;}

#ifdef Q_OS_MACOS
    // title bars and native dialogs follow the choice as well
    osxSetAppearance(gMode == MODE_SYSTEM ? 0 : (gDark ? 2 : 1));
#endif

    QPalette p;
    p.setColor(QPalette::Window, window());
    p.setColor(QPalette::WindowText, text());
    p.setColor(QPalette::Base, surface());
    p.setColor(QPalette::AlternateBase, raised());
    p.setColor(QPalette::ToolTipBase, raised());
    p.setColor(QPalette::ToolTipText, text());
    p.setColor(QPalette::Text, text());
    p.setColor(QPalette::PlaceholderText, textMuted());
    p.setColor(QPalette::Button, raised());
    p.setColor(QPalette::ButtonText, text());
    p.setColor(QPalette::BrightText, gDark ? Qt::white : Qt::black);
    p.setColor(QPalette::Link, accent());
    p.setColor(QPalette::LinkVisited, accent().darker(120));
    p.setColor(QPalette::Highlight, accent());
    p.setColor(QPalette::HighlightedText, onColor());
    p.setColor(QPalette::Light, gDark ? border().lighter(130) : QColor(Qt::white));
    p.setColor(QPalette::Midlight, border());
    p.setColor(QPalette::Mid, border());
    p.setColor(QPalette::Dark, gDark ? window().darker(130) : border().darker(125));
    p.setColor(QPalette::Shadow, gDark ? QColor(Qt::black) : QColor(0x70, 0x70, 0x70));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(QPalette::Disabled, role, textDisabled());
    }
    p.setColor(QPalette::Disabled, QPalette::Highlight, border());
    gApp->setPalette(p);

    const QString css = QString(
        "QToolTip { background: %raised; color: %text; border: 1px solid %border; padding: 5px 7px; }"

        // cards of the main window: no title inside, it stands above the card
        "QFrame#card { background: %surface; border: 1px solid %border; border-radius: 8px; }"
        "QLabel#cardTitle { color: %text; font-weight: 700; }"
        "QLabel#smallLabel { color: %muted; }"
        "QFrame#cardDivider { background: %grid; border: none; }"
        "QLabel#linkLabel { color: %muted; }"

        // group boxes of the dialogs
        "QGroupBox { background: %surface; border: 1px solid %border; border-radius: 8px;"
        "            margin-top: 0px; padding: 26px 10px 8px 10px; }"
        "QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left;"
        "                   left: 12px; top: 7px; color: %muted; }"

        "QMenu { background: %surface; border: 1px solid %border; padding: 4px; }"
        "QMenu::item { padding: 5px 22px 5px 22px; border-radius: 4px; }"
        "QMenu::item:selected { background: %raised; }"
        "QMenu::item:disabled { color: %disabled; }"
        "QMenu::separator { height: 1px; background: %border; margin: 4px 8px; }"

        "QStatusBar { background: %window; color: %muted; border-top: 1px solid %grid; }"
        "QStatusBar::item { border: none; }"
        "QStatusBar QLabel { color: %muted; padding: 0px 6px; }"

        "QSplitter::handle { background: transparent; }"
        "QSplitter::handle:vertical { height: 8px; }"

        "QGraphicsView { border: 1px solid %border; border-radius: 6px; background: %surface; }"

        "QTabWidget::pane { border: 1px solid %border; border-radius: 6px; top: -1px; }"
        "QTabBar::tab { background: transparent; color: %muted; padding: 6px 14px;"
        "               border: 1px solid transparent; border-bottom: none;"
        "               border-top-left-radius: 6px; border-top-right-radius: 6px; }"
        "QTabBar::tab:selected { color: %text; background: %surface; border-color: %border; }"
        "QTabBar::tab:hover:!selected { color: %text; }"

        // flat buttons in the head of the main window
        "QToolButton#headerButton { background: transparent; border: 1px solid transparent;"
        "                           border-radius: 6px; padding: 3px 7px; color: %text; }"
        "QToolButton#headerButton:hover { background: %raised; border-color: %border; }"
        "QToolButton#headerButton:pressed { background: %border; }"
        "QToolButton#headerButton:checked { background: %accent; border-color: %accent; color: %oncolor; }"
        "QToolButton#headerButton::menu-indicator { image: none; }"

        // small round buttons inside cards
        "QToolButton#cardButton, QPushButton#cardButton { background: %raised; border: 1px solid %border;"
        "                         border-radius: 6px; padding: 0px 10px; min-height: 30px; color: %text; }"
        "QToolButton#cardButton:hover, QPushButton#cardButton:hover { border-color: %muted; }"
        "QToolButton#cardButton:checked { background: %badtint; border-color: %bad; color: %bad; font-weight: 600; }"
        "QToolButton#cardButton[tone=\"good\"]:checked { background: %goodtint; border-color: %good; color: %good; }"

        // the guide is the top of the page that belongs to the selected tab
        "QFrame#guideBar { background: %surface; border: 1px solid %border; border-top: none;"
        "                  border-bottom-left-radius: 6px; border-bottom-right-radius: 6px; }"
        "QLabel#guideText { color: %text; }"
        "QLabel#captionLabel { color: %muted; }"
        "QLabel#bigValue { color: %text; }"
        )
        .replace("%window", window().name())
        .replace("%surface", surface().name())
        .replace("%raised", raised().name())
        .replace("%border", border().name())
        .replace("%text", text().name())
        .replace("%muted", textMuted().name())
        .replace("%disabled", textDisabled().name())
        .replace("%oncolor", onColor().name())
        .replace("%accent", accent().name())
        .replace("%goodtint", tint(good(), 16).name(QColor::HexArgb))
        .replace("%good", good().name())
        .replace("%badtint", tint(bad(), 16).name(QColor::HexArgb))
        .replace("%bad", bad().name())
        .replace("%grid", grid().name());
    gApp->setStyleSheet(css);

    for (QWidget *widget : QApplication::topLevelWidgets()) {
        blendTitleBar(widget);
    }

    // icons are drawn in the colours of the theme
    for (const QPointer<QAction> &action : gIconActions) {
        if (action) {
            action->setIcon(icon(static_cast<Icon>(action->property("eptIcon").toInt())));
        }
    }
}

void restyle() {
    ++gGeneration;
    install();
    Notifier::instance()->notify();
}

}  // namespace

QColor tint(const QColor &color, int percent) {
    QColor result(color);
    result.setAlphaF(percent / 100.0);
    return result;
}

QColor band()         {return c().band;}
QColor page()         {return c().window;}
QColor window()       {return c().window;}
QColor surface()      {return c().surface;}
QColor raised()       {return c().raised;}
QColor border()       {return c().border;}
QColor gridFaint()    {return c().gridFaint;}
QColor grid()         {return c().grid;}
QColor gridStrong()   {return c().gridStrong;}
QColor text()         {return c().text;}
QColor textMuted()    {return c().textMuted;}
QColor textDisabled() {return c().textDisabled;}
QColor onColor()      {return c().onColor;}
QColor accent()       {return c().accent;}
QColor good()         {return c().good;}
QColor warn()         {return c().warn;}
QColor bad()          {return c().bad;}
QColor info()         {return c().info;}
QColor overpull()     {return c().overpull;}
QColor keyWhite()     {return c().keyWhite;}
QColor keyBlack()     {return c().keyBlack;}

void apply(QApplication &app) {
    gApp = &app;

    // Fusion looks the same on every platform and follows the palette.
    if (QStyle *fusion = QStyleFactory::create("Fusion")) {
        app.setStyle(fusion);
    }

    // dark is the look the program was designed in, so it is the default
    QSettings settings;
    gMode = static_cast<Mode>(qBound(0, settings.value("appearance/theme", MODE_DARK).toInt(), static_cast<int>(MODE_DARK)));
    // developer switch for pictures of the interface: EPT_THEME=light or dark
    const QByteArray forced = qgetenv("EPT_THEME").toLower();
    if (forced == "light") {gMode = MODE_LIGHT;}
    else if (forced == "dark") {gMode = MODE_DARK;}

    gDark = resolveDark();
    app.installEventFilter(new TitleBarStyler(&app));
    install();
}

Mode mode() {return gMode;}

void setMode(Mode mode) {
    gMode = mode;
    QSettings settings;
    settings.setValue("appearance/theme", static_cast<int>(mode));
    gDark = resolveDark();
    restyle();
}

void cycleMode() {
    setMode(static_cast<Mode>((gMode + 1) % 3));
}

bool isDark() {return gDark;}

QString modeName(Mode mode) {
    switch (mode) {
    case MODE_LIGHT: return QCoreApplication::translate("Theme", "Light");
    case MODE_DARK:  return QCoreApplication::translate("Theme", "Dark");
    default:         return QCoreApplication::translate("Theme", "System");
    }
}

void followSystem() {
    if (gMode != MODE_SYSTEM) {return;}
    const bool dark = resolveDark();
    if (dark != gDark) {
        gDark = dark;
        restyle();
    }
}

int generation() {return gGeneration;}

//-----------------------------------------------------------------------------
//                                  Icons
//-----------------------------------------------------------------------------

namespace {

/// Draw one symbol into a box of 20 x 20 units.
void drawIcon(QPainter &p, Icon id, const QColor &color, bool crossedOut) {
    QPen pen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (id) {
    case ICON_OPEN: {           // folder
        QPolygonF folder;
        folder << QPointF(2.5, 5) << QPointF(8, 5) << QPointF(9.8, 7.2) << QPointF(17.5, 7.2)
               << QPointF(17.5, 15.5) << QPointF(2.5, 15.5);
        p.drawPolygon(folder);
        break;
    }
    case ICON_SAVE:             // arrow into a tray
        p.drawLine(QPointF(10, 3), QPointF(10, 12));
        p.drawPolyline(QPolygonF() << QPointF(6.5, 8.5) << QPointF(10, 12) << QPointF(13.5, 8.5));
        p.drawPolyline(QPolygonF() << QPointF(3, 13) << QPointF(3, 16.5) << QPointF(17, 16.5) << QPointF(17, 13));
        break;
    case ICON_PIANO_DATA:       // sheet of paper
        p.drawRoundedRect(QRectF(4.5, 2.5, 11, 15), 1.5, 1.5);
        for (qreal y : {7.0, 10.0, 13.0}) {p.drawLine(QPointF(7.2, y), QPointF(12.8, y));}
        break;
    case ICON_GRAPHS:           // axes with a curve
        p.drawPolyline(QPolygonF() << QPointF(3, 3) << QPointF(3, 17) << QPointF(17, 17));
        p.drawPolyline(QPolygonF() << QPointF(5.8, 13) << QPointF(9, 8.5) << QPointF(12, 11) << QPointF(16.5, 5));
        break;
    case ICON_OPTIONS: {        // three sliders
        const QPointF knobs[3] = {QPointF(7, 5), QPointF(13, 10), QPointF(8, 15)};
        for (const QPointF &knob : knobs) {
            p.drawLine(QPointF(3, knob.y()), QPointF(knob.x() - 2.2, knob.y()));
            p.drawLine(QPointF(knob.x() + 2.2, knob.y()), QPointF(17, knob.y()));
            p.drawEllipse(knob, 2.0, 2.0);
        }
        break;
    }
    case ICON_TUTORIAL: {       // open book
        p.drawLine(QPointF(10, 5.5), QPointF(10, 16.5));
        QPainterPath left;
        left.moveTo(10, 5.5);
        left.cubicTo(8, 3.8, 5, 3.6, 2.5, 4.2);
        left.lineTo(2.5, 15.2);
        left.cubicTo(5, 14.6, 8, 14.8, 10, 16.5);
        p.drawPath(left);
        QPainterPath right;
        right.moveTo(10, 5.5);
        right.cubicTo(12, 3.8, 15, 3.6, 17.5, 4.2);
        right.lineTo(17.5, 15.2);
        right.cubicTo(15, 14.6, 12, 14.8, 10, 16.5);
        p.drawPath(right);
        break;
    }
    case ICON_SHORTCUTS:        // computer keyboard
        p.drawRoundedRect(QRectF(2, 5, 16, 10), 2, 2);
        p.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap));
        for (qreal x : {5.5, 8.5, 11.5, 14.5}) {p.drawPoint(QPointF(x, 8.4));}
        p.drawLine(QPointF(6.5, 11.8), QPointF(13.5, 11.8));
        break;
    case ICON_THEME: {          // circle, half filled
        p.drawEllipse(QPointF(10, 10), 6.8, 6.8);
        QPainterPath half;
        half.moveTo(10, 3.2);
        half.arcTo(QRectF(3.2, 3.2, 13.6, 13.6), 90, -180);
        half.closeSubpath();
        p.fillPath(half, color);
        break;
    }
    case ICON_THEME_LIGHT: {    // sun
        p.drawEllipse(QPointF(10, 10), 3.4, 3.4);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = i * 3.14159265358979 / 4.0;
            const QPointF direction(std::cos(angle), std::sin(angle));
            p.drawLine(QPointF(10, 10) + direction * 6.0, QPointF(10, 10) + direction * 8.0);
        }
        break;
    }
    case ICON_THEME_DARK: {     // moon
        QPainterPath moon;
        moon.moveTo(15.8, 12.2);
        moon.cubicTo(11.2, 13.6, 6.6, 9.6, 8.2, 4.2);
        moon.cubicTo(3.6, 5.6, 2.2, 11.6, 5.8, 14.8);
        moon.cubicTo(9.2, 17.8, 14.4, 16.4, 15.8, 12.2);
        moon.closeSubpath();
        p.drawPath(moon);
        break;
    }
    case ICON_MICROPHONE: {
        p.drawRoundedRect(QRectF(7.5, 2.5, 5, 9), 2.5, 2.5);
        QPainterPath holder;
        holder.arcMoveTo(QRectF(5, 4.5, 10, 10), 180);
        holder.arcTo(QRectF(5, 4.5, 10, 10), 180, 180);
        p.drawPath(holder);
        p.drawLine(QPointF(10, 14.5), QPointF(10, 17.5));
        p.drawLine(QPointF(7, 17.5), QPointF(13, 17.5));
        break;
    }
    case ICON_SPEAKER: {
        QPolygonF body;
        body << QPointF(3, 8) << QPointF(6, 8) << QPointF(10, 4.5) << QPointF(10, 15.5) << QPointF(6, 12) << QPointF(3, 12);
        p.drawPolygon(body);
        if (!crossedOut) {
            QPainterPath wave;
            wave.arcMoveTo(QRectF(8.5, 6, 7, 8), -50);
            wave.arcTo(QRectF(8.5, 6, 7, 8), -50, 100);
            p.drawPath(wave);
        }
        break;
    }
    case ICON_RECALIBRATE: {    // circular arrow
        const QRectF circle(4, 4, 12, 12);
        QPainterPath arc;
        arc.arcMoveTo(circle, 50);
        arc.arcTo(circle, 50, 285);
        p.drawPath(arc);
        p.drawPolyline(QPolygonF() << QPointF(13.6, 1.8) << QPointF(13.9, 5.4) << QPointF(10.4, 5.9));
        break;
    }
    case ICON_PLAY: {
        QPolygonF triangle;
        triangle << QPointF(6, 4) << QPointF(16, 10) << QPointF(6, 16);
        p.setBrush(color);
        p.drawPolygon(triangle);
        break;
    }
    case ICON_PLAY_LIVE: {      // smaller triangle with two sound waves
        QPolygonF triangle;
        triangle << QPointF(3.5, 5) << QPointF(11.5, 10) << QPointF(3.5, 15);
        p.setBrush(color);
        p.drawPolygon(triangle);
        p.setBrush(Qt::NoBrush);
        for (qreal r : {3.4, 6.4}) {
            QPainterPath wave;
            const QRectF box(11 - r, 10 - r, 2 * r, 2 * r);
            wave.arcMoveTo(box, -48);
            wave.arcTo(box, -48, 96);
            p.drawPath(wave);
        }
        break;
    }
    case ICON_STOP:
        p.setBrush(color);
        p.drawRoundedRect(QRectF(5, 5, 10, 10), 1.5, 1.5);
        break;
    case ICON_PAUSE:
        p.setBrush(color);
        p.drawRoundedRect(QRectF(5.5, 4.5, 3, 11), 1, 1);
        p.drawRoundedRect(QRectF(11.5, 4.5, 3, 11), 1, 1);
        break;
    }

    if (crossedOut) {
        p.setPen(pen);
        p.drawLine(QPointF(3.5, 3.5), QPointF(16.5, 16.5));
    }
}

QPixmap iconPixmap(Icon id, const QColor &color, bool crossedOut) {
    const int scale = 3;        // sharp on displays of high density
    QPixmap pixmap(20 * scale, 20 * scale);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(scale, scale);
    drawIcon(p, id, color, crossedOut);
    p.end();
    pixmap.setDevicePixelRatio(scale);
    return pixmap;
}

}  // namespace

QIcon icon(Icon id) {
    QIcon result;
    result.addPixmap(iconPixmap(id, text(), false), QIcon::Normal, QIcon::Off);
    result.addPixmap(iconPixmap(id, textDisabled(), false), QIcon::Disabled, QIcon::Off);
    // checked: used by the mute buttons, which turn red
    // and by the pause button, which takes the accent colour
    const bool mutes = (id == ICON_MICROPHONE || id == ICON_SPEAKER);
    if (id == ICON_PLAY) {
        // play mode on: sound waves, in the colour of the checked button
        result.addPixmap(iconPixmap(ICON_PLAY_LIVE, good(), false), QIcon::Normal, QIcon::On);
    } else {
        result.addPixmap(iconPixmap(id, mutes ? bad() : text(), mutes), QIcon::Normal, QIcon::On);
    }
    return result;
}

void setIcon(QAction *action, Icon id) {
    action->setProperty("eptIcon", static_cast<int>(id));
    action->setIcon(icon(id));
    if (!gIconActions.contains(QPointer<QAction>(action))) {
        gIconActions.append(QPointer<QAction>(action));
    }
}

//-----------------------------------------------------------------------------
//                                Key caps
//-----------------------------------------------------------------------------

QString keyCap(const QString &key) {
    return QString("<span style=\"background-color:%1; color:%2;\">&nbsp;%3&nbsp;</span>")
            .arg(c().keyCap.name(), text().name(), key.toHtmlEscaped());
}

QString keyCaps(const QKeySequence &sequence) {
    if (sequence.isEmpty()) {return QString();}
    return keyCap(sequence.toString(QKeySequence::NativeText));
}

Notifier *Notifier::instance() {
    static Notifier notifier;
    return &notifier;
}

}  // namespace Theme
