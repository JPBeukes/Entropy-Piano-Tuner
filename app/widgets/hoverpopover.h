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

#ifndef HOVERPOPOVER_H
#define HOVERPOPOVER_H

#include <QFrame>
#include <QHash>
#include <QPointer>
#include <QTimer>
#include <functional>

class QLabel;

///////////////////////////////////////////////////////////////////////////////
/// \brief A small card with an explanation that appears below a widget while
///        the mouse rests on it.
///
/// The text is asked for at the moment the card appears, so it can describe
/// the state of the program at that time. Rich text is allowed.
///////////////////////////////////////////////////////////////////////////////
class HoverPopover : public QFrame
{
    Q_OBJECT
public:
    using TextProvider = std::function<QString()>;

    /// Show the text of the provider below the target while the mouse is on it.
    static void attach(QWidget *target, const TextProvider &provider, int width = 300, bool alignRight = false);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    HoverPopover();
    static HoverPopover *instance();
    void showFor(QWidget *target);

    struct Entry {TextProvider provider; int width; bool alignRight;};
    QHash<QObject*, Entry> mEntries;
    QLabel *mLabel;
    QTimer mShowTimer;
    QPointer<QWidget> mTarget;
};

#endif // HOVERPOPOVER_H
