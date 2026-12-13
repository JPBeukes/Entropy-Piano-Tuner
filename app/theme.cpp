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

#include <QApplication>
#include <QKeySequence>
#include <QPalette>
#include <QStyleFactory>

namespace Theme {

QColor window()     {return QColor(0x15, 0x17, 0x1c);}
QColor surface()    {return QColor(0x1d, 0x20, 0x27);}
QColor raised()     {return QColor(0x29, 0x2d, 0x37);}
QColor border()     {return QColor(0x35, 0x3a, 0x46);}
QColor gridFaint()  {return QColor(0x26, 0x2a, 0x33);}
QColor grid()       {return QColor(0x31, 0x36, 0x41);}
QColor gridStrong() {return QColor(0x6e, 0x76, 0x86);}

QColor text()       {return QColor(0xec, 0xe8, 0xdf);}
QColor textMuted()  {return QColor(0x9a, 0xa1, 0xae);}

QColor accent()     {return QColor(0xe3, 0xb3, 0x5c);}
QColor good()       {return QColor(0x4f, 0xc8, 0x8d);}
QColor warn()       {return QColor(0xf2, 0xa3, 0x3c);}
QColor bad()        {return QColor(0xf0, 0x62, 0x62);}
QColor info()       {return QColor(0x62, 0xad, 0xf2);}

QColor keyWhite()   {return QColor(0xf1, 0xed, 0xe4);}
QColor keyBlack()   {return QColor(0x0e, 0x0f, 0x12);}

void apply(QApplication &app) {
    // Fusion looks the same on every platform and follows the palette.
    if (QStyle *fusion = QStyleFactory::create("Fusion")) {
        app.setStyle(fusion);
    }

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
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Link, accent());
    p.setColor(QPalette::LinkVisited, accent().darker(120));
    p.setColor(QPalette::Highlight, accent());
    p.setColor(QPalette::HighlightedText, window());
    p.setColor(QPalette::Light, border().lighter(130));
    p.setColor(QPalette::Midlight, border());
    p.setColor(QPalette::Mid, border());
    p.setColor(QPalette::Dark, window().darker(130));
    p.setColor(QPalette::Shadow, Qt::black);
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(QPalette::Disabled, role, QColor(0x6a, 0x70, 0x7c));
    }
    p.setColor(QPalette::Disabled, QPalette::Highlight, border());
    app.setPalette(p);

    const QString css = QString(
        "QToolTip { background: %raised; color: %text; border: 1px solid %border; padding: 5px 7px; }"

        // cards of the main window
        "QGroupBox { background: %surface; border: 1px solid %border; border-radius: 8px;"
        "            margin-top: 0px; padding: 26px 10px 8px 10px; }"
        "QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left;"
        "                   left: 12px; top: 7px; color: %muted; }"

        "QMenu { background: %surface; border: 1px solid %border; padding: 4px; }"
        "QMenu::item { padding: 5px 22px 5px 22px; border-radius: 4px; }"
        "QMenu::item:selected { background: %raised; }"
        "QMenu::item:disabled { color: #6a707c; }"
        "QMenu::separator { height: 1px; background: %border; margin: 4px 8px; }"

        "QStatusBar { background: %window; color: %muted; border-top: 1px solid %border; }"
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
        "                           border-radius: 6px; padding: 5px 10px; color: %text; }"
        "QToolButton#headerButton:hover { background: %raised; border-color: %border; }"
        "QToolButton#headerButton:pressed { background: %border; }"
        "QToolButton#headerButton::menu-indicator { image: none; }"

        // small round buttons inside cards
        "QToolButton#cardButton { background: %raised; border: 1px solid %border;"
        "                         border-radius: 6px; padding: 4px 9px; color: %text; }"
        "QToolButton#cardButton:hover { border-color: %muted; }"
        "QToolButton#cardButton:checked { background: %bad; border-color: %bad; color: %window; }"

        "QFrame#guideBar { background: %surface; border: 1px solid %border;"
        "                  border-left: 3px solid %accent; border-radius: 6px; }"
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
        .replace("%accent", accent().name())
        .replace("%bad", bad().name());
    app.setStyleSheet(css);
}

QString keyCap(const QString &key) {
    return QString("<span style=\"background-color:%1; color:%2;\">&nbsp;%3&nbsp;</span>")
            .arg(raised().lighter(130).name(), text().name(), key.toHtmlEscaped());
}

QString keyCaps(const QKeySequence &sequence) {
    if (sequence.isEmpty()) {return QString();}
    return keyCap(sequence.toString(QKeySequence::NativeText));
}

}  // namespace Theme
