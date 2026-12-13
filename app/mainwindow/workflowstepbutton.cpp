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
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);     // reaches down to the line below the tabs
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
    const int textWidth = qMax(tfm.horizontalAdvance(mTitle), sfm.horizontalAdvance(mSubtitle));
    const int hintWidth = mKeyHint.isEmpty() ? 0 : sfm.horizontalAdvance(mKeyHint) + 12 + GAP;
    return QSize(PADDING + BADGE + GAP + textWidth + 6 + hintWidth + PADDING,
                 qMax(BADGE, tfm.height() + sfm.height() + 2) + 2 * 8 + 3);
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

    // Shape of a tab: round corners at the top, open at the bottom.
    const qreal w = width();
    const qreal h = height();
    const qreal radius = 8;
    auto tabShape = [&](qreal bottom) {
        QPainterPath path;
        path.moveTo(0.5, bottom);
        path.lineTo(0.5, radius + 0.5);
        path.arcTo(QRectF(0.5, 0.5, 2 * radius, 2 * radius), 180, -90);
        path.lineTo(w - 0.5 - radius, 0.5);
        path.arcTo(QRectF(w - 0.5 - 2 * radius, 0.5, 2 * radius, 2 * radius), 90, -90);
        path.lineTo(w - 0.5, bottom);
        return path;
    };

    if (isChecked()) {
        // The selected tab is part of the page below: same colour, no line in
        // between (it covers the line that the bar draws along its bottom).
        const QPainterPath outline = tabShape(h);
        QPainterPath area(outline);
        area.closeSubpath();
        p.fillPath(area, Theme::surface());
        p.save();
        p.setClipPath(area);
        p.fillRect(QRectF(0, 0, w, 3.5), Theme::accent());
        p.restore();
        p.setPen(QPen(Theme::border(), 1));
        p.setBrush(Qt::NoBrush);
        p.drawPath(outline);
    } else if (mHovered || isDown()) {
        QPainterPath area(tabShape(h - 1));
        area.closeSubpath();
        p.fillPath(area, Theme::raised());
    }

    // badge with the number of the step, or a tick once the step is complete
    const QRectF badge(PADDING, (height() - BADGE) / 2.0 + 1, BADGE, BADGE);
    if (mDone) {
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::good());
        p.drawEllipse(badge);
        QPainterPath tick;
        tick.moveTo(badge.left() + 6.5, badge.center().y() + 0.5);
        tick.lineTo(badge.left() + 10.5, badge.center().y() + 4.5);
        tick.lineTo(badge.right() - 6.5, badge.center().y() - 4);
        p.setPen(QPen(Theme::onColor(), 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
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
        p.setPen(isChecked() ? Theme::onColor() : Theme::textMuted());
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
    const qreal top = (height() - textHeight) / 2.0 + 1;
    p.setFont(titleFont());
    p.setPen(isChecked() ? Theme::text() : Theme::textMuted());
    p.drawText(QRectF(left, top, right - left, tfm.height()), Qt::AlignLeft | Qt::AlignVCenter, mTitle);
    p.setFont(smallFont());
    p.setPen(Theme::textMuted());
    p.drawText(QRectF(left, top + tfm.height() + 2, right - left, sfm.height()), Qt::AlignLeft | Qt::AlignVCenter,
               sfm.elidedText(mSubtitle, Qt::ElideRight, static_cast<int>(right - left)));
}
