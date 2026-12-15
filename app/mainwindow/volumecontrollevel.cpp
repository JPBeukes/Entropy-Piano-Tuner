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

#include "volumecontrollevel.h"
#include <QLabel>
#include <QDebug>
#include <QPainter>
#include <QPainterPath>

#include "theme.h"

VolumeControlLevel::VolumeControlLevel(QWidget *parent)
    : QProgressBar(parent),
      mValueBuffer(0)
{
    QObject::connect(&mUpdateTimer, SIGNAL(timeout()), this, SLOT(updateValue()));
    mUpdateTimer.start(1000 / 24);  // 24 fps
    setMaximum(100000);
    setWhatsThis(tr("This bar displays the current input level."));
    setToolTip(tr("Input level of the microphone. A recording starts when the level passes 'On' and ends when it falls below 'Off'."));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

VolumeControlLevel::~VolumeControlLevel()
{
    mUpdateTimer.stop();
}


void VolumeControlLevel::levelChanged(double value)
{
    mValueBuffer = std::max(0.0, std::min(value, 1.0)) * maximum();
}

void VolumeControlLevel::updateValue()
{
    if (value() == static_cast<int>(mValueBuffer)) {return;}
    setValue(mValueBuffer);
    update();
}

void VolumeControlLevel::setThresholds(double stopLevel, double onLevel)
{
    mStopLevel = stopLevel;
    mOnLevel = onLevel;
    update();
}

QSize VolumeControlLevel::sizeHint() const
{
    QFont small(font());
    small.setPixelSize(11);
    return QSize(260, 4 + 14 + 4 + 2 + QFontMetrics(small).height());
}

QSize VolumeControlLevel::minimumSizeHint() const
{
    return QSize(160, sizeHint().height());
}

void VolumeControlLevel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // a row of steps, lit from the left up to the level
    const int segments = 48;
    const qreal gap = 3;
    const qreal top = 4;
    const qreal barHeight = 14;
    const qreal segmentWidth = (width() - gap * (segments - 1)) / segments;
    const qreal level = maximum() > 0 ? static_cast<qreal>(value()) / maximum() : 0;
    const int lit = qRound(level * segments);

    p.setPen(Qt::NoPen);
    for (int i = 0; i < segments; ++i) {
        const qreal position = (i + 0.5) / segments;
        QColor color = Theme::raised();
        if (i < lit) {
            // pale while still below the level where a recording ends,
            // green once the level is high enough to start one
            if (position < mStopLevel) {color = Theme::tint(Theme::info(), 45);}
            else if (position >= mOnLevel) {color = Theme::good();}
            else {color = Theme::info();}
        }
        p.setBrush(color);
        p.drawRoundedRect(QRectF(i * (segmentWidth + gap), top, segmentWidth, barHeight), 2, 2);
    }

    // the two thresholds with their names
    QFont small(font());
    small.setPixelSize(11);
    p.setFont(small);
    const QFontMetrics fm(small);
    auto drawThreshold = [&](double position, const QString &name) {
        const qreal x = qBound<qreal>(1, width() * position, width() - 1);
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::text());
        p.drawRoundedRect(QRectF(x - 1, top - 4, 2, barHeight + 8), 1, 1);
        p.setPen(Theme::textMuted());
        const int w = fm.horizontalAdvance(name);
        const qreal tx = qBound<qreal>(0, x - w * 0.4, width() - w);
        p.drawText(QPointF(tx, top + barHeight + 4 + 2 + fm.ascent()), name);
    };
    drawThreshold(mStopLevel, tr("Off"));
    drawThreshold(mOnLevel, tr("On"));
}
