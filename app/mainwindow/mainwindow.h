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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QUrl>
#include <QToolButton>
#include <QAbstractButton>
#include <QLabel>
#include <memory>

#include <QtMidi/qmidiautoconnector.h>

#include "prerequisites.h"

#include "core/config.h"
#include "core/core.h"
#include "core/messages/messagelistener.h"
#include "core/adapters/modeselectoradapter.h"

#include "implementations/projectmanagerforqt.h"
#include "calculationprogressgroup.h"
#include "signalanalyzergroupbox.h"
#include "volumecontrolgroupbox.h"
#include "tuningindicatorgroupbox.h"
#include "versioncheck.h"
#include "progressdisplay.h"

class KeyboardGraphicsView;
class WorkflowStepButton;
class QStackedWidget;
class QVBoxLayout;
class QTextBrowser;
class HeaderBar;
class PageFrame;

namespace Ui {
class MainWindow;
}

///////////////////////////////////////////////////////////////////////////////
/// \brief The main window.
///
///////////////////////////////////////////////////////////////////////////////
class MainWindow : public QMainWindow,
        public MessageListener,
        public ModeSelectorAdapter,
        public FileChangesCallback
{
    Q_OBJECT

public:
    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Constructor.
    /// \param parent : Parent widget or nullptr.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    explicit MainWindow(QWidget *parent = nullptr);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Destructor.
    ///
    /// This will delete the ui.
    ///////////////////////////////////////////////////////////////////////////////
    virtual ~MainWindow();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Initialised the window using the given Core.
    /// \param core : Pointer to the Core.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void init(Core *core);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Starts the main window.
    ///
    /// This will initialize all label with default values.
    ///////////////////////////////////////////////////////////////////////////////
    void start();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Getter function for the core.
    /// \return mCore
    ///
    ///////////////////////////////////////////////////////////////////////////////
    Core *getCore() {return mCore;}

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Getter function for the midi auto connector
    /// \return mMidiAutoConnector
    ///
    ///////////////////////////////////////////////////////////////////////////////
    QMidiAutoConnector *getMidiAutoConnector() {return mMidiAutoConnector;}

protected:
    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Reimplementation of the close event.
    /// \param event : The QCloseEvent
    ///
    /// This will store the current geometry.
    ///////////////////////////////////////////////////////////////////////////////
    void closeEvent ( QCloseEvent * event ) override;

    /// \brief Follows the system when it switches between light and dark.
    void changeEvent(QEvent *event) override;

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Message handling.
    /// \param m : The Message
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void handleMessage(MessagePtr m) override;

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Called if changed in file are made to update the window title.
    /// \param b : Changes are made?
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void changesInFileUpdated(bool b) override final;

private:
    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Update the note name.
    /// \param key : The key index.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void updateNoteName(int key);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Update the frequency label
    /// \param key : The key index.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void updateFrequency(const Key *key);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Update the window title.
    ///
    /// The window title displays the current file name and a '*' if there are
    /// changes in the file.
    ///////////////////////////////////////////////////////////////////////////////
    void updateWindowTitle();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief This will update the positions of the labels in the volume bar.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void updateVolumeBar();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Create all actions, the menus and the keyboard shortcuts.
    ///
    /// Every shortcut belongs to an action of a menu. The shortcuts dialog and
    /// the tool tips read them from there.
    ///////////////////////////////////////////////////////////////////////////////
    void createActionsAndMenus();

    /// \brief Create the head of the window: workflow steps and main tools.
    void createHeader();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Count recorded, calculated and tuned keys and show the result.
    ///
    /// Updates the lines below the workflow steps, the status bar and the guide.
    ///////////////////////////////////////////////////////////////////////////////
    void updateProgress();

    /// \brief Update the sentence that tells the user what to do next.
    void updateGuide();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief What to do in a step, as rich text for the popover of its tab.
    /// \param mode : The mode of the step
    ///////////////////////////////////////////////////////////////////////////////
    QString guideText(OperationMode mode) const;

    /// \brief Is the microphone muted?
    bool micMuted() const;

    /// \brief Update the captions and legends above the two graphs.
    void updateGraphCaptions();

    /// \brief Update the word below the recorder symbol.
    void updateRecorderStatus();

    /// \brief Add the shortcut of an action to its tool tip.
    static void finishAction(QAction *action, const QString &description = QString());
private:
    /// Set to true if a close event was accepted
    bool mClosing = false;

    /// The icon postfix set to @2x on devices with a higher pixeldensity of the display
    /// e.g. on iPad iwth retina displays
    const QString mIconPostfix;

    /// Pointer to the Core.
    Core *mCore = nullptr;

    /// Ui of the Mainwindow.
    Ui::MainWindow *ui = nullptr;

    /// Pointer to the CalculationProgressGroup.
    CalculationProgressGroup *mCalculationProgressGroup = nullptr;

    /// Pointer to the SignalAnalyzerGroupBox
    SignalAnalyzerGroupBox *mSignalAnalyzerGroup = nullptr;

    /// Pointer to the TuningIndicatorGroupBox
    TuningIndicatorGroupBox *mTuningIndicatorGroup = nullptr;

    /// Pointer to the VolumeControlGroupBox
    VolumeControlGroupBox *mVolumeControlGroup = nullptr;

    KeyboardGraphicsView *mKeyboardGraphicsView = nullptr;

    /// Progress display on the lower right side
    ProgressDisplay *mProgressDisplay = nullptr;

    QToolBar *mFileToolBar = nullptr;

    /// Buttons of the workflow steps, one for each mode.
    /// The tabs of the three steps (no entry for the idle mode).
    QAbstractButton *mModeToolButtons[OperationMode::MODE_COUNT];

    /// The tabs of the three steps (no entry for the idle mode)
    WorkflowStepButton *mStepButtons[OperationMode::MODE_COUNT];

    /// The step shown while the core is still in its idle mode
    OperationMode mLastWorkMode = MODE_RECORDING;

    /// Set while the program itself selects a step, which should not ask to save
    bool mSuppressSavePrompt = false;

    /// \brief The step that comes next for the piano as it is: record, calculate or tune.
    OperationMode suggestedStep() const;

    /// \brief Pause and show the step that comes next for a piano that was just loaded.
    void openAtSuggestedStep();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Switch to a mode and show it in the head of the window.
    /// \param mode : The new mode
    ///////////////////////////////////////////////////////////////////////////////
    void selectMode(OperationMode mode);

    /// \brief Check the button of the current mode and uncheck all others.
    void syncModeButtons();

    /// Menu actions of the modes, kept in step with the buttons.
    QAction *mModeActions[OperationMode::MODE_COUNT];

    /// Actions shared between menus, head of the window and shortcuts
    QAction *mActionOpen = nullptr;
    QAction *mActionSave = nullptr;
    QAction *mActionEditPianoDataSheet = nullptr;
    QAction *mActionGraphs = nullptr;
    QAction *mActionOptions = nullptr;
    QAction *mActionShortcuts = nullptr;
    QAction *mActionTutorial = nullptr;
    QAction *mActionShare = nullptr;
    QAction *mActionTheme = nullptr;
    QAction *mActionPlayKey = nullptr;

    /// The microphone was muted by a playback and is to be unmuted after it
    bool mMicMutedForPlayback = false;
    int mPlaybackCount = 0;
    int mPlayingKey = -1;           ///< key that sounds right now, or -1
    int mLastSelectedKey = -1;      ///< to tell a new key from a lock of the same key

    /// \brief Play the recording of a key (rebuilt from its spectrum), muting the microphone meanwhile.
    void playKey(int key, bool explain);
    HeaderBar *mHeaderBar = nullptr;

    /// Pages below the head of the window: the tuner and the tutorial
    QStackedWidget *mPages = nullptr;
    QVBoxLayout *mWorkLayout = nullptr;
    QWidget *mTutorialPage = nullptr;
    WorkflowStepButton *mTutorialTab = nullptr;
    PageFrame *mPageFrame = nullptr;

    /// Explanations shown when the mouse rests on the titles of the graphs
    QString mTuningCurveInfo;
    QString mSpectrumInfo;

    /// What the status bar says about the state of the current step
    QString mGuideNotice;
    QString mShownNotice;
    QAction *mThemeActions[3] = {nullptr, nullptr, nullptr};
    QMenu *mMenuFile = nullptr;
    QMenu *mMenuHelp = nullptr;

    /// Permanent labels in the status bar
    QLabel *mStatusPitchLabel = nullptr;

    /// State of the recorder as shown to the user
    enum RecorderState {RS_WAITING, RS_RECORDING, RS_ANALYSING};
    RecorderState mRecorderState = RS_WAITING;

    /// Progress of the three steps
    int mNumberOfKeys = 0;
    int mRecordedKeys = 0;
    int mComputedKeys = 0;
    int mKeysInTune = 0;
    bool mCalculationRunning = false;
    int mInvalidRecordings = 0;

    /// Instance of the midi auto connector
    QMidiAutoConnector *mMidiAutoConnector = nullptr;

signals:
    void modeChanged(OperationMode mode);

public slots:
    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open the sound control.
    ///
    /// This is platform dependent and works on linux (gnome, pavucontrol),
    /// Mac OsX, Windows.
    ///////////////////////////////////////////////////////////////////////////////
    void onOpenSoundControl();
    bool isSoundControlSupported();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to reset the noise level.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onResetNoiseLevel();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Toggle the mute button.
    /// \param checked : Button state
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onToggleMicroMute(bool checked);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Toggle the mute button.
    /// \param checked : Button state
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onToggleSpeakerMute(bool checked);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot called for creating a new file.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onFileNew();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to save the current file.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onFileSave();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to save the current file as a new file.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onFileSaveAs();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open a new file.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onFileOpen();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to store the current file.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onFileShare();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to edit the current piano data sheet.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onEditPianoDataSheet();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to reset the recording.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onResetRecording();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open the options.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onOptions();

    /// \brief Slot to open the mathematical plots dialog
    void onOpenPlots();

    ///////////////////////////////////////////////////////////////////////////////
    /// \biref Slot to open the tutorial.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onTutorial();

    /// \brief Slot to show the tutorial as a page of the main window, or the tuner again.
    void onShowTutorial(bool show);

    /// \brief Slot of the Escape key: leave the tutorial or deselect the key.
    void onEscape();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open the manual.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onManual();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open the about dialog.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onAbout();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to open the log viewer.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onViewLog();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to switch to idle mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onModeIdle(bool);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot called when the microphone is muted or unmuted.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onMicMuted(bool muted);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to turn the play mode on or off.
    ///
    /// While on, every key that is selected is played from its recording,
    /// rebuilt by the synthesizer from the stored spectrum. The microphone is
    /// muted meanwhile.
    ///////////////////////////////////////////////////////////////////////////////
    void onPlayModeToggled(bool on);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to switch to recording mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onModeRecord(bool);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to switch to calculation mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onModeCalculate(bool);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to switch to tuning mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onModeTune(bool);

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to select the next mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onSelectNextMode();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to select the previous mode.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onSelectPreviousMode();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to toggle full screen of the MainWindow.
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onToggleFullscreen();

    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot to toggle between the two tuning indicator modes
    ///
    ///////////////////////////////////////////////////////////////////////////////
    void onToggleTuningIndictator();

    /// \brief Slot to open the export dialog
    void onExport();

    /// \brief Slot to switch to the next theme (system, light, dark)
    void onCycleTheme();

    /// \brief Slot called when the colours of the theme changed
    void onThemeChanged();

    /// \brief Slot to show the overview of all keyboard shortcuts
    void onShortcuts();


    ///////////////////////////////////////////////////////////////////////////////
    /// \brief Slot of the Return key.
    ///
    /// Starts or stops the calculation in the calculation mode and locks or
    /// unlocks the selected key in all other modes.
    ///////////////////////////////////////////////////////////////////////////////
    void onConfirm();

    /// \brief Slot to start or stop the calculation, switching to its mode first.
    void onToggleCalculation();


private slots:
    void onVersionUpdate(VersionInformation information);

    void onMidiInputDeviceCreated(const QMidiInput *input);
    void onMidiMessageReceived(const QMidiMessage &message);
};

#endif // MAINWINDOW_H
