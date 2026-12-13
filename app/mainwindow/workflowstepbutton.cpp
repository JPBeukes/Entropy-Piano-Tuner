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

#include "theme.h"

namespace {
const int PADDING = 10;
const int BADGE = 24;
const int GAP = 9;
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
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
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
    f.setWeight(QFont::DemiBold);
    return f;
}

QFont WorkflowStepButton::smallFont() const {
    QFont f(font());
    f.setPointSizeF(f.pointSizeF() * 0.85);
    return f;
}

QSize WorkflowStepButton::sizeHint() const {
    const QFontMetrics tfm(titleFont());
    const QFontMetrics sfm(smallFont());
    // room for the longest subtitle used, so the bar does not jump around
    const int textWidth = qMax(tfm.horizontalAdvance(mTitle),
                               qMax(sfm.horizontalAdvance(mSubtitle), sfm.horizontalAdvance("88 of 88 recorded")));
    const int hintWidth = mKeyHint.isEmpty() ? 0 : sfm.horizontalAdvance(mKeyHint) + 12 + GAP;
    return QSize(PADDING + BADGE + GAP + textWidth + 6 + hintWidth + PADDING,
                 qMax(BADGE, tfm.height() + sfm.height() + 2) + 2 * 8);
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

    const QRectF r(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));

    // background
    QColor background = Theme::surface();
    QColor outline = Theme::border();
    if (isChecked()) {
        background = Theme::raised();
        outline = Theme::accent();
    } else if (mHovered || isDown()) {
        background = Theme::raised();
    }
    p.setPen(QPen(outline, isChecked() ? 1.5 : 1));
    p.setBrush(background);
    p.drawRoundedRect(r, 8, 8);

    // badge with the number of the step, or a tick once the step is complete
    const QRectF badge(PADDING, (height() - BADGE) / 2.0, BADGE, BADGE);
    if (mDone) {
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::good());
        p.drawEllipse(badge);
        QPainterPath tick;
        tick.moveTo(badge.left() + 6.5, badge.center().y() + 0.5);
        tick.lineTo(badge.left() + 10.5, badge.center().y() + 4.5);
        tick.lineTo(badge.right() - 6.5, badge.center().y() - 4);
        p.setPen(QPen(Theme::window(), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(tick);
    } else {
        if (isChecked()) {
            p.setPen(Qt::NoPen);
            p.setBrush(Theme::accent());
        } else {
            p.setPen(QPen(Theme::textMuted(), 1.2));
            p.setBrush(Qt::NoBrush);
        }
        p.drawEllipse(badge);
        p.setFont(titleFont());
        p.setPen(isChecked() ? Theme::window() : Theme::textMuted());
        p.drawText(badge, Qt::AlignCenter, mBadge);
    }

    // key hint on the right
    const QFontMetrics sfm(smallFont());
    qreal right = width() - PADDING;
    if (!mKeyHint.isEmpty()) {
        const qreal w = sfm.horizontalAdvance(mKeyHint) + 12;
        const qreal h = sfm.height() + 4;
        const QRectF cap(right - w, (height() - h) / 2.0, w, h);
        p.setPen(QPen(Theme::border(), 1));
        p.setBrush(Theme::window());
        p.drawRoundedRect(cap, 4, 4);
        p.setFont(smallFont());
        p.setPen(Theme::textMuted());
        p.drawText(cap, Qt::AlignCenter, mKeyHint);
        right = cap.left() - GAP;
    }

    // title and subtitle
    const QFontMetrics tfm(titleFont());
    const qreal left = badge.right() + GAP;
    const qreal textHeight = tfm.height() + sfm.height() + 2;
    const qreal top = (height() - textHeight) / 2.0;
    p.setFont(titleFont());
    p.setPen(isChecked() ? Theme::text() : Theme::text().darker(115));
    p.drawText(QRectF(left, top, right - left, tfm.height()), Qt::AlignLeft | Qt::AlignVCenter, mTitle);
    p.setFont(smallFont());
    p.setPen(Theme::textMuted());
    p.drawText(QRectF(left, top + tfm.height() + 2, right - left, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
               sfm.elidedText(mSubtitle, Qt::ElideRight, static_cast<int>(right - left)));
}
