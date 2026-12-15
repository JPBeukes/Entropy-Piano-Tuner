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

#include "recordingstatusgraphicsview.h"
#include "../core/messages/messagenewfftcalculated.h"
#include "../core/messages/messagemodechanged.h"
#include "../core/messages/messagesignalanalysis.h"
#include <QBoxLayout>
#include <QDebug>

#include "theme.h"

const QRectF RecordingStatusGraphicsView::SCENE_RECT(-50, -50, 100, 100);

RecordingStatusGraphicsView::RecordingStatusGraphicsView(QWidget *parent)
    : QGraphicsView(parent),
      mScene(SCENE_RECT)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFixedSize(36, 36);
    setRenderHint(QPainter::Antialiasing);
    setToolTip(tr("Grey ring: not listening. Green ring: waiting for a keystroke. Red dot: recording. Blue arc: analysing the recording."));
    setWhatsThis(tr("This item displays the status of the recorder. A red circle indicates that the audio signal is currently recorded. A blue rotating circle is shown when the program processes the recorded signal. A green pause symbol is displayed if you can record the next key."));

    // no background, and no border!
    setStyleSheet("background: transparent; border: none");

    setScene(&mScene);

    // recording: filled red dot
    mRecordDot = mScene.addEllipse(-40, -40, 80, 80, QPen(Qt::NoPen));
    mRecordItems.push_back(mRecordDot);

    // waiting for a keystroke: ring, green while listening and grey otherwise
    mReadyRing = mScene.addEllipse(-38, -38, 76, 76);
    mPauseItems.push_back(mReadyRing);

    // analysing: rotating blue arc
    QPainterPath path;
    path.arcMoveTo(-38, -38, 76, 76, 0);
    path.arcTo(-38, -38, 76, 76, 0, 360);
    mProgressArc = mScene.addPath(path);
    mProgressItems.push_back(mProgressArc);

    applyTheme();
    QObject::connect(Theme::Notifier::instance(), &Theme::Notifier::changed, this, [this]() {applyTheme();});

    QObject::connect(&mProgressTimer, SIGNAL(timeout()), this, SLOT(onProcess()));

    // hide all, show pause
    setItemVisible(mRecordItems, false);
    setItemVisible(mProgressItems, false);
    setItemVisible(mPauseItems, true);
}

RecordingStatusGraphicsView::~RecordingStatusGraphicsView()
{

}

QSize RecordingStatusGraphicsView::sizeHint() const {
    return QSize(36, 36);
}

void RecordingStatusGraphicsView::showEvent(QShowEvent *event) {
    fitInView(SCENE_RECT, Qt::KeepAspectRatio);
    QGraphicsView::showEvent(event);
}

void RecordingStatusGraphicsView::resizeEvent(QResizeEvent *event) {
    fitInView(SCENE_RECT, Qt::KeepAspectRatio);
    updateGeometry();
    QGraphicsView::resizeEvent(event);
}

void RecordingStatusGraphicsView::handleMessage(MessagePtr m) {
    switch (m->getType()) {
    case Message::MSG_SIGNAL_ANALYSIS: {
        auto msa(std::static_pointer_cast<MessageSignalAnalysis>(m));
        if (msa->status() == MessageSignalAnalysis::Status::STARTED) {
            setItemVisible(mRecordItems, false);
            setItemVisible(mPauseItems, false);
            setItemVisible(mProgressItems, true);
            mProgressTimer.start(1000.0 / 24);  // 24 fps
        } else {
            setItemVisible(mRecordItems, false);
            setItemVisible(mProgressItems, false);
            setItemVisible(mPauseItems, true);
            mProgressTimer.stop();
        }
        break;
    }
    case Message::MSG_MODE_CHANGED: {
        auto mmc(std::static_pointer_cast<MessageModeChanged>(m));
        mListening = mmc->getMode() == MODE_RECORDING || mmc->getMode() == MODE_TUNING;
        applyTheme();
        break;
    }
    case Message::MSG_RECORDING_STARTED:
        setItemVisible(mRecordItems, true);
        setItemVisible(mProgressItems, false);
        setItemVisible(mPauseItems, false);
        mProgressTimer.stop();
        break;
    default:
        break;
    }
}

void RecordingStatusGraphicsView::applyTheme() {
    mRecordDot->setBrush(QBrush(Theme::bad()));
    mReadyRing->setPen(QPen((mListening && !mPaused) ? Theme::good() : Theme::textMuted(), 9));
    mReadyRing->setBrush(Qt::NoBrush);
    QConicalGradient gradient(0, 0, 0);
    QColor arc(Theme::info());
    gradient.setColorAt(0, arc);
    arc.setAlpha(0);
    gradient.setColorAt(1, arc);
    mProgressArc->setPen(QPen(QBrush(gradient), 9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
}

void RecordingStatusGraphicsView::setItemVisible(const std::vector<QGraphicsItem*> &items, bool visible) {
    for (auto item : items) {
        item->setVisible(visible);
    }
}

void RecordingStatusGraphicsView::onProcess() {
    for (auto item : mProgressItems) {
        item->setRotation(item->rotation() + 5);
    }
}
