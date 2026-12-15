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

#include "keyboardgraphicsview.h"
#include <QFontDatabase>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QShortcut>
#include <QLinearGradient>
#include <QDebug>
#include <QGraphicsTextItem>
#include <QGraphicsSimpleTextItem>
#include <QScroller>
#include "core/system/eptexception.h"
#include "core/messages/messagekeyselectionchanged.h"
#include "core/messages/messagehandler.h"
#include "core/messages/messagepreliminarykey.h"
#include "core/messages/messagekeydatachanged.h"
#include "core/messages/messageprojectfile.h"
#include "core/messages/messagesignalanalysis.h"
#include "core/messages/messagemodechanged.h"
#include "core/piano/piano.h"
#include "autoscaledtokeyboardgraphicsview.h"
#include "keyboard/graphicskeyitem.h"
#include "fullscreenkeyboarddialog.h"
#include "displaysize.h"
#include <QPainter>
#include <QVariantAnimation>
#include <cmath>
#include "theme.h"

using piano::STATE_FORCED;
using piano::STATE_NORMAL;
using piano::KC_BLACK;
using piano::KC_WHITE;

const qreal KeyboardGraphicsView::GLOBAL_SCALING = 1;
const qreal KeyboardGraphicsView::PEN_THIN_LINE = 1 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::PEN_MEDIUM_LINE = 2 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::KEY_WIDTH = 10 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::KEY_HEIGHT = 80 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::QUALITY_BAR_HEIGHT = 12 * KeyboardGraphicsView::GLOBAL_SCALING;
// From the top: the quality bars, the markers (as high as a key is wide), then the keys.
const qreal KeyboardGraphicsView::KEY_SPACING_TO_MARKERS = KeyboardGraphicsView::QUALITY_BAR_HEIGHT + 3 * KeyboardGraphicsView::GLOBAL_SCALING
                                                         + KeyboardGraphicsView::KEY_WIDTH + 2 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::KEY_MARKERS_MARGIN = 1 * KeyboardGraphicsView::GLOBAL_SCALING;
const qreal KeyboardGraphicsView::TOTAL_HEIGHT = KeyboardGraphicsView::KEY_HEIGHT + KeyboardGraphicsView::KEY_SPACING_TO_MARKERS;
const qreal KeyboardGraphicsView::KEY_BLACK_TO_WHITE_RATIO = 0.6;
const qreal KeyboardGraphicsView::KEY_WHITE_KEY_SIZE = KeyboardGraphicsView::KEY_WIDTH * 12.0 / 7.0;


QColor KeyboardGraphicsView::keyPreliminaryColor() {return Theme::info();}
QColor KeyboardGraphicsView::keySelectedRecordedColor() {return Theme::good();}
QColor KeyboardGraphicsView::keySelectedUnrecordedColor() {return Theme::accent();}
const qreal KeyboardGraphicsView::KEY_FORCED_FACTOR = 0.5;
QColor KeyboardGraphicsView::keyPreliminaryAndSelectedColor() {return Theme::warn();}

KeyboardGraphicsView::KeyboardGraphicsView(QWidget *parent)
    : QGraphicsView(parent),
      mKeyboard(nullptr),
      mKeysGraphicsItems(0),
      mCenterOnKey(-1),
      mSelectedKey(-1),
      mSelectedKeyState(KeyState::STATE_NORMAL),
      mPreliminaryKey(-1),
      mKeyNumberOfA(-1) {
    GraphicsKeyItem::initShapes(KEY_WIDTH, KEY_HEIGHT * KEY_BLACK_TO_WHITE_RATIO,
                                KEY_WHITE_KEY_SIZE, KEY_HEIGHT - 2 * PEN_THIN_LINE);

    setScene(&mScene);
    setWhatsThis(tr("This window displays the keyboard. Each key has a small indicator that will display the current recording state of this key."));

    // antialiasing for nice lines
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform | QPainter::HighQualityAntialiasing);


    // The shortcuts for moving the selection are actions of the main window,
    // which calls the selection slots of this view.
    setFrameShape(QFrame::NoFrame);
    setStyleSheet("QGraphicsView { border: none; background: transparent; }");
    QObject::connect(Theme::Notifier::instance(), SIGNAL(changed()), this, SLOT(applyTheme()));
    setToolTip(tr("Click a key to select it. Click the selected key again to lock it, so that only this key is recorded.\n"
                  "Bars: recording quality of each key (red poor, amber fair, green good). Aim for a similar quality on all keys.\n"
                  "Dots: green when the key is recorded, with rings when a recording was just captured. In the Tune step blue is not measured yet, amber is measured but off, green is in tune.\n"
                  "A locked key is outlined in red and shows a pulsing R: only this key is recorded."));

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    if (DisplaySizeDefines::getSingleton()->keepKeyboardRatioFixed()) {
        QSizePolicy sp(sizePolicy());
        sp.setHeightForWidth(true);
        setSizePolicy(sp);
    }

    // scroll bar always off, looks nicer, since it is scrollable with the finger
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QScroller::grabGesture(this, QScroller::LeftMouseButtonGesture);
    QScrollerProperties probs(QScroller::scroller(this)->scrollerProperties());
    probs.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
    QScroller::scroller(this)->setScrollerProperties(probs);
}

