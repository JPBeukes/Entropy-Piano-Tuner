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

#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QIcon>
#include <QObject>
#include <QString>

class QAction;
class QApplication;
class QKeySequence;

///////////////////////////////////////////////////////////////////////////////
/// \brief Single place for the colours, the icons and the look of the
///        application.
///
/// Every widget that paints itself takes its colours from here. There is a
/// light and a dark set of colours. The user chooses one of them or lets the
/// program follow the setting of the system.
///////////////////////////////////////////////////////////////////////////////
namespace Theme {

/// What the user chose
enum Mode {
    MODE_SYSTEM = 0,    ///< Follow the appearance of the system
    MODE_LIGHT,
    MODE_DARK,
};

// surfaces
QColor band();          ///< Menu band of the main window: title bar and tools
QColor page();          ///< The page in front of the band, carries the cards
QColor window();        ///< Background of dialogs (same as the page)
QColor surface();       ///< Cards and graphs
QColor raised();        ///< Buttons and input fields
QColor border();        ///< Hairlines around cards
QColor gridFaint();     ///< Faintest graph grid lines
QColor grid();          ///< Normal graph grid lines
QColor gridStrong();    ///< Emphasised graph lines (e.g. the zero line)

// text
QColor text();          ///< Primary text
QColor textMuted();     ///< Secondary text
QColor textDisabled();  ///< Text of disabled controls
QColor onColor();       ///< Text and symbols on top of accent(), good() and bad()

// meaning
QColor accent();        ///< Brass accent: selection and the current step
QColor good();          ///< Recorded, in tune, done
QColor warn();          ///< Close, needs attention
QColor bad();           ///< Recording, far off, error
QColor info();          ///< Measured data
QColor overpull();      ///< Overpull markers

// piano keys
QColor keyWhite();
QColor keyBlack();

/// A colour made transparent: tint(accent(), 18) is 18 percent accent.
QColor tint(const QColor &color, int percent);

/// Install style, palette and style sheet using the stored choice of the user.
void apply(QApplication &app);

Mode mode();                ///< The choice of the user
void setMode(Mode mode);    ///< Change and store the choice, then restyle everything
void cycleMode();           ///< System, light, dark, system, ...
bool isDark();              ///< Is the dark set of colours in use right now?
QString modeName(Mode mode);///< Translated name of a mode

/// Check whether the system switched between light and dark (if followed).
void followSystem();

/// Counts the changes of the colours, for caches of painted things.
int generation();

/// Symbols drawn in the colours of the theme
enum Icon {
    ICON_OPEN, ICON_SAVE, ICON_PIANO_DATA, ICON_GRAPHS, ICON_OPTIONS, ICON_TUTORIAL,
    ICON_SHORTCUTS, ICON_THEME, ICON_MICROPHONE, ICON_SPEAKER, ICON_RECALIBRATE,
    ICON_PLAY, ICON_STOP, ICON_PAUSE, ICON_THEME_LIGHT, ICON_THEME_DARK,
    ICON_PLAY_LIVE,     ///< play with sound waves, for a play mode that is on
};
QIcon icon(Icon icon);

/// Give an action an icon that follows the theme.
void setIcon(QAction *action, Icon icon);

/// A key cap such as "Tab" or "1" as rich text for use in labels.
QString keyCap(const QString &key);

/// The key caps of a shortcut in the notation of the platform.
QString keyCaps(const QKeySequence &sequence);

///////////////////////////////////////////////////////////////////////////////
/// \brief Tells widgets that the colours changed.
///
/// Widgets that keep colours in scene items or rich text connect to
/// changed() and rebuild these.
///////////////////////////////////////////////////////////////////////////////
class Notifier : public QObject
{
    Q_OBJECT
public:
    static Notifier *instance();
    void notify() {emit changed();}
signals:
    void changed();
};

}  // namespace Theme

#endif // THEME_H
