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
#include <QString>

class QApplication;
class QKeySequence;

///////////////////////////////////////////////////////////////////////////////
/// \brief Single place for the colours and the look of the application.
///
/// Every widget that paints itself takes its colours from here, so the
/// look can be changed without touching the widgets.
///////////////////////////////////////////////////////////////////////////////
namespace Theme {

// surfaces
QColor window();        ///< Window background
QColor surface();       ///< Cards and graphs
QColor raised();        ///< Buttons and input fields
QColor border();        ///< Hairlines around cards
QColor gridFaint();     ///< Faintest graph grid lines
QColor grid();          ///< Normal graph grid lines
QColor gridStrong();    ///< Emphasised graph lines (e.g. the zero line)

// text
QColor text();          ///< Primary text
QColor textMuted();     ///< Secondary text

// meaning
QColor accent();        ///< Brass accent: selection and the current step
QColor good();          ///< Recorded, in tune, done
QColor warn();          ///< Close, needs attention
QColor bad();           ///< Recording, far off, error
QColor info();          ///< Measured data

// piano keys
QColor keyWhite();
QColor keyBlack();

/// Install style, palette and style sheet on the application.
void apply(QApplication &app);

/// A key cap such as "Tab" or "1" as rich text for use in labels.
QString keyCap(const QString &key);

/// The key caps of a shortcut in the notation of the platform.
QString keyCaps(const QKeySequence &sequence);

}  // namespace Theme

#endif // THEME_H
