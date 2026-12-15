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

#include "workflowstepbutton.h"

#include <QPainter>
#include <QPainterPath>

#include "headerwidgets.h"
#include "theme.h"

namespace {
const int PADDING = 12;
const int BADGE = 24;
const int GAP = 8;
}

WorkflowStepButton::WorkflowStepButton(const QString &badge, const QString &title, const QString &keyHint, QWidget *parent) :
    QAbstractButton(parent),
    mBadge(badge),
    mTitle(title),
    mKeyHint(keyHint)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFixedHeight(Header::HEIGHT);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover);
}

void WorkflowStepButton::setSubtitle(const QString &subtitle) {
    if (mSubtitle == subtitle) {return;}
    mSubtitle = subtitle;
    updateGeometry();
    update();
}

void WorkflowStepButton::setDone(bool done) {
    if (mDone == done) {return;}
    mDone = done;
    update();
}

QFont WorkflowStepButton::titleFont() const {
    QFont f(font());
    f.setPixelSize(14);
    f.setWeight(QFont::DemiBold);
    return f;
}

QFont WorkflowStepButton::smallFont() const {
    QFont f(font());
    f.setPixelSize(12);
    return f;
}

QSize WorkflowStepButton::sizeHint() const {
    const QFontMetrics tfm(titleFont());
    const QFontMetrics sfm(smallFont());
    const int textWidth = qMax(tfm.horizontalAdvance(mTitle), sfm.horizontalAdvance(mSubtitle));
    return QSize(PADDING + BADGE + GAP + textWidth + 2 + PADDING, Header::HEIGHT);
}

QSize WorkflowStepButton::minimumSizeHint() const {
    return sizeHint();
}

void WorkflowStepButton::enterEvent(QEvent *event) {
    mHovered = true;
    update();
    QAbstractButton::enterEvent(event);
}

void WorkflowStepButton::leaveEvent(QEvent *event) {
    mHovered = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void WorkflowStepButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const bool selected = isChecked();
    Header::paintTab(p, rect(), selected, mHovered || isDown());

    const QColor foreground = selected ? Theme::text() : Theme::textMuted();
    const qreal bodyTop = selected ? 3 : Header::TAB_RISE;
    const qreal bodyHeight = Header::HEIGHT - Header::EDGE - bodyTop;
    const qreal centre = bodyTop + bodyHeight / 2.0;

    // badge with the number of the step, or a tick once the step is complete
    if (mDone) {
        const QRectF badge(PADDING, centre - 12, 24, 24);
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::good());
        p.drawEllipse(badge.adjusted(1, 1, -1, -1));
        QPainterPath tick;
        tick.moveTo(badge.left() + 7, badge.top() + 12.5);
        tick.lineTo(badge.left() + 10.2, badge.top() + 15.7);
        tick.lineTo(badge.left() + 17, badge.top() + 9);
        p.setPen(QPen(Theme::onColor(), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(tick);
    } else {
        const QRectF badge(PADDING + 1, centre - 11, 22, 22);
        p.setPen(QPen(foreground, 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(badge.adjusted(0.75, 0.75, -0.75, -0.75));
        QFont numberFont(smallFont());
        numberFont.setWeight(QFont::DemiBold);
        p.setFont(numberFont);
        p.drawText(badge, Qt::AlignCenter, mBadge);
    }

    // title and what has been done of the step
    const QFontMetrics tfm(titleFont());
    const QFontMetrics sfm(smallFont());
    const qreal left = PADDING + BADGE + GAP;
    const qreal textHeight = tfm.height() + 1 + sfm.height();
    const qreal top = centre - textHeight / 2.0;
    p.setFont(titleFont());
    p.setPen(foreground);
    p.drawText(QRectF(left, top, width() - left, tfm.height()), Qt::AlignLeft | Qt::AlignVCenter, mTitle);
    p.setFont(smallFont());
    p.setPen(Theme::textMuted());
    p.drawText(QRectF(left, top + tfm.height() + 1, width() - left, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter, mSubtitle);
}
