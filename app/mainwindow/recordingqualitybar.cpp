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

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    updateValue(0);
}


//-----------------------------------------------------------------------------
//                   Functions suggesting the minimal sizes
//-----------------------------------------------------------------------------

QSize RecordingQualityBar::minimumSizeHint() const {
    QFont big(font());
    big.setPointSizeF(big.pointSizeF() * 1.5);
    const QFontMetrics fm(fontMetrics());
    const int width = fm.horizontalAdvance(tr("Recording quality")) + fm.horizontalAdvance(tr("Good")) + 24;
    return QSize(width, fm.height() + QFontMetrics(big).height() + 14 + 8);
}

QSize RecordingQualityBar::sizeHint() const {
    return QSize(minimumSizeHint().width() + 20, minimumSizeHint().height());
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

    const qreal v = qBound<qreal>(0, static_cast<qreal>(value()) / maximum(), 1);
    const bool measured = v > 0;

    // verdict in a word and a colour
    QColor color = Theme::bad();
    QString verdict = tr("Poor");
    if (v > 0.66) {color = Theme::good(); verdict = tr("Good");}
    else if (v > 0.33) {color = Theme::warn(); verdict = tr("Fair");}

    // first line: name on the left, verdict on the right
    const QFontMetrics fm(fontMetrics());
    painter.setPen(Theme::textMuted());
    painter.drawText(QRectF(0, 0, width(), fm.height()), Qt::AlignLeft | Qt::AlignVCenter, tr("Recording quality"));
    if (measured) {
        painter.setPen(color);
        painter.drawText(QRectF(0, 0, width(), fm.height()), Qt::AlignRight | Qt::AlignVCenter, verdict);
    }

    // second line: the number, large
    QFont big(font());
    big.setPointSizeF(big.pointSizeF() * 1.5);
    big.setWeight(QFont::DemiBold);
    const QFontMetrics bfm(big);
    const qreal numberTop = fm.height() + 1;
    painter.setFont(big);
    painter.setPen(measured ? Theme::text() : Theme::textMuted());
    const QString number = measured ? QString("%1 %").arg(qRound(v * 100)) : QString("-");
    painter.drawText(QRectF(0, numberTop, width(), bfm.height()), Qt::AlignLeft | Qt::AlignVCenter, number);

    // bar in ten segments, so that levels can be compared from key to key
    const qreal barHeight = 12;
    const qreal barTop = height() - barHeight - 1;
    const int segments = 10;
    const qreal gap = 3;
    const qreal segmentWidth = (width() - gap * (segments - 1)) / segments;
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < segments; ++i) {
        const QRectF segment(i * (segmentWidth + gap), barTop, segmentWidth, barHeight);
        painter.setBrush(Theme::raised());
        painter.drawRoundedRect(segment, 3, 3);
        const qreal share = qBound<qreal>(0, v * segments - i, 1);     // filled part of this segment
        if (share > 0) {
            painter.save();
            painter.setClipRect(QRectF(segment.left(), segment.top(), segment.width() * share, segment.height()));
            painter.setBrush(color);
            painter.drawRoundedRect(segment, 3, 3);
            painter.restore();
        }
    }
}