KeyboardGraphicsView::~KeyboardGraphicsView()
{

}

void KeyboardGraphicsView::setKeyboard(const Keyboard *kb) {
    mKeyboard = kb;
    if (mKeyboard) {
        changeTotalNumberOfKeys(mKeyboard->getNumberOfKeys(), mKeyboard->getKeyNumberOfA4());
    }
}

void KeyboardGraphicsView::setSelection(int key, KeyState state, int preliminary) {
    selectKey(key, state, false);
    selectPreliminaryKey(preliminary);
}

void KeyboardGraphicsView::centerOnKey(int8_t key) {
    mCenterOnKey = key;
    if (key >= 0 && key < static_cast<int>(mKeysGraphicsItems.size())) {
        centerOn(mKeysGraphicsItems[key]);
    }
}

void KeyboardGraphicsView::showEvent(QShowEvent *event) {
    QGraphicsView::showEvent(event);
}

void KeyboardGraphicsView::resizeEvent(QResizeEvent *event) {
    if (!DisplaySizeDefines::getSingleton()->keepKeyboardRatioFixed()) {
        if (mResizeBlocked > 0) {
            --mResizeBlocked;
        } else {
            bool wGrH = width() / height() > mScene.width() / mScene.height();
            QSizePolicy sp(sizePolicy());
            sp.setHeightForWidth(wGrH);
            setSizePolicy(sp);

            mResizeBlocked += 2;
        }
    }

    QGraphicsView::resizeEvent(event);
    fitAllInView();
    centerOnKey(mCenterOnKey);
}

void KeyboardGraphicsView::scrollContentsBy(int dx, int dy) {
    QGraphicsView::scrollContentsBy(dx, dy);
    QRectF visibleRect(getVisibleContentsRect());

    for (AutoScaledToKeyboardGraphicsView *view : mAutoScaledGraphicsViews) {
        view->scene()->setSceneRect(visibleRect);
        view->fitInView(visibleRect, Qt::IgnoreAspectRatio);
    }
}

int KeyboardGraphicsView::heightForWidth( int w ) const {
    if (mScene.sceneRect().width() == 0) {
        return w * TOTAL_HEIGHT / (88 * KEY_WIDTH);
    }
    return std::ceil(w * mScene.height() / mScene.width()) + 1;
}

void KeyboardGraphicsView::mousePressEvent(QMouseEvent *event) {
    QGraphicsView::mousePressEvent(event);

    int newSelectedKey = getKeyAtPosition(event->pos());

    bool notifyListeners = true;
    if (newSelectedKey == mSelectedKey) {
        if (mSelectedKeyState == STATE_FORCED) {
            deselectKey(notifyListeners);
        } else {
            selectKey(newSelectedKey, STATE_FORCED, notifyListeners);
        }
    } else {
        selectKey(newSelectedKey, STATE_NORMAL, notifyListeners);
    }
}

void KeyboardGraphicsView::mouseMoveEvent(QMouseEvent *event) {
    QGraphicsView::mouseMoveEvent(event);

    if (event->buttons() & Qt::LeftButton) {
        int newSelectedKey = getKeyAtPosition(event->pos());
        if (newSelectedKey != mSelectedKey) {
            selectKey(newSelectedKey, STATE_NORMAL);
        }
    }
}

void KeyboardGraphicsView::keyPressEvent(QKeyEvent *event) {
    QGraphicsView::keyPressEvent(event);

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        selectKey(mSelectedKey, STATE_FORCED);
    }
}

