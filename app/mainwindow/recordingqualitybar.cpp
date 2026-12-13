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

//=============================================================================
//                         Quality recording bar
//=============================================================================

#include "recordingqualitybar.h"
#include <QPainter>
#include <QPainterPath>
#include <QStylePainter>
#include <QStyleOptionFocusRect>
#include <iostream>
#include <cmath>
#include "../core/messages/messagefinalkey.h"
#include "../core/messages/messagekeyselectionchanged.h"
#include "theme.h"

//-----------------------------------------------------------------------------
//                               Constructor
//-----------------------------------------------------------------------------

RecordingQualityBar::RecordingQualityBar(QWidget *parent) :
    QProgressBar(parent) {

    setFormat(tr("Quality"));
    setWhatsThis(tr("This bar displays the quality of the recording. All of the recorded keys should have an almost equal quality before starting the calculation."));
    setTextVisible(false);

    setRange(0, 10000);

    setToolTip(tr("Quality of the recording of the selected key. Aim for a similar quality on all keys."));

    setOrientation(Qt::Vertical);
    setTextDirection(BottomToTop);

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::MinimumExpanding);
    updateValue(0);
}


//-----------------------------------------------------------------------------
//                   Functions suggesting the minimal sizes
//-----------------------------------------------------------------------------

QSize RecordingQualityBar::minimumSizeHint() const {
    QFontMetrics fm(fontMetrics());
    return QSize(fm.height() + 10, fm.horizontalAdvance(text()) + 12);
}

QSize RecordingQualityBar::sizeHint() const {
    return minimumSizeHint();
}


//-----------------------------------------------------------------------------
//                      Update the quality measure bar
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief RecordingQualityBar::updateValue
///
/// Update the quality measure bar. According to the argument v in the range
/// from 0 to 1 the bar is filled from bottom to top. The color changes
/// continuously with the value from red over orange to green.
///
/// \param v : Quality between 0 and 1
///////////////////////////////////////////////////////////////////////////////

void RecordingQualityBar::updateValue(float v) {
    if (value() == static_cast<int>(v * 10000)) {
        return;
    }
    setValue(v * 10000);
    update();
}


//-----------------------------------------------------------------------------
//                             Message handler
//-----------------------------------------------------------------------------

void RecordingQualityBar::handleMessage(MessagePtr m) {
    switch (m->getType())
    {
    case Message::MSG_FINAL_KEY:
    {
        auto message(std::static_pointer_cast<MessageFinalKey>(m));
        double quality = message->getFinalKey()->getRecognitionQuality();
        updateValue(quality);
        break;
    }
    case Message::MSG_KEY_SELECTION_CHANGED: {
        auto message(std::static_pointer_cast<MessageKeySelectionChanged>(m));
        const Key *key = message->getKey();
        if (!key) {
            updateValue(0);
        } else {
            updateValue(key->getRecognitionQuality());
        }
        break;
    }
    case Message::MSG_RECORDING_STARTED:
        updateValue(0);
        break;
    default:
        break;
    }
}


//-----------------------------------------------------------------------------
//                          Paint the quality bar
//-----------------------------------------------------------------------------

void RecordingQualityBar::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF track(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
    const qreal radius = 5;
    const qreal v = static_cast<qreal>(value()) / maximum();

    QPainterPath trackPath;
    trackPath.addRoundedRect(track, radius, radius);
    painter.fillPath(trackPath, Theme::raised());

    // filling from the bottom, red for poor and green for good recordings
    QColor fill = Theme::bad();
    if (v > 0.66) {fill = Theme::good();}
    else if (v > 0.33) {fill = Theme::warn();}
    painter.save();
    painter.setClipPath(trackPath);
    painter.fillRect(QRectF(track.left(), track.bottom() - track.height() * v, track.width(), track.height() * v), fill);
    painter.restore();
    painter.setPen(QPen(Theme::border(), 1));
    painter.drawPath(trackPath);

    // name of the bar, written upwards
    painter.translate(rect().center());
    painter.rotate(-90);
    const QRect textRect(-height() / 2, -width() / 2, height(), width());
    const int filled = static_cast<int>(height() * v);      // the bar grows along the rotated x axis
    painter.setClipRect(QRect(textRect.left() + filled, textRect.top(), textRect.width() - filled, textRect.height()));
    painter.setPen(Theme::textMuted());
    painter.drawText(textRect, Qt::AlignCenter, text());
    painter.setClipRect(QRect(textRect.left(), textRect.top(), filled, textRect.height()));
    painter.setPen(Theme::window());
    painter.drawText(textRect, Qt::AlignCenter, text());
}
