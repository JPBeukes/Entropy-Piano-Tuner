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

#include "hoverpopover.h"

#include <QEvent>
#include <QGuiApplication>
#include <QLabel>
#include <QPainter>
#include <QScreen>
#include <QVBoxLayout>

#include "theme.h"

HoverPopover::HoverPopover() :
    QFrame(nullptr, Qt::ToolTip | Qt::FramelessWindowHint)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet("background: transparent; border: none;");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    mLabel = new QLabel;
    mLabel->setWordWrap(true);
    mLabel->setTextFormat(Qt::RichText);
    layout->addWidget(mLabel);

    mShowTimer.setSingleShot(true);
    mShowTimer.setInterval(250);
    connect(&mShowTimer, &QTimer::timeout, this, [this]() {
        if (mTarget) {showFor(mTarget);}      // a leave event stops the timer
    });
}

HoverPopover *HoverPopover::instance() {
    static HoverPopover *popover = new HoverPopover;
    return popover;
}

void HoverPopover::attach(QWidget *target, const TextProvider &provider, int width, bool alignRight) {
    HoverPopover *popover = instance();
    popover->mEntries.insert(target, Entry{provider, width, alignRight});
    target->installEventFilter(popover);
    target->setAttribute(Qt::WA_Hover);
    connect(target, &QObject::destroyed, popover, [popover](QObject *object) {popover->mEntries.remove(object);});
}

bool HoverPopover::eventFilter(QObject *object, QEvent *event) {
    switch (event->type()) {
    case QEvent::Enter:
        mTarget = qobject_cast<QWidget*>(object);
        mShowTimer.start();
        break;
    case QEvent::Leave:
    case QEvent::MouseButtonPress:
    case QEvent::Hide:
    case QEvent::WindowDeactivate:
        if (object == mTarget) {
            mShowTimer.stop();
            hide();
        }
        break;
    default:
        break;
    }
    return false;
}

void HoverPopover::showFor(QWidget *target) {
    const auto entry = mEntries.constFind(target);
    if (entry == mEntries.constEnd()) {return;}
    const QString text = entry->provider();
    if (text.isEmpty()) {return;}

    QPalette labelPalette(mLabel->palette());
    labelPalette.setColor(QPalette::WindowText, Theme::text());
    mLabel->setPalette(labelPalette);
    mLabel->setText(text);
    setFixedWidth(entry->width);
    mLabel->setFixedWidth(entry->width - 28);
    adjustSize();

    QPoint position = target->mapToGlobal(QPoint(0, target->height() + 8));
    if (entry->alignRight) {
        position.setX(target->mapToGlobal(QPoint(target->width(), 0)).x() - width());
    }
    if (QScreen *screen = target->screen()) {
        const QRect area = screen->availableGeometry();
        position.setX(qBound(area.left() + 4, position.x(), area.right() - width() - 4));
    }
    move(position);
    show();
    update();
}

void HoverPopover::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Theme::border(), 1));
    p.setBrush(Theme::surface());
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);
}