void KeyboardGraphicsView::handleMessage(MessagePtr m) {
    switch (m->getType()) {
    case Message::MSG_KEY_SELECTION_CHANGED: {
        auto mksc(std::static_pointer_cast<MessageKeySelectionChanged>(m));
        selectKey(mksc->getKeyNumber(), mksc->getKeyState(), false);
        for (AutoScaledToKeyboardGraphicsView *scaledViews : mAutoScaledGraphicsViews) {
            scaledViews->highlightKey(mksc->getKeyNumber());
        }
        break;}
    case Message::MSG_MODE_CHANGED: {
        auto mmc(std::static_pointer_cast<MessageModeChanged>(m));
        mOperationMode = mmc->getMode();
        if (mKeyboard) {redrawAllMarkers();}
        break;
    }
    case Message::MSG_PRELIMINARY_KEY: {
        auto mpk(std::static_pointer_cast<MessagePreliminaryKey>(m));
        selectPreliminaryKey(mpk->getKeyNumber());
        break;
    }
    case Message::MSG_PROJECT_FILE: {
        auto mpf(std::static_pointer_cast<MessageProjectFile>(m));
        mConcertPitch = mpf->getPiano().getConcertPitch();
        mKeyboard = &mpf->getPiano().getKeyboard();
        changeTotalNumberOfKeys(mpf->getPiano().getKeyboard().getNumberOfKeys(), mpf->getPiano().getKeyboard().getKeyNumberOfA4());
        break;
    }
    case Message::MSG_CLEAR_RECORDING:
        // deselect all
        selectPreliminaryKey(NO_KEY);
        selectKey(NO_KEY, STATE_NORMAL);

        // redraw all markers
        redrawAllMarkers();
        break;
    case Message::MSG_KEY_DATA_CHANGED: {
        auto mkdc(std::static_pointer_cast<MessageKeyDataChanged>(m));
        updateColorMarker(mkdc->getIndex());
        setKeyColor(mkdc->getIndex());
        // While recording, new data of a key means that a recording was
        // captured (a first one or a replacement).
        if (mOperationMode == MODE_RECORDING && mkdc->getIndex() >= 0
                && mKeyboard && mKeyboard->at(mkdc->getIndex()).isRecorded()) {
            showCapture(mkdc->getIndex());
        }
        // update key
        break;
    }
    case Message::MSG_SIGNAL_ANALYSIS: {
        auto msa(std::static_pointer_cast<MessageSignalAnalysis>(m));
        if (msa->status() == MessageSignalAnalysis::Status::ENDED) {
            selectPreliminaryKey(NO_KEY);
        }
        break;
    }
    default:
        break;
    }
}


void KeyboardGraphicsView::resetKey(int8_t key0) {
    EptAssert(mKeyboard, "The key data structure has to exist");

    if (mKeyboard->getKeyColor(key0) == KC_BLACK) {
        // black
        mKeysGraphicsItems[key0]->setBrush(QBrush(Theme::keyBlack()));
    } else  {
        // white
        mKeysGraphicsItems[key0]->setBrush(QBrush(Theme::keyWhite()));
    }
    showLockOutline(key0, false);

    updateColorMarker(key0);
}

void KeyboardGraphicsView::setKeyColor(int8_t key) {
    EptAssert(key >= 0, "Key has to exist");
    EptAssert(mKeyboard, "Keyboard has to be set");
    QColor selectedKeyColor = getKeyColor(mKeyboard->getKeyColor(key),
                                          mSelectedKey == key,
                                          mSelectedKeyState,
                                          mKeyboard->at(key).isRecorded());
    QColor preliminaryColor = keyPreliminaryColor();

    if (mPreliminaryKey == key && mSelectedKey == key) {
        /*QLinearGradient g(0, 0, 5, 5);
        g.setSpread(QGradient::RepeatSpread);
        g.setColorAt(0, selectedKeyColor);
        g.setColorAt(1, preliminaryColor);
        mKeysGraphicsItems[mSelectedKey]->setBrush(QBrush(g));*/
        /*QColor c;
        c.setRed(preliminaryColor.red() * selectedKeyColor.red() / 255);
        c.setGreen(preliminaryColor.green() * selectedKeyColor.green() / 255);
        c.setBlue(preliminaryColor.blue() * selectedKeyColor.blue() / 255);
        mKeysGraphicsItems[mSelectedKey]->setBrush(QBrush(c));*/
        mKeysGraphicsItems[mSelectedKey]->setBrush(QBrush(keyPreliminaryAndSelectedColor()));
    } else if (mPreliminaryKey == key) {
        mKeysGraphicsItems[mPreliminaryKey]->setBrush(QBrush(preliminaryColor));
    } else if (mSelectedKey == key) {
        Q_UNUSED(selectedKeyColor);
        mKeysGraphicsItems[mSelectedKey]->setBrush(selectionBrush(mSelectedKeyState == STATE_FORCED));
        showLockOutline(key, mSelectedKeyState == STATE_FORCED);
    } else {
        showLockOutline(key, false);
        if (mKeyboard->getKeyColor(key) == KC_BLACK) {
            // black
            mKeysGraphicsItems[key]->setBrush(QBrush(Theme::keyBlack()));
        } else  {
            // white
            mKeysGraphicsItems[key]->setBrush(QBrush(Theme::keyWhite()));
        }
    }
}

