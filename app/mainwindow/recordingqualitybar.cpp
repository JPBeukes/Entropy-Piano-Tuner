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

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    updateValue(0);
}


//-----------------------------------------------------------------------------
//                   Functions suggesting the minimal sizes
//-----------------------------------------------------------------------------

namespace {
QFont numberFont(const QFont &base) {
    QFont f(base);
    f.setPixelSize(36);
    f.setWeight(QFont::Bold);
    f.setLetterSpacing(QFont::PercentageSpacing, 97);
    return f;
}
}

QSize RecordingQualityBar::minimumSizeHint() const {
    const QFontMetrics fm(numberFont(font()));
    return QSize(16 + 12 + fm.horizontalAdvance("100") + 22, fm.height());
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

    const qreal v = qBound<qreal>(0, static_cast<qreal>(value()) / maximum(), 1);
    const bool measured = v > 0;

    // the number, as large as the name of the key beside it
    const QFont big(numberFont(font()));
    const QFontMetrics bfm(big);
    const qreal centre = height() / 2.0;
    const qreal barHeight = bfm.capHeight();        // the bar is as high as the digits
    const QString number = measured ? QString::number(qRound(v * 100)) : QString("-");
    // The number stands in a box wide enough for "100", so the bar beside it
    // keeps its place and its width whatever the number is.
    const int boxWidth = bfm.horizontalAdvance("100");
    const int numberWidth = bfm.horizontalAdvance(number);
    const qreal baseline = centre + barHeight / 2.0;
    painter.setFont(big);
    painter.setPen(measured ? Theme::text() : Theme::textMuted());
    const qreal barWidth = 16;
    const qreal numberLeft = barWidth + 12;     // the bar stands on the left of the number
    painter.drawText(QPointF(numberLeft + boxWidth - numberWidth, baseline), number);

    QFont unit(font());
    unit.setPixelSize(17);
    unit.setWeight(QFont::DemiBold);
    if (measured) {
        painter.setFont(unit);
        painter.setPen(Theme::textMuted());
        painter.drawText(QPointF(numberLeft + boxWidth + 2, baseline), "%");
    }
    const qreal x = 0;

    // A vertical bar of steps beside the number, filled from the bottom and
    // growing stronger towards the top. It is as high as the widget.
    const int segments = 8;
    const qreal gap = 2;
    const qreal barTop = 1;
    const qreal barBottom = height() - 1;
    const qreal segmentHeight = (barBottom - barTop - gap * (segments - 1)) / segments;
    if (segmentHeight < 1) {return;}
    const int lit = qRound(segments * v);
    painter.setPen(Qt::NoPen);
    for (int i = 0; i < segments; ++i) {       // i = 0 is the lowest step
        QColor color = Theme::raised();
        if (i < lit) {
            color = Theme::good();
            color.setAlphaF(qMin(1.0, 0.35 + 0.65 * i / (segments * 0.8)));
        }
        painter.setBrush(color);
        const qreal y = barBottom - (i + 1) * segmentHeight - i * gap;
        painter.drawRoundedRect(QRectF(x, y, barWidth, segmentHeight), 1.5, 1.5);
    }
}
