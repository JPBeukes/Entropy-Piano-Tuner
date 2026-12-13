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

#include "headerwidgets.h"

#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>

#include "theme.h"

namespace Header {

void paintTab(QPainter &p, const QRectF &rect, bool selected, bool hovered) {
    const qreal left = rect.left() + 0.5;
    const qreal right = rect.right() - 0.5;
    const qreal top = (selected ? 0 : TAB_RISE) + 0.5;
    const qreal bottom = selected ? HEIGHT : HEIGHT - EDGE;

    // round corners at the top, open at the bottom
    QPainterPath outline;
    outline.moveTo(left, bottom);
    outline.lineTo(left, top + RADIUS);
    outline.arcTo(QRectF(left, top, 2 * RADIUS, 2 * RADIUS), 180, -90);
    outline.lineTo(right - RADIUS, top);
    outline.arcTo(QRectF(right - 2 * RADIUS, top, 2 * RADIUS, 2 * RADIUS), 90, -90);
    outline.lineTo(right, bottom);
    QPainterPath area(outline);
    area.closeSubpath();

    if (selected) {
        // part of the page: same colour, accent along the top, no line below
        p.fillPath(area, Theme::page());
        p.save();
        p.setClipPath(area);
        p.fillRect(QRectF(rect.left(), 0, rect.width(), 3), Theme::accent());
        p.restore();
    } else {
        QColor fill = Theme::raised();
        if (hovered) {fill = Theme::isDark() ? fill.lighter(118) : fill.darker(104);}
        p.fillPath(area, fill);
        // the page casts a little shadow onto the foot of the tab
        QLinearGradient shadow(0, bottom - 6, 0, bottom);
        shadow.setColorAt(0, QColor(0, 0, 0, 0));
        shadow.setColorAt(1, QColor(0, 0, 0, Theme::isDark() ? 76 : 18));
        p.save();
        p.setClipPath(area);
        p.fillRect(QRectF(rect.left(), bottom - 6, rect.width(), 6), shadow);
        p.restore();
    }
    p.setPen(QPen(Theme::border(), 1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(outline);
}

}  // namespace Header

//-----------------------------------------------------------------------------
//                                Header bar
//-----------------------------------------------------------------------------

HeaderBar::HeaderBar(QWidget *parent) :
    QWidget(parent)
{
    mLayout = new QHBoxLayout(this);
    mLayout->setContentsMargins(12, 0, 12, 0);
    mLayout->setSpacing(0);
    setFixedHeight(Header::HEIGHT);
}

void HeaderBar::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), Theme::band());

    // soft shadow that the page casts upwards
    const int edge = height() - Header::EDGE;
    QLinearGradient shadow(0, edge - 8, 0, edge);
    shadow.setColorAt(0, QColor(40, 32, 20, 0));
    shadow.setColorAt(1, Theme::isDark() ? QColor(0, 0, 0, 64) : QColor(40, 32, 20, 15));
    p.fillRect(QRect(Header::PAGE_RADIUS, edge - 8, width() - Header::PAGE_RADIUS, 8), shadow);

    // upper edge of the page, the selected tab paints over its part
    p.setPen(QPen(Theme::border(), 1));
    p.drawLine(QPointF(Header::PAGE_RADIUS, edge + 0.5), QPointF(width(), edge + 0.5));
}

//-----------------------------------------------------------------------------
//                            Header tool button
//-----------------------------------------------------------------------------

HeaderToolButton::HeaderToolButton(QAction *action, Kind kind, QWidget *parent) :
    QAbstractButton(parent),
    mAction(action),
    mKind(kind)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover);
    setFixedHeight(Header::HEIGHT);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setToolTip(action->toolTip());

    connect(this, &QAbstractButton::clicked, action, &QAction::trigger);
    connect(action, &QAction::changed, this, [this]() {
        setToolTip(mAction->toolTip());
        setEnabled(mAction->isEnabled());
        updateGeometry();
        update();
    });
}

QFont HeaderToolButton::labelFont() const {
    QFont f(font());
    f.setPixelSize(12);
    return f;
}

QSize HeaderToolButton::sizeHint() const {
    const int padding = (mKind == TAB) ? 10 : 6;
    const int minimum = (mKind == TAB) ? 64 : 54;
    const int textWidth = QFontMetrics(labelFont()).horizontalAdvance(mAction->iconText());
    return QSize(qMax(minimum, textWidth + 2 * padding + 2), Header::HEIGHT);
}