void KeyboardGraphicsView::selectKey(int8_t key0, piano::KeyState keyState, bool notifyMessageListeners) {
    if (mSelectedKey == key0 && mSelectedKeyState == keyState) {
        // nothing changed
        return;
    }

    if (mSelectedKey >= 0) {
        if (mSelectedKey >= mKeyboard->getNumberOfKeys()) {
            return;  // out of rage
        }

        // reset key and marker!
        resetKey(mSelectedKey);

        // if old key was the preliminary key, mark it as gray
        if (mSelectedKey == mPreliminaryKey) {
            mKeysGraphicsItems[mPreliminaryKey]->setBrush(QBrush(keyPreliminaryColor()));
        }
    }

    const int8_t previousKey = mSelectedKey;
    mSelectedKey = key0;
    mSelectedKeyState = keyState;
    if (previousKey >= 0 && previousKey != key0 && previousKey < static_cast<int>(mMarkerPixmapItems.size())) {
        updateColorMarker(previousKey);     // its marker may have shown the lock
    }

    if (notifyMessageListeners) {
        MessageHandler::send<MessageKeySelectionChanged>(key0, mKeyboard->getKeyPtr(key0), keyState);
        emit selectionChanged(key0);
    }

    if (mSelectedKey < 0) {
        return;
    }

    mSelectedKeyState = keyState;
    setKeyColor(mSelectedKey);

    updateColorMarker(key0);
}

void KeyboardGraphicsView::selectPreliminaryKey(int8_t key0) {
    if (mPreliminaryKey == key0) {
        return;
    }

    int oldKey = mPreliminaryKey;
    mPreliminaryKey = key0;

    if (oldKey >= 0) {
        setKeyColor(oldKey);
    }

    if (mPreliminaryKey < 0) {
        return;
    }

    setKeyColor(mPreliminaryKey);
}

void KeyboardGraphicsView::redrawAllMarkers() {
    EptAssert(mKeyboard, "The key data structure has to exist");

    for (int8_t i = 0; i < (int8_t)mKeysGraphicsItems.size(); i++) {
        updateColorMarker(i);
    }
}

void KeyboardGraphicsView::updateColorMarker(int8_t key0) {
    EptAssert(mKeyboard, "The key data structure has to exist");

    if (key0 < 0) {
        return;  // an error occurred
    }

    const int state = markerState(key0);
    mMarkerPixmapItems[key0]->setPixmap(getPixmapForKeyRecordingState(state));
    if (state == 4) {
        startLockPulse();
    } else {
        mMarkerPixmapItems[key0]->setOpacity(1);
    }
    updateQualityBar(key0);
}

void KeyboardGraphicsView::updateQualityBar(int8_t key0) {
    if (key0 < 0 || key0 >= static_cast<int>(mQualityItems.size()) || !mQualityItems[key0]) {return;}
    const Key &key = mKeyboard->at(key0);
    const qreal quality = key.isRecorded() ? qBound<qreal>(0, key.getRecognitionQuality(), 1) : 0;

    // The bar grows from the bottom: red for a poor, amber for a fair and
    // green for a good recording.
    QColor color = Theme::bad();
    if (quality > 0.66) {color = Theme::good();}
    else if (quality > 0.33) {color = Theme::warn();}
    const qreal width = KEY_WIDTH - 4 * GLOBAL_SCALING;
    const qreal height = QUALITY_BAR_HEIGHT * quality;
    mQualityItems[key0]->setRect(key0 * KEY_WIDTH + 2 * GLOBAL_SCALING, QUALITY_BAR_HEIGHT - height, width, height);
    mQualityItems[key0]->setBrush(color);
    mQualityItems[key0]->setVisible(quality > 0);
}

