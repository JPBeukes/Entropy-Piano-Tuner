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
    return QSize(220, 12 + 6 + fontMetrics().height() + 2);
}

QSize VolumeControlLevel::minimumSizeHint() const
{
    return QSize(120, sizeHint().height());
}

void VolumeControlLevel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal trackHeight = 12;
    const QRectF track(0.5, 0.5, width() - 1, trackHeight);
    const qreal level = maximum() > 0 ? static_cast<qreal>(value()) / maximum() : 0;

    // track
    QPainterPath trackPath;
    trackPath.addRoundedRect(track, trackHeight / 2, trackHeight / 2);
    p.fillPath(trackPath, Theme::raised());

    // level: grey while too quiet, blue in between, green once it triggers
    QColor fill = Theme::textMuted();
    if (level >= mOnLevel) {fill = Theme::good();}
    else if (level >= mStopLevel) {fill = Theme::info();}
    p.save();
    p.setClipPath(trackPath);
    p.fillRect(QRectF(track.left(), track.top(), track.width() * level, track.height()), fill);
    p.restore();
    p.setPen(QPen(Theme::border(), 1));
    p.drawPath(trackPath);

    // threshold ticks with their names
    const QFontMetrics fm(fontMetrics());
    auto drawThreshold = [&](double position, const QString &name) {
        const qreal x = track.left() + track.width() * position;
        p.setPen(QPen(Theme::text(), 1.5));
        p.drawLine(QPointF(x, track.top() - 0.5), QPointF(x, track.bottom() + 5));
        p.setPen(Theme::textMuted());
        const int w = fm.horizontalAdvance(name);
        qreal tx = qBound<qreal>(0, x - w / 2.0, width() - w);
        p.drawText(QPointF(tx, track.bottom() + 6 + fm.ascent()), name);
    };
    drawThreshold(mStopLevel, tr("Off"));
    drawThreshold(mOnLevel, tr("On"));
}