void HeaderToolButton::enterEvent(QEvent *event) {
    mHovered = true;
    update();
    QAbstractButton::enterEvent(event);
}

void HeaderToolButton::leaveEvent(QEvent *event) {
    mHovered = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void HeaderToolButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const bool selected = (mKind == TAB) && mAction->isCheckable() && mAction->isChecked();
    if (mKind == TAB) {
        Header::paintTab(p, rect(), selected, mHovered || isDown());
    } else if (mHovered || isDown()) {
        p.setPen(Qt::NoPen);
        p.setBrush(Theme::raised());
        p.drawRoundedRect(QRectF(0.5, Header::TAB_RISE + 2.5, width() - 1, Header::TAB_HEIGHT - 6), Header::RADIUS, Header::RADIUS);
    }

    // symbol above its name, in the middle of the body of the tab
    const QFontMetrics fm(labelFont());
    const int iconSize = 18;
    const int gap = 3;
    const qreal contentHeight = iconSize + gap + fm.height();
    const qreal bodyTop = selected ? 3 : Header::TAB_RISE;
    const qreal bodyHeight = Header::HEIGHT - Header::EDGE - bodyTop;
    const qreal top = bodyTop + (bodyHeight - contentHeight) / 2.0;

    const QIcon::Mode mode = isEnabled() ? QIcon::Normal : QIcon::Disabled;
    mAction->icon().paint(&p, QRect((width() - iconSize) / 2, qRound(top), iconSize, iconSize), Qt::AlignCenter, mode);
    p.setFont(labelFont());
    p.setPen(isEnabled() ? Theme::text() : Theme::textDisabled());
    p.drawText(QRectF(0, top + iconSize + gap, width(), fm.height()), Qt::AlignHCenter | Qt::AlignVCenter, mAction->iconText());
}

//-----------------------------------------------------------------------------
//                               Joined tabs
//-----------------------------------------------------------------------------

JoinedTabs::JoinedTabs(QWidget *parent) :
    QWidget(parent)
{
    setFixedHeight(Header::HEIGHT);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void JoinedTabs::addTab(QWidget *tab) {
    tab->setParent(this);
    mTabs.append(tab);
    updateGeometry();
}

QSize JoinedTabs::sizeHint() const {
    int width = 0;
    for (QWidget *tab : mTabs) {width += tab->sizeHint().width();}
    // neighbours overlap by the width of their common line
    width -= qMax(0, mTabs.size() - 1);
    return QSize(width, Header::HEIGHT);
}

void JoinedTabs::resizeEvent(QResizeEvent *) {
    int x = 0;
    for (QWidget *tab : mTabs) {
        const int width = tab->sizeHint().width();
        tab->setGeometry(x, 0, width, Header::HEIGHT);
        x += width - 1;
    }
}

//-----------------------------------------------------------------------------
//                                Step arrow
//-----------------------------------------------------------------------------

StepArrow::StepArrow(QWidget *parent) :
    QWidget(parent)
{
    setFixedSize(26, Header::HEIGHT);
}

void StepArrow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal cx = width() / 2.0;
    const qreal cy = Header::TAB_RISE + Header::TAB_HEIGHT / 2.0;
    QPainterPath chevron;
    chevron.moveTo(cx - 2, cy - 4.5);
    chevron.lineTo(cx + 2.5, cy);
    chevron.lineTo(cx - 2, cy + 4.5);
    p.setPen(QPen(Theme::textMuted(), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(chevron);
}

//-----------------------------------------------------------------------------
//                                Page frame
//-----------------------------------------------------------------------------

PageFrame::PageFrame(QWidget *parent) :
    QWidget(parent)
{
}

void PageFrame::setCardColored(bool cardColored) {
    mCardColored = cardColored;
    update();
}

void PageFrame::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Theme::band());

    const qreal r = Header::PAGE_RADIUS;
    const qreal top = -Header::EDGE;        // the corner starts on the line that the head draws
    QPainterPath page;
    page.moveTo(0, height());
    page.lineTo(0, top + r);
    page.arcTo(QRectF(0, top, 2 * r, 2 * r), 180, -90);
    page.lineTo(width(), top);
    page.lineTo(width(), height());
    page.closeSubpath();
    p.fillPath(page, mCardColored ? Theme::surface() : Theme::page());

    QPainterPath corner;
    corner.moveTo(0.5, top + r + 2);
    corner.lineTo(0.5, top + r);
    corner.arcTo(QRectF(0.5, top + 0.5, 2 * r, 2 * r), 180, -90);
    p.setPen(QPen(Theme::border(), 1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(corner);
}