int KeyboardGraphicsView::markerState(int8_t key0) const {
    const Key &key = mKeyboard->at(key0);

    // a locked key shows a red R in place of its dot
    if (key0 == mSelectedKey && mSelectedKeyState == STATE_FORCED) {
        return 4;
    }

    // The markers tell how far each key is in the current step. While
    // recording and calculating, a key is done (green) once it is recorded.
    if (mOperationMode != MODE_TUNING) {
        return key.isRecorded() ? 2 : 0;
    }

    // While tuning: blue as long as no pitch has been measured in this step,
    // amber once a pitch is measured but off, green when the key is in tune
    // (within 3 cents of the calculated pitch, as in the tuning curve).
    const double target = key.getComputedFrequency() * mConcertPitch / 440.0;
    if (target > 0 && key.getTunedFrequency() > 0) {
        const double cents = 1200.0 * std::log2(key.getTunedFrequency() / target);
        return std::fabs(cents) <= 3.0 ? 2 : 3;
    }
    return key.isRecorded() ? 1 : 0;
}

QPixmap KeyboardGraphicsView::getPixmapForKeyRecordingState(int state) {
    // Markers are drawn once in a 64 x 64 box (the size the scene scales from):
    // faint for nothing yet, blue for recorded, green for done, amber for
    // measured but off, a red R for the locked key (see markerState).
    static QPixmap pixmaps[5];
    static int generation = -1;
    if (generation != Theme::generation()) {
        generation = Theme::generation();
        for (QPixmap &p : pixmaps) {p = QPixmap();}
    }
    QPixmap &pixmap = pixmaps[qBound(0, state, 4)];
    if (pixmap.isNull()) {
        pixmap = QPixmap(64, 64);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        if (state == 4) {
            // R for record: only this key is recorded
            painter.setBrush(Theme::bad());
            painter.drawEllipse(QRectF(3, 3, 58, 58));
            QFont font;
            font.setPixelSize(40);
            font.setWeight(QFont::Black);
            painter.setFont(font);
            painter.setPen(Qt::white);
            painter.drawText(QRectF(3, 5, 58, 58), Qt::AlignCenter, "R");
        } else {
            const QColor colors[4] = {Theme::raised(), Theme::info(), Theme::good(), Theme::warn()};
            painter.setBrush(colors[qBound(0, state, 3)]);
            painter.drawEllipse(QRectF(9, 9, 46, 46));
        }
    }
    return pixmap;
}

QColor KeyboardGraphicsView::getKeyColor(piano::KeyColor color, bool selected, KeyState keyState, bool recorded) {
    // The selected key has the focus colour of the program (the same brass as
    // the selected tab and the highlighted column of the graphs). Whether the
    // key is recorded is told by its dot, not by the colour of the key.
    Q_UNUSED(keyState);
    Q_UNUSED(recorded);
    if (selected) {
        return Theme::accent();
    }
    if (color == KC_WHITE) {
        return Theme::keyWhite();
    }
    return Theme::keyBlack();
}

QBrush KeyboardGraphicsView::selectionBrush(bool locked) const {
    if (!locked) {
        return QBrush(Theme::accent());
    }
    // A locked key takes a soft red, with a red line along its edge (see
    // showLockOutline), so it can not be mistaken for a key that is only
    // selected.
    return QBrush(lockFill(mSelectedKey >= 0 && mKeyboard && mKeyboard->getKeyColor(mSelectedKey) == KC_BLACK));
}

QColor KeyboardGraphicsView::lockFill(bool blackKey) const {
    const QColor base = blackKey ? Theme::keyBlack() : Theme::keyWhite();
    const QColor red = Theme::bad();
    const qreal t = blackKey ? 0.55 : (Theme::isDark() ? 0.32 : 0.22);
    return QColor::fromRgbF(base.redF() + (red.redF() - base.redF()) * t,
                            base.greenF() + (red.greenF() - base.greenF()) * t,
                            base.blueF() + (red.blueF() - base.blueF()) * t);
}

void KeyboardGraphicsView::showLockOutline(int8_t key0, bool locked) {
    if (key0 < 0 || key0 >= static_cast<int>(mKeysGraphicsItems.size())) {return;}
    GraphicsKeyItem *item = dynamic_cast<GraphicsKeyItem*>(mKeysGraphicsItems[key0]);
    if (!item) {return;}
    item->setOutline(locked ? Theme::bad() : QColor());
    // a white key comes above its white neighbours, so that the line is whole
    if (mKeyboard->getKeyColor(key0) == KC_WHITE) {item->setZValue(locked ? 0.5 : 0);}
}

