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

#ifndef VOLUMECONTROLGROUPBOX_H
#define VOLUMECONTROLGROUPBOX_H

#include <QAction>
#include <QHBoxLayout>

#include "prerequisites.h"

#include "widgets/displaysizedependinggroupbox.h"
#include "volumecontrollevel.h"

///////////////////////////////////////////////////////////////////////////////
/// \brief Card showing the input level and the audio switches.
///
/// The three actions (recalibrate, mute microphone, mute speakers) are owned
/// by this card. The main window adds them to its menu, so the buttons, the
/// menu and the keyboard shortcuts always agree.
///////////////////////////////////////////////////////////////////////////////
class VolumeControlGroupBox : public DisplaySizeDependingGroupBox
{
    Q_OBJECT
public:
    VolumeControlGroupBox(QWidget *parent);

    QAction *recalibrateAction() const {return mRecalibrateAction;}

    /// \brief Add a button for a further audio action, beside Recalibrate.
    void addAudioButton(QAction *action);
    QAction *muteMicroAction() const {return mMuteMicroAction;}
    QAction *muteSpeakerAction() const {return mMuteSpeakerAction;}     ///< May be nullptr on tiny displays

private:
    VolumeControlLevel *mVolumeControlLevel = nullptr;
    QAction *mRecalibrateAction = nullptr;
    QAction *mMuteMicroAction = nullptr;
    QAction *mMuteSpeakerAction = nullptr;
    QHBoxLayout *mLeftButtonLayout = nullptr;

signals:
    void refreshInputLevels();
    void muteMicroToggled(bool);
    void muteSpeakerToggled(bool);

public slots:
    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Set the positions of the off and on thresholds.
    /// \param stopLevel : Level in [0,1] below which a recording ends
    /// \param onLevel : Level in [0,1] above which a recording starts
    ///////////////////////////////////////////////////////////////////////////////
    void updateLevels(double stopLevel, double onLevel);

private slots:
    void onRefreshClicked();
    void onMicroMuteToggled(bool);
    void onSpeakerMuteToggled(bool);
};

#endif // VOLUMECONTROLGROUPBOX_H
