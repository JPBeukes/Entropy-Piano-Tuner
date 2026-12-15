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

#include "volumecontrolgroupbox.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QToolButton>
#include <QKeySequence>

#include "displaysize.h"
#include "theme.h"

namespace {
QToolButton *createCardButton(QAction *action) {
    QToolButton *button = new QToolButton;
    button->setObjectName("cardButton");
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setIconSize(QSize(14, 14));
    button->setFocusPolicy(Qt::NoFocus);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

void describe(QAction *action, const QString &what) {
    action->setWhatsThis(what);
    action->setStatusTip(what);
    action->setToolTip(QString("%1 (%2)").arg(what, action->shortcut().toString(QKeySequence::NativeText)));
}
}  // namespace

VolumeControlGroupBox::VolumeControlGroupBox(QWidget *parent) :
    DisplaySizeDependingGroupBox(parent, new QVBoxLayout,
                                 toFlag(MODE_IDLE) | toFlag(MODE_RECORDING)
                                 | ((DisplaySizeDefines::getSingleton()->showVolumeGroupBoxInTuningMode()) ? toFlag(MODE_TUNING) : 0))
{
    setTitle(tr("Input level"));
    setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Minimum);

    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(mMainWidgetContainer->layout());
    mainLayout->setSpacing(6);

    mVolumeControlLevel = new VolumeControlLevel(this);
    mainLayout->addWidget(mVolumeControlLevel);

    // actions, shared with the menu of the main window
    mRecalibrateAction = new QAction(tr("Recalibrate"), this);
    mRecalibrateAction->setShortcut(QKeySequence(Qt::Key_R));
    Theme::setIcon(mRecalibrateAction, Theme::ICON_RECALIBRATE);
    describe(mRecalibrateAction, tr("Reset the automatic calibration of the input volume"));
    QObject::connect(mRecalibrateAction, SIGNAL(triggered(bool)), this, SLOT(onRefreshClicked()));

    mMuteMicroAction = new QAction(tr("Mute mic"), this);
    mMuteMicroAction->setCheckable(true);
    mMuteMicroAction->setShortcut(QKeySequence(Qt::Key_M));
    Theme::setIcon(mMuteMicroAction, Theme::ICON_MICROPHONE);
    describe(mMuteMicroAction, tr("Mute the input device"));
    QObject::connect(mMuteMicroAction, SIGNAL(toggled(bool)), this, SLOT(onMicroMuteToggled(bool)));

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->setMargin(0);
    buttonLayout->setSpacing(6);
    mainLayout->addLayout(buttonLayout);
    buttonLayout->addWidget(createCardButton(mRecalibrateAction));
    mLeftButtonLayout = new QHBoxLayout;
    mLeftButtonLayout->setMargin(0);
    mLeftButtonLayout->setSpacing(6);
    buttonLayout->addLayout(mLeftButtonLayout);
    buttonLayout->addStretch();
    buttonLayout->addWidget(createCardButton(mMuteMicroAction));

    if (DisplaySizeDefines::getSingleton()->showMuteOutputButton()) {
        mMuteSpeakerAction = new QAction(tr("Mute speakers"), this);
        mMuteSpeakerAction->setCheckable(true);
        mMuteSpeakerAction->setShortcut(QKeySequence(Qt::Key_S));
        Theme::setIcon(mMuteSpeakerAction, Theme::ICON_SPEAKER);
        describe(mMuteSpeakerAction, tr("Mute the speaker or headphone"));
        QObject::connect(mMuteSpeakerAction, SIGNAL(toggled(bool)), this, SLOT(onSpeakerMuteToggled(bool)));
        buttonLayout->addWidget(createCardButton(mMuteSpeakerAction));
    }

    // some rudementary values
    updateLevels(0.1, 0.5);

    this->setWhatsThis(tr("This widgets provides settings and information about the input level of the input device."));
}

void VolumeControlGroupBox::addAudioButton(QAction *action) {
    QToolButton *button = createCardButton(action);
    // "tone" picks the colour of the checked button in the style sheet
    if (action->property("tone").isValid()) {button->setProperty("tone", action->property("tone"));}
    mLeftButtonLayout->addWidget(button);
}

void VolumeControlGroupBox::updateLevels(double stopLevel, double onLevel) {
    mVolumeControlLevel->setThresholds(stopLevel, onLevel);
}

void VolumeControlGroupBox::onRefreshClicked() {
    emit refreshInputLevels();
}

void VolumeControlGroupBox::onMicroMuteToggled(bool b) {
    mMuteMicroAction->setIconText(b ? tr("Mic muted") : tr("Mute mic"));
    emit muteMicroToggled(b);
    if (b) {
        mVolumeControlLevel->setValue(0);
    }
}

void VolumeControlGroupBox::onSpeakerMuteToggled(bool b) {
    mMuteSpeakerAction->setIconText(b ? tr("Speakers muted") : tr("Mute speakers"));
    emit muteSpeakerToggled(b);
}