QRectF KeyboardGraphicsView::keyShape(int8_t key0) {
    double frac = 12.0 / 7.0;  // distribute 7 keys of a total size of 12

    switch ((key0 + 9 + (120 - mKeyboard->getKeyNumberOfA4())) % 12) {
    // white keys
    case 0: return QRectF((key0) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 2: return QRectF((key0 - 2 + 1 * frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 4: return QRectF((key0 - 4 + 2 * frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 5: return QRectF((key0 - 5 + 3 *frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 7: return QRectF((key0 - 7 + 4 * frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 9: return QRectF((key0 - 9 + 5 * frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);
    case 11: return QRectF((key0 - 11 + 6 * frac) * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH * frac, KEY_HEIGHT);

    // black keys
    default:
        return QRectF(key0 * KEY_WIDTH, KEY_SPACING_TO_MARKERS, KEY_WIDTH, KEY_HEIGHT * KEY_BLACK_TO_WHITE_RATIO);
    }
}

void KeyboardGraphicsView::changeTotalNumberOfKeys(int keys, int keyA) {
    if (keys == static_cast<int>(mMarkerPixmapItems.size()) && mKeyNumberOfA == keyA) {
        // no changes, but redraw markers
        redrawAllMarkers();
        return;
    }

    mKeyNumberOfA = keyA;

    clearCaptureRings();
    mScene.clear();  // clear all elements

    mKeysGraphicsItems.resize(keys);
    mMarkerPixmapItems.resize(keys);
    mQualityItems.assign(keys, nullptr);

    // big gradient as shadow
    QLinearGradient shadowGradient(0, 0, 0, KEY_HEIGHT);
    shadowGradient.setSpread(QGradient::PadSpread);
    shadowGradient.setColorAt(0.9, QColor(0, 0, 0, Theme::isDark() ? 160 : 0));
    shadowGradient.setColorAt(1, Qt::transparent);
    QGraphicsRectItem *shadowItem = mScene.addRect(0, 0, KEY_WIDTH * keys, KEY_HEIGHT, Qt::NoPen, QBrush(shadowGradient));
    shadowItem->setPos(0, KEY_SPACING_TO_MARKERS);


    // font for keys
    QFont keyFont;
    keyFont.setPixelSize(12);

    for (int8_t i = 0; i < (int8_t)(mMarkerPixmapItems.size()); i++) {
        auto keyColorType = mKeyboard->getKeyColor(i);
        QString keyText = QString::fromStdString(mKeyboard->getNoteName(i));

        // white keys are parted by a light line, black keys have no outline of their own
        QPen borderpen(QBrush(keyColorType == KC_BLACK ? Theme::keyBlack() : Theme::grid()), PEN_THIN_LINE);
        borderpen.setCosmetic(true);

        // marker pixmaps
        QGraphicsPixmapItem *pixmapItem = mScene.addPixmap(getPixmapForKeyRecordingState(markerState(i)));
        pixmapItem->setPos(i * KEY_WIDTH + KEY_MARKERS_MARGIN, QUALITY_BAR_HEIGHT + 3 * GLOBAL_SCALING);
        // 64 is the size of the picture
        pixmapItem->setScale(KEY_WIDTH / 64.0);
        // smooth transformation, nicer, non pixled borders
        pixmapItem->setTransformationMode(Qt::SmoothTransformation);
        mMarkerPixmapItems[i] = pixmapItem;

        // recording quality of this key: a faint track with a bar in it
        QGraphicsRectItem *track = mScene.addRect(i * KEY_WIDTH + 2 * GLOBAL_SCALING, 0, KEY_WIDTH - 4 * GLOBAL_SCALING,
                                                  QUALITY_BAR_HEIGHT, Qt::NoPen, QBrush(Theme::raised()));
        track->setAcceptedMouseButtons(Qt::NoButton);
        mQualityItems[i] = mScene.addRect(QRectF(), Qt::NoPen);
        mQualityItems[i]->setAcceptedMouseButtons(Qt::NoButton);
        updateQualityBar(i);

        // just paint A's, looks nicer. Remove clear lines, to paint all names
        QColor keyColor = getKeyColor(keyColorType, false, STATE_NORMAL, false);
        QColor textColor;
        if (keyColorType == KC_BLACK) {
            // black
            textColor = Qt::darkGray;
            keyText.clear();
        } else {
            // white key
            // only A's are black, all others are gray
            if ((i + 1200 - mKeyNumberOfA) % 12 == 0) {
                textColor = QColor(0x6a, 0x70, 0x7c);
            } else {
                textColor = Qt::lightGray;
                keyText.clear();
            }
        }

        // key rects
        QRectF shape(keyShape(i));
        shape.setHeight(shape.height() - 2 * PEN_THIN_LINE);
        QPointF pos(shape.topLeft());
        shape.setTopLeft(QPointF(0, 0));
        GraphicsKeyItem *item = new GraphicsKeyItem(keyColorType, keyText, textColor);
        mScene.addItem(item);
        item->setPos(pos);
        item->setBrush(QBrush(keyColor));
        item->setFont(keyFont);

        item->setPen(borderpen);
        mKeysGraphicsItems[i] = item;

        if (keyColorType == KC_BLACK) {
            item->setZValue(1);
        }
    }


    setSceneRect(QRectF(0, 0, KeyboardGraphicsView::KEY_WIDTH * keys, KeyboardGraphicsView::TOTAL_HEIGHT));

    for (auto *view : mAutoScaledGraphicsViews) {
        view->setSceneRect(QRectF(0, 0, KeyboardGraphicsView::KEY_WIDTH * keys, KeyboardGraphicsView::TOTAL_HEIGHT));
    }

    fitAllInView();
    updateGeometry();
}

void KeyboardGraphicsView::fitAllInView() {
    Qt::AspectRatioMode arm = Qt::KeepAspectRatioByExpanding;
    fitInView(mScene.sceneRect(), arm);

    scrollContentsBy(0, 0);
}

int KeyboardGraphicsView::getKeyAtPosition(const QPoint &pos) {
    // a click on the quality bar or the marker of a key means that key
    const QPointF scenePos(mapToScene(pos));
    if (scenePos.y() < KEY_SPACING_TO_MARKERS) {
        const int key = static_cast<int>(std::floor(scenePos.x() / KEY_WIDTH));
        return (key >= 0 && key < static_cast<int>(mKeysGraphicsItems.size())) ? key : -1;
    }

    QGraphicsRectItem *selectedItem(nullptr);

    QList<QGraphicsItem *> itemList(items(pos));
    for (QGraphicsItem *item : itemList) {
        if (item->type() == QGraphicsRectItem::Type) {
            if (!selectedItem || item->zValue() > selectedItem->zValue()) {
                // select top most rect
                selectedItem = dynamic_cast<QGraphicsRectItem*>(item);
            }
        }
    }
    if (!selectedItem) {return -1;}

    for (int8_t i = 0; i < (int8_t)(mKeysGraphicsItems.size()); i++) {
        if (mKeysGraphicsItems[i] == selectedItem) {
            return i;
        }
    }

    return -1;
}

void KeyboardGraphicsView::selectNext() {
    if (!mKeyboard) {return;}
    setFocus();
    selectKey(std::min<int>(mSelectedKey + 1, static_cast<int>(mKeysGraphicsItems.size()) - 1), STATE_NORMAL);
}

void KeyboardGraphicsView::selectPrevious() {
    if (!mKeyboard) {return;}
    setFocus();
    selectKey(std::max(0, mSelectedKey - 1), STATE_NORMAL);
}

void KeyboardGraphicsView::applyTheme() {
    if (!mKeyboard) {return;}
    const int keys = static_cast<int>(mKeysGraphicsItems.size());
    const int keyA = mKeyNumberOfA;
    mKeyNumberOfA = -1;     // forces the scene to be built again
    changeTotalNumberOfKeys(keys, keyA);
    if (mPreliminaryKey >= 0 && mPreliminaryKey < keys) {setKeyColor(mPreliminaryKey);}
    if (mSelectedKey >= 0 && mSelectedKey < keys) {setKeyColor(mSelectedKey);}
}

void KeyboardGraphicsView::showCapture(int key) {
    if (!mKeyboard || key < 0 || key >= static_cast<int>(mMarkerPixmapItems.size())) {return;}

    // Three rings spread from the dot of the key, one after the other, and
    // fade. Together they last a little under three seconds.
    const QPointF centre(key * KEY_WIDTH + KEY_WIDTH / 2.0,
                         QUALITY_BAR_HEIGHT + 3 * GLOBAL_SCALING + KEY_WIDTH / 2.0);
    QGraphicsEllipseItem *ring = mScene.addEllipse(QRectF(), QPen(Theme::good(), 2.2), Qt::NoBrush);
    ring->setZValue(10);
    ring->setAcceptedMouseButtons(Qt::NoButton);
    mCaptureRings.append(ring);

    QVariantAnimation *animation = new QVariantAnimation(this);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setDuration(900);
    animation->setLoopCount(3);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QVariantAnimation::valueChanged, this, [this, ring, centre](const QVariant &value) {
        if (!mCaptureRings.contains(ring)) {return;}    // the scene was rebuilt meanwhile
        const qreal t = value.toReal();
        const qreal radius = KEY_WIDTH * (0.45 + 0.95 * t);
        ring->setRect(centre.x() - radius, centre.y() - radius, 2 * radius, 2 * radius);
        ring->setOpacity(1.0 - t);
    });
    connect(animation, &QVariantAnimation::finished, this, [this, ring]() {
        if (mCaptureRings.removeOne(ring)) {
            mScene.removeItem(ring);
            delete ring;
        }
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void KeyboardGraphicsView::startLockPulse() {
    // The R of the locked key breathes slowly, like the light of a recorder.
    if (!mLockPulse) {
        mLockPulse = new QVariantAnimation(this);
        mLockPulse->setStartValue(0.0);
        mLockPulse->setEndValue(1.0);
        mLockPulse->setDuration(1800);
        mLockPulse->setLoopCount(-1);
        connect(mLockPulse, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            const bool locked = mSelectedKey >= 0 && mSelectedKeyState == STATE_FORCED
                    && mSelectedKey < static_cast<int>(mMarkerPixmapItems.size());
            if (!locked) {
                mLockPulse->stop();
                return;
            }
            const qreal t = value.toReal();
            mMarkerPixmapItems[mSelectedKey]->setOpacity(0.775 + 0.225 * std::cos(2 * M_PI * t));
        });
    }
    if (mLockPulse->state() != QAbstractAnimation::Running) {mLockPulse->start();}
}

void KeyboardGraphicsView::clearCaptureRings() {
    // the items belong to the scene, which deletes them when it is cleared
    mCaptureRings.clear();
}

void KeyboardGraphicsView::selectFirst() {
    if (!mKeyboard || mKeysGraphicsItems.empty()) {return;}
    setFocus();
    selectKey(0, STATE_NORMAL);
}

void KeyboardGraphicsView::selectLast() {
    if (!mKeyboard || mKeysGraphicsItems.empty()) {return;}
    setFocus();
    selectKey(static_cast<int>(mKeysGraphicsItems.size()) - 1, STATE_NORMAL);
}

void KeyboardGraphicsView::selectNextUnrecorded() {
    if (!mKeyboard) {return;}
    const int keys = static_cast<int>(mKeysGraphicsItems.size());
    // search upwards from the selection and wrap around once
    for (int step = 1; step <= keys; ++step) {
        const int key = (mSelectedKey + step + keys) % keys;
        if (!mKeyboard->at(key).isRecorded()) {
            setFocus();
            selectKey(key, STATE_NORMAL);
            return;
        }
    }
}

void KeyboardGraphicsView::selectPreviousUnrecorded() {
    if (!mKeyboard) {return;}
    const int keys = static_cast<int>(mKeysGraphicsItems.size());
    const int start = mSelectedKey < 0 ? 0 : mSelectedKey;
    for (int step = 1; step <= keys; ++step) {
        const int key = (start - step + keys) % keys;
        if (!mKeyboard->at(key).isRecorded()) {
            setFocus();
            selectKey(key, STATE_NORMAL);
            return;
        }
    }
}

void KeyboardGraphicsView::toggleForceSelected() {
    if (!mKeyboard || mSelectedKey < 0) {return;}
    setFocus();
    selectKey(mSelectedKey, mSelectedKeyState == STATE_FORCED ? STATE_NORMAL : STATE_FORCED);
}

void KeyboardGraphicsView::deselectKey(bool notifyListeners) {
    if (!mKeyboard) {return;}
    setFocus();
    selectKey(-1, STATE_NORMAL, notifyListeners);
}

QRectF KeyboardGraphicsView::getVisibleContentsRect() const {
    QPointF topLeft = mapToScene(0, 0);
    topLeft.setY(0);
    QPointF bottomRight = mapToScene(width(), height());
    bottomRight.setY(TOTAL_HEIGHT);

    return QRectF(topLeft, bottomRight);
}
