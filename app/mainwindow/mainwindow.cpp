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

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "../core/messages/message.h"
#include "../core/messages/messagehandler.h"
#include "../core/messages/messagemodechanged.h"
#include "../core/messages/messageprojectfile.h"
#include "../core/messages/messagekeyselectionchanged.h"
#include "../core/messages/messagerecorderenergychanged.h"
#include "../core/messages/messagefinalkey.h"
#include "../core/messages/messagecaluclationprogress.h"
#include "../core/messages/messagenewfftcalculated.h"
#include "../core/messages/messagesignalanalysis.h"
#include "../core/audio/player/soundgenerator.h"
#include "../core/audio/player/synthesizer.h"
#include <QTimer>
#include "../core/system/version.h"
#include "../core/system/serverinfo.h"
#include <QDebug>
#include <QCloseEvent>
#include <QMessageBox>
#include <QFileDialog>
#include <QToolButton>
#include <QStatusBar>
#include <QButtonGroup>
#include <QWhatsThis>
#include <QShortcut>
#include <QGuiApplication>
#include <QScreen>
#include <QCheckBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QTextEdit>
#include <QTextBrowser>
#include <QResource>
#include <QDialogButtonBox>
#include <QScroller>
#ifndef QT_NO_PROCESS
#include <QProcess>
#endif

#include <QActionGroup>
#include <QHBoxLayout>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QPushButton>
#include <QFrame>
#include <QPainter>
#include <QMenu>
#include <QMenuBar>
#include <QLabel>
#include <cmath>

#include "dialogs/aboutdialog.h"
#include "dialogs/shortcutsdialog.h"
#include "keyboard/keyboardgraphicsview.h"
#include "workflowstepbutton.h"
#include "headerwidgets.h"
#include "widgets/hoverpopover.h"
#include "theme.h"
#include "dialogs/autoclosingmessagebox.h"
#include "dialogs/donotshowagainmessagebox.h"
#include "dialogs/editpianosheet/editpianosheetdialog.h"
#include "dialogs/log/logviewer.h"
#include "dialogs/plotsdialog/plotsdialog.h"
#include "implementations/settingsforqt.h"
#include "options/optionsdialog.h"

#include "qtconfig.h"
#include "displaysize.h"

const int MAX_NUMBER_OF_INVALID_RECORDINGS_BEFORE_USER_INFORMATION = 3;

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    mIconPostfix((QApplication::primaryScreen()->devicePixelRatio() > 1.5) ? "@2x" : ""),
    mCore(nullptr),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    // Below the head of the window there are two pages: the tuner itself
    // (cards, graphs and keyboard) and the tutorial.
    // They stand on a page in front of the band that carries the title bar
    // and the tools.
    setProperty("eptBandTitleBar", true);
    ui->verticalLayout->setContentsMargins(0, 0, 0, 0);
    ui->verticalLayout->setSpacing(0);
    ui->guideBar->setVisible(false);    // its texts moved into the popovers of the step tabs

    mPageFrame = new PageFrame(this);
    QVBoxLayout *pageLayout = new QVBoxLayout(mPageFrame);
    pageLayout->setContentsMargins(16, 14, 16, 10);
    mPages = new QStackedWidget(mPageFrame);
    pageLayout->addWidget(mPages);
    QWidget *workPage = new QWidget;
    mWorkLayout = new QVBoxLayout(workPage);
    mWorkLayout->setContentsMargins(0, 0, 0, 0);
    mWorkLayout->setSpacing(10);
    ui->verticalLayout->removeItem(ui->controlLayout);
    ui->controlLayout->setSpacing(10);
    mWorkLayout->addLayout(ui->controlLayout);
    mWorkLayout->addWidget(ui->graphSplitter);
    mPages->addWidget(workPage);
    ui->verticalLayout->addWidget(mPageFrame);
    ui->graphSplitter->setSizes(QList<int>() << 300 << 200);
    ui->tuningCurveLayout->setSpacing(6);
    ui->spectrumLayout->setSpacing(6);
    for (QLabel *caption : {ui->tuningCurveCaption, ui->spectrumCaption}) {
        caption->setCursor(Qt::WhatsThisCursor);
        caption->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    }
    auto paragraph = [](const QString &text) {
        return QString("<p style=\"margin:0; line-height:135%;\">%1</p>").arg(text);
    };
    HoverPopover::attach(ui->tuningCurveCaption, [this, paragraph]() {return paragraph(mTuningCurveInfo);}, 280);
    HoverPopover::attach(ui->spectrumCaption, [this, paragraph]() {return paragraph(mSpectrumInfo);}, 280);

    // this is in mm
    qreal maxDisplaySize = std::max(QGuiApplication::primaryScreen()->physicalSize().width(),
                                    QGuiApplication::primaryScreen()->physicalSize().height());
    new DisplaySizeDefines(maxDisplaySize * 0.0393701, fontMetrics().height());  // convert mm to inch
    // switch for testing a display size
    // new DisplaySizeDefines(DS_XSMALL);

    mVolumeControlGroup = new VolumeControlGroupBox(this);
    ui->controlLayout->addWidget(mVolumeControlGroup, 3);
    QObject::connect(this, SIGNAL(modeChanged(OperationMode)), mVolumeControlGroup, SLOT(onModeChanged(OperationMode)));
    QObject::connect(mVolumeControlGroup, SIGNAL(refreshInputLevels()), this, SLOT(onResetNoiseLevel()));
    QObject::connect(mVolumeControlGroup, SIGNAL(muteMicroToggled(bool)), this, SLOT(onToggleMicroMute(bool)));
    QObject::connect(mVolumeControlGroup, SIGNAL(muteSpeakerToggled(bool)), this, SLOT(onToggleSpeakerMute(bool)));

    mSignalAnalyzerGroup = new SignalAnalyzerGroupBox(this);
    ui->controlLayout->addWidget(mSignalAnalyzerGroup, 0);      // as wide as its contents
    QObject::connect(this, SIGNAL(modeChanged(OperationMode)), mSignalAnalyzerGroup, SLOT(onModeChanged(OperationMode)));

    mTuningIndicatorGroup = new TuningIndicatorGroupBox(this);
    ui->controlLayout->addWidget(mTuningIndicatorGroup, 2);
    QObject::connect(this, SIGNAL(modeChanged(OperationMode)), mTuningIndicatorGroup, SLOT(onModeChanged(OperationMode)));
    mTuningIndicatorGroup->setVisible(false);   // only visible while tuning

    mKeyboardGraphicsView = new KeyboardGraphicsView(this);
    mWorkLayout->addWidget(mKeyboardGraphicsView);

    for (int i = 0; i < MODE_COUNT; ++i) {
        mModeToolButtons[i] = nullptr;
        mStepButtons[i] = nullptr;
        mModeActions[i] = nullptr;
    }

    // head of the window, then the menus (which also list the actions of the head)
    mHeaderBar = new HeaderBar(this);
    ui->topLayout->insertWidget(0, mHeaderBar);
    createHeader();
    createActionsAndMenus();

#if __APPLE__
#   if defined(TARGET_IPHONE_SIMULATOR) || defined(TARGET_OS_IPHONE)
    ui->menuBar->setVisible(false);
#   endif
#endif

#ifdef __ANDROID__
    // show share button on android
    mActionShare->setVisible(true);
#endif  // __ANDROID__

    ui->fourierSpectrumGraphics->setKeyboard(mKeyboardGraphicsView);
    ui->tuningCurveGraphicsView->setKeyboard(mKeyboardGraphicsView);

    // header, guide and cards keep their height, graphs and keyboard share the rest
    ui->verticalLayout->setStretch(0, 0);
    ui->verticalLayout->setStretch(1, 1);
    mWorkLayout->setStretch(0, 0);
    mWorkLayout->setStretch(1, 1);
    mWorkLayout->setStretch(2, 0);    // the keyboard takes the height that fits its width

    // permanent information on the right of the status bar
    mStatusPitchLabel = new QLabel;
    mStatusPitchLabel->setToolTip(tr("Concert pitch of this piano. Change it in the piano data sheet."));
    statusBar()->addPermanentWidget(mStatusPitchLabel);
    QLabel *shortcutHint = new QLabel(tr("Press %1 for all shortcuts").arg("?"));
    statusBar()->addPermanentWidget(shortcutHint);

    mProgressDisplay = new ProgressDisplay(this);

    updateGraphCaptions();
    updateRecorderStatus();
    updateGuide();

#if CONFIG_DIALOG_SIZE == 1
    // reset old settings (windows size/position and splitter)
    QSettings settings;
    restoreGeometry(settings.value("geometry/mainwindow").toByteArray());
    restoreState(settings.value("windowState/mainwindow").toByteArray());
    QList<int> sizes;
    for (QVariant v : settings.value("splitterSizes/graphSplitter").toList()) {
        sizes.push_back(v.toInt());
    }
    if (sizes.size() > 0) {
        ui->graphSplitter->setSizes(sizes);
    }
    show();
#else
    SHOW_DIALOG(this);
#endif  // CONFIG_DIALOG_SIZE
}

//-----------------------------------------------------------------------------
//                          Head of the main window
//-----------------------------------------------------------------------------

void MainWindow::createHeader() {
    QHBoxLayout *layout = mHeaderBar->layout();
    layout->addStretch(1);      // the tools are put in front of it by createActionsAndMenus

    // The tutorial is a page like the steps, so it is a tab like theirs.
    mTutorialTab = new WorkflowStepButton("?", tr("Tutorial"), "F1", this);
    mTutorialTab->setSubtitle(tr("Getting started"));
    mTutorialTab->setToolTip(tr("Read how to tune a piano with this program (F1)"));
    layout->addWidget(mTutorialTab);
    layout->addSpacing(12);
    connect(mTutorialTab, &QAbstractButton::clicked, this, [this]() {
        mActionTutorial->setChecked(true);
        syncModeButtons();      // a click on the selected tab must not unselect it
    });

    auto addStep = [this, layout](OperationMode mode, const QString &badge, const QString &title,
                                  const QString &key, const QString &what) {
        if (mode != MODE_RECORDING) {
            layout->addWidget(new StepArrow(this));
        }
        WorkflowStepButton *b = new WorkflowStepButton(badge, title, key, this);
        b->setWhatsThis(what);
        layout->addWidget(b);
        // The state of the tabs follows the mode (see syncModeButtons), a click only asks for it.
        connect(b, &QAbstractButton::clicked, this, [this, mode]() {selectMode(mode);});
        // what to do in this step, told when the mouse rests on its tab
        HoverPopover::attach(b, [this, mode, title, key]() {
            return QString("<p style=\"margin:0 0 4px 0;\"><b>%1</b></p>"
                           "<p style=\"margin:0 0 6px 0; line-height:135%;\">%2</p>").arg(title, guideText(mode))
                   + QString("<p style=\"margin:0; color:%1;\">%2</p>")
                     .arg(Theme::textMuted().name(), tr("Shortcut: %1").arg(key));
        }, 300, true);
        mModeToolButtons[mode] = b;
        mStepButtons[mode] = b;
    };

    // the tabs stand on the right, in the order of the work
    addStep(MODE_RECORDING, "1", tr("Record"), "1", tr("Step 1: record every key of the piano once"));
    addStep(MODE_CALCULATION, "2", tr("Calculate"), "2", tr("Step 2: calculate the tuning curve from the recordings"));
    addStep(MODE_TUNING, "3", tr("Tune"), "3", tr("Step 3: tune the strings to the calculated pitches"));

    syncModeButtons();
}

void MainWindow::selectMode(OperationMode mode) {
    if (mActionTutorial && mActionTutorial->isChecked()) {
        mActionTutorial->setChecked(false);     // a click on a tab leads back to the tuner
    }
    setMode(mode);
    syncModeButtons();
}

void MainWindow::syncModeButtons() {
    // One of the three tabs is always selected. The core starts in its idle
    // mode, which has no tab: the tab of the last step stands in for it.
    // While the tutorial is on the page, the page belongs to its tab instead.
    const OperationMode shown = (mCurrentMode == MODE_IDLE) ? mLastWorkMode : mCurrentMode;
    const bool tutorial = mActionTutorial && mActionTutorial->isChecked();
    for (int i = 0; i < MODE_COUNT; ++i) {
        if (mModeToolButtons[i]) {mModeToolButtons[i]->setChecked(i == shown && !tutorial);}
        if (mModeActions[i]) {mModeActions[i]->setChecked(i == shown);}
    }
    if (mTutorialTab) {mTutorialTab->setChecked(tutorial);}
}

void MainWindow::onMicMuted(bool muted) {
    mSignalAnalyzerGroup->setPaused(muted);
    updateRecorderStatus();
    updateGuide();
}

bool MainWindow::micMuted() const {
    return mVolumeControlGroup && mVolumeControlGroup->muteMicroAction()->isChecked();
}

OperationMode MainWindow::suggestedStep() const {
    if (mNumberOfKeys <= 0 || mRecordedKeys < mNumberOfKeys) {return MODE_RECORDING;}
    if (mComputedKeys < mNumberOfKeys) {return MODE_CALCULATION;}
    return MODE_TUNING;
}

void MainWindow::openAtSuggestedStep() {
    // A piano that was just opened or created starts paused at the step that
    // comes next, so that noise in the room can not change its recordings.
    updateProgress();
    mSuppressSavePrompt = true;
    mVolumeControlGroup->muteMicroAction()->setChecked(true);
    selectMode(suggestedStep());
}

//-----------------------------------------------------------------------------
//                     Actions, menus and keyboard shortcuts
//-----------------------------------------------------------------------------

void MainWindow::finishAction(QAction *action, const QString &description) {
    QString tip = description.isEmpty() ? action->text().remove('&') : description;
    action->setStatusTip(tip);
    if (!action->shortcut().isEmpty()) {
        tip += QString(" (%1)").arg(action->shortcut().toString(QKeySequence::NativeText));
    }
    action->setToolTip(tip);
}

void MainWindow::createActionsAndMenus() {
    // helper function to get default icon from system or from local icon theme
    auto iconFromTheme = [](const QString &s)  {return QIcon::fromTheme(s, QIcon(":/media/icons/" + s + ".png"));};
    Q_UNUSED(iconFromTheme);

    auto add = [this](QMenu *menu, const QString &text, const QList<QKeySequence> &shortcuts,
                      const QObject *receiver, const char *slot, const QString &description = QString()) {
        QAction *action = new QAction(text, this);
        action->setShortcuts(shortcuts);
        if (receiver && slot) {
            connect(action, SIGNAL(triggered(bool)), receiver, slot);
        }
        finishAction(action, description);
        menu->addAction(action);
        return action;
    };
    auto keys = [](const QKeySequence &a, const QKeySequence &b = QKeySequence(), const QKeySequence &c = QKeySequence()) {
        QList<QKeySequence> list;
        for (const QKeySequence &k : {a, b, c}) {
            if (!k.isEmpty() && !list.contains(k)) {list.append(k);}
        }
        return list;
    };
    const QList<QKeySequence> none;

    // ------------------------------- File -------------------------------
    QMenu *menuFile = mMenuFile = ui->menuBar->addMenu(tr("&File"));
    QAction *actionNew = add(menuFile, tr("&New"), keys(QKeySequence::New), this, SLOT(onFileNew()),
                             tr("Start with a new, empty piano"));
    mActionOpen = add(menuFile, tr("&Open"), keys(QKeySequence::Open), this, SLOT(onFileOpen()),
                      tr("Open a piano file"));
    menuFile->addSeparator();
    mActionSave = add(menuFile, tr("&Save"), keys(QKeySequence::Save), this, SLOT(onFileSave()),
                      tr("Save the recordings and the tuning of this piano"));
    QAction *actionSaveAs = add(menuFile, tr("Save &As"), keys(QKeySequence::SaveAs), this, SLOT(onFileSaveAs()));
#ifdef Q_OS_DESKTOP
    menuFile->addSeparator();
    add(menuFile, tr("Export"), keys(QKeySequence(Qt::CTRL | Qt::Key_E)), this, SLOT(onExport()),
        tr("Export the data of this piano to another file format"));
#endif
    menuFile->addSeparator();
    mActionShare = add(menuFile, tr("Share"), none, this, SLOT(onFileShare()));
    mActionShare->setVisible(false);
    QAction *actionExit = add(menuFile, tr("E&xit"), keys(QKeySequence::Quit), this, SLOT(close()));

    // ----------------------------- Workflow -----------------------------
    QMenu *menuWorkflow = ui->menuBar->addMenu(tr("&Workflow"));
    struct ModeEntry {OperationMode mode; QString text; Qt::Key key;};
    const QList<ModeEntry> modeEntries = {
        {MODE_RECORDING, tr("Step 1: Record"), Qt::Key_1},
        {MODE_CALCULATION, tr("Step 2: Calculate"), Qt::Key_2},
        {MODE_TUNING, tr("Step 3: Tune"), Qt::Key_3},
    };
    for (const ModeEntry &entry : modeEntries) {
        QAction *action = add(menuWorkflow, entry.text, keys(QKeySequence(entry.key)), nullptr, nullptr,
                              mModeToolButtons[entry.mode]->whatsThis());
        action->setCheckable(true);
        const OperationMode mode = entry.mode;
        connect(action, &QAction::triggered, this, [this, mode]() {selectMode(mode);});
        mModeActions[entry.mode] = action;
    }
    syncModeButtons();
    menuWorkflow->addSeparator();
    add(menuWorkflow, tr("Next step"), keys(QKeySequence(Qt::Key_Tab)), this, SLOT(onSelectNextMode()));
    add(menuWorkflow, tr("Previous step"), keys(QKeySequence(Qt::SHIFT | Qt::Key_Tab)), this, SLOT(onSelectPreviousMode()));
    menuWorkflow->addSeparator();
    add(menuWorkflow, tr("Start or stop the calculation"), keys(QKeySequence(Qt::CTRL | Qt::Key_Return)),
        this, SLOT(onToggleCalculation()),
        tr("Switch to step 2 and start the calculation of the tuning curve, or stop a running one"));

    // -------------------------------- Key --------------------------------
    QMenu *menuKey = ui->menuBar->addMenu(tr("&Key"));
    add(menuKey, tr("Previous key"), keys(QKeySequence(Qt::Key_Left)), mKeyboardGraphicsView, SLOT(selectPrevious()));
    add(menuKey, tr("Next key"), keys(QKeySequence(Qt::Key_Right)), mKeyboardGraphicsView, SLOT(selectNext()));
    add(menuKey, tr("Lowest key"), keys(QKeySequence(Qt::Key_Home)), mKeyboardGraphicsView, SLOT(selectFirst()));
    add(menuKey, tr("Highest key"), keys(QKeySequence(Qt::Key_End)), mKeyboardGraphicsView, SLOT(selectLast()));
    menuKey->addSeparator();
    add(menuKey, tr("Next key that is not recorded"), keys(QKeySequence(Qt::Key_N)),
        mKeyboardGraphicsView, SLOT(selectNextUnrecorded()));
    add(menuKey, tr("Previous key that is not recorded"), keys(QKeySequence(Qt::SHIFT | Qt::Key_N)),
        mKeyboardGraphicsView, SLOT(selectPreviousUnrecorded()));
    menuKey->addSeparator();
    add(menuKey, tr("Lock or unlock the selected key"), keys(QKeySequence(Qt::Key_Return), QKeySequence(Qt::Key_Enter)),
        this, SLOT(onConfirm()),
        tr("Lock the selected key so that only this key is recorded. In step 2 the Return key starts the calculation."));
    mActionPlayKey = add(menuKey, tr("Play keys as they are selected"), keys(QKeySequence(Qt::Key_P)),
                         nullptr, nullptr,
                         tr("While on, every key you click or reach with the arrow keys is played from its recording. "
                            "The sound is rebuilt from the stored spectrum."));
    mActionPlayKey->setCheckable(true);
    mActionPlayKey->setProperty("tone", "good");
    connect(mActionPlayKey, SIGNAL(toggled(bool)), this, SLOT(onPlayModeToggled(bool)));
    mActionPlayKey->setIconText(tr("Play keys"));
    Theme::setIcon(mActionPlayKey, Theme::ICON_PLAY);
    mActionPlayKey->setIconVisibleInMenu(false);
    mVolumeControlGroup->addAudioButton(mActionPlayKey);
    add(menuKey, tr("Deselect"), keys(QKeySequence(Qt::Key_Escape)), this, SLOT(onEscape()),
        tr("Deselect the key, or leave the tutorial"));

    // -------------------------------- View --------------------------------
    QMenu *menuView = ui->menuBar->addMenu(tr("&View"));
    add(menuView, tr("Switch tuning indicator"), keys(QKeySequence(Qt::Key_Space)),
        this, SLOT(onToggleTuningIndictator()));
    mActionGraphs = add(menuView, tr("Graphs"), keys(QKeySequence(Qt::CTRL | Qt::Key_G)), this, SLOT(onOpenPlots()),
                        tr("Show inharmonicity, recorded and calculated pitches as graphs"));
    menuView->addSeparator();
    QAction *actionSwitchTheme = mActionTheme = add(menuView, tr("Switch theme"), keys(QKeySequence(Qt::Key_T)), this, SLOT(onCycleTheme()),
                                     tr("Switch between the appearance of the system, light and dark"));
    Theme::setIcon(actionSwitchTheme, Theme::ICON_THEME);
    QMenu *menuTheme = menuView->addMenu(tr("Theme"));
    QActionGroup *themeGroup = new QActionGroup(this);
    for (Theme::Mode mode : {Theme::MODE_SYSTEM, Theme::MODE_LIGHT, Theme::MODE_DARK}) {
        QAction *action = menuTheme->addAction(Theme::modeName(mode));
        action->setCheckable(true);
        action->setChecked(Theme::mode() == mode);
        themeGroup->addAction(action);
        connect(action, &QAction::triggered, this, [mode]() {Theme::setMode(mode);});
        mThemeActions[mode] = action;
    }
    add(menuView, tr("Full screen"), keys(QKeySequence(Qt::Key_F), QKeySequence(Qt::Key_F11), QKeySequence::FullScreen),
        this, SLOT(onToggleFullscreen()));

    // -------------------------------- Audio --------------------------------
    QMenu *menuAudio = ui->menuBar->addMenu(tr("&Audio"));
    menuAudio->addAction(mVolumeControlGroup->muteMicroAction());
    connect(mVolumeControlGroup->muteMicroAction(), SIGNAL(toggled(bool)), this, SLOT(onMicMuted(bool)));
    if (mVolumeControlGroup->muteSpeakerAction()) {
        menuAudio->addAction(mVolumeControlGroup->muteSpeakerAction());
    }
    menuAudio->addSeparator();
    menuAudio->addAction(mVolumeControlGroup->recalibrateAction());

    // -------------------------------- Tools --------------------------------
    QMenu *menuTools = ui->menuBar->addMenu(tr("&Tools"));
    mActionEditPianoDataSheet = add(menuTools, tr("&Edit piano data sheet"), keys(QKeySequence(Qt::Key_F9), QKeySequence(Qt::CTRL | Qt::Key_I)),
                                    this, SLOT(onEditPianoDataSheet()),
                                    tr("Name, concert pitch and number of keys of this piano"));
    mActionEditPianoDataSheet->setIconText(tr("Piano data"));
    QAction *actionClear = add(menuTools, tr("&Clear pitch markers"), keys(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Backspace)),
                               this, SLOT(onResetRecording()),
                               tr("Forget the tuned pitches of all keys"));
    menuTools->addSeparator();
    mActionOptions = add(menuTools, tr("&Options"), keys(QKeySequence::Preferences), this, SLOT(onOptions()),
                         tr("Audio devices, MIDI, language and tuning settings"));

    // -------------------------------- Help --------------------------------
    QMenu *menuHelp = mMenuHelp = ui->menuBar->addMenu(tr("&Help"));
    mActionTutorial = add(menuHelp, tr("Tutorial"), keys(QKeySequence::HelpContents), nullptr, nullptr,
                          tr("Read how to tune a piano with this program. Press again to go back to the tuner."));
    mActionTutorial->setCheckable(true);
    connect(mActionTutorial, SIGNAL(toggled(bool)), this, SLOT(onShowTutorial(bool)));
    QAction *actionManual = add(menuHelp, tr("Manual"), none, this, SLOT(onManual()));
    mActionShortcuts = add(menuHelp, tr("Keyboard shortcuts"), keys(QKeySequence(Qt::Key_Question), QKeySequence(Qt::CTRL | Qt::Key_Slash)),
                           this, SLOT(onShortcuts()), tr("Show all keyboard shortcuts"));
    mActionShortcuts->setIconText(tr("Shortcuts"));
    menuHelp->addSeparator();
    QAction *actionAbout = add(menuHelp, tr("About"), none, this, SLOT(onAbout()));
    QAction *actionViewLog = add(menuHelp, tr("View log"), keys(QKeySequence(Qt::CTRL | Qt::Key_L)), this, SLOT(onViewLog()));

#if EPT_WHATS_THIS_ENABLED
    menuHelp->addSeparator();
    QAction *whatsThisAction = QWhatsThis::createAction(this);
    whatsThisAction->setIcon(QIcon());
    menuHelp->addAction(whatsThisAction);
#endif  // EPT_WHATS_THIS_ENABLED

    // main menu icons
#if CONFIG_MENU_ICONS
    actionNew->setIcon(iconFromTheme("document-new"));
    mActionOpen->setIcon(iconFromTheme("document-open"));
    mActionSave->setIcon(iconFromTheme("document-save"));
    actionSaveAs->setIcon(iconFromTheme("document-save-as"));
    actionExit->setIcon(iconFromTheme("application-exit"));
    mActionEditPianoDataSheet->setIcon(iconFromTheme("edit-piano-sheet"));
    actionClear->setIcon(iconFromTheme("edit-clear"));
    mActionOptions->setIcon(iconFromTheme("preferences-system"));
    mActionTutorial->setIcon(iconFromTheme("help-contents"));
    actionViewLog->setIcon(iconFromTheme("accessories-text-editor"));
    actionAbout->setIcon(iconFromTheme("help-about"));
#else
    Q_UNUSED(actionNew); Q_UNUSED(actionSaveAs); Q_UNUSED(actionExit);
    Q_UNUSED(actionClear); Q_UNUSED(actionViewLog); Q_UNUSED(actionAbout);
#endif
    Q_UNUSED(actionManual);

    // Shortcuts must also work while the menu bar is hidden or not in use.
    for (QAction *menuAction : ui->menuBar->actions()) {
        if (menuAction->menu()) {
            addActions(menuAction->menu()->actions());
        }
    }

    Theme::setIcon(mActionOpen, Theme::ICON_OPEN);
    Theme::setIcon(mActionSave, Theme::ICON_SAVE);
    Theme::setIcon(mActionEditPianoDataSheet, Theme::ICON_PIANO_DATA);
    Theme::setIcon(mActionGraphs, Theme::ICON_GRAPHS);
    Theme::setIcon(mActionOptions, Theme::ICON_OPTIONS);
    Theme::setIcon(mActionTutorial, Theme::ICON_TUTORIAL);
    Theme::setIcon(mActionShortcuts, Theme::ICON_SHORTCUTS);
    // native menus look cleaner without the symbols
    for (QAction *action : {mActionOpen, mActionSave, mActionEditPianoDataSheet, mActionGraphs,
                            mActionOptions, mActionTutorial, mActionShortcuts, mActionTheme}) {
        action->setIconVisibleInMenu(false);
    }

    // The tools in the head, as plain buttons on the left. The tutorial is
    // not among them: it is a page, so it has a tab beside the steps.
    mActionTheme->setIconText(tr("Theme"));
    QHBoxLayout *headerLayout = mHeaderBar->layout();
    int position = 0;
    for (QAction *action : {mActionOpen, mActionSave, mActionTheme, mActionEditPianoDataSheet,
                            mActionGraphs, mActionOptions, mActionShortcuts}) {
        headerLayout->insertWidget(position++, new HeaderToolButton(action, HeaderToolButton::PLAIN, this));
    }

    connect(Theme::Notifier::instance(), SIGNAL(changed()), this, SLOT(onThemeChanged()));
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) {Theme::followSystem();}
    });
    onThemeChanged();
}

void MainWindow::onCycleTheme() {
    Theme::cycleMode();
    statusBar()->showMessage(tr("Theme: %1").arg(Theme::modeName(Theme::mode())), 4000);
}

void MainWindow::onThemeChanged() {
    for (int mode = 0; mode < 3; ++mode) {
        if (mThemeActions[mode]) {mThemeActions[mode]->setChecked(Theme::mode() == mode);}
    }
    // the symbol shows the choice: half circle for the system, sun for light, moon for dark
    Theme::setIcon(mActionTheme, Theme::mode() == Theme::MODE_LIGHT ? Theme::ICON_THEME_LIGHT
                               : (Theme::mode() == Theme::MODE_DARK ? Theme::ICON_THEME_DARK : Theme::ICON_THEME));
    mActionTheme->setIconVisibleInMenu(false);
    mActionTheme->setToolTip(tr("Theme: %1. Press T to switch between the appearance of the system, light and dark.")
                             .arg(Theme::modeName(Theme::mode())));
    updateGraphCaptions();
    updateGuide();
    if (mTutorialPage) {
        // the page is built again in the new colours when it is opened next
        const bool open = mActionTutorial->isChecked();
        mActionTutorial->setChecked(false);
        mPages->removeWidget(mTutorialPage);
        mTutorialPage->deleteLater();
        mTutorialPage = nullptr;
        if (open) {mActionTutorial->setChecked(true);}
    }
}

void MainWindow::changeEvent(QEvent *event) {
    // the system switched between its light and dark appearance
    if (event->type() == QEvent::ThemeChange) {
        Theme::followSystem();
    }
    QMainWindow::changeEvent(event);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::init(Core *core) {
    EptAssert(core, "Core is required");
    mCore = core;

    LogV("Creating QMidiAutoConnector");
    mMidiAutoConnector = new QMidiAutoConnector(this);
    connect(mMidiAutoConnector, &QMidiAutoConnector::inputDeviceCreated, this, &MainWindow::onMidiInputDeviceCreated);

    qDebug() << "Display size: " << QGuiApplication::primaryScreen()->physicalSize();

    mCore->getProjectManager()->setCallback(this);

    // hide some elements
    if (DisplaySizeDefines::getSingleton()->getGraphDisplayMode() == GDM_ONE_VISIBLE) {
        ui->spectrumPanel->setVisible(false);          // only visible during recording

        // hide status bar
        statusBar()->setHidden(true);
    }

    ui->controlLayout->addWidget(mCalculationProgressGroup = new CalculationProgressGroup(mCore, this));
    mCalculationProgressGroup->setVisible(false);  // not visible in idle mode
}

void MainWindow::start() {
    updateVolumeBar();

    // init the project manager (load startup file)
    mCore->getProjectManager()->init(mCore);

    // add progress display as listener of the WaveformGenerator
    if (mCore->getSoundGenerator()) {
        mCore->getSoundGenerator()->getSynthesizer().getWaveformGenerator().addListener(mProgressDisplay);
    }

    updateWindowTitle();

    // check for updates
    VersionCheck *versionChecker = new VersionCheck(this);
    QObject::connect(versionChecker, SIGNAL(updateAvailable(VersionInformation)), this, SLOT(onVersionUpdate(VersionInformation)));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (mCore->getProjectManager()->onQuit()) {
        mClosing = true;
#if CONFIG_DIALOG_SIZE == 1
        QSettings settings;
        settings.setValue("geometry/mainwindow", saveGeometry());
        settings.setValue("windowState/mainwindow", saveState());
        QVariantList sizes;
        for (int s : ui->graphSplitter->sizes()) {
            sizes.push_back(QVariant(s));
        }
        settings.setValue("splitterSizes/graphSplitter", sizes);
#endif

        event->accept();
        QMainWindow::closeEvent(event);
    } else {
        event->ignore();
    }
}

void MainWindow::handleMessage(MessagePtr m) {
    switch (m->getType()) {
    case Message::MSG_PROJECT_FILE: {
        auto mpf(std::static_pointer_cast<MessageProjectFile>(m));
        switch (mpf->getFileMessageType()) {
        case MessageProjectFile::FILE_CREATED:
            statusBar()->showMessage(tr("File created"));
            openAtSuggestedStep();
            break;
        case MessageProjectFile::FILE_EDITED:
            statusBar()->showMessage(tr("File edited"));
            break;
        case MessageProjectFile::FILE_OPENED:
            statusBar()->showMessage(tr("File opened"));
            openAtSuggestedStep();
            break;
        case MessageProjectFile::FILE_SAVED:
            statusBar()->showMessage(tr("File saved"));
            break;
        default:
            LogW("MessagePojectFile::Type Not implemented");
            break;
        }
        updateProgress();

        break;
    }
    case Message::MSG_MODE_CHANGED: {
        auto mmc(std::static_pointer_cast<MessageModeChanged>(m));

        // show the mode in the tabs, the pause button and the menu
        if (mmc->getMode() != MODE_IDLE) {mLastWorkMode = mmc->getMode();}
        syncModeButtons();
        mRecorderState = RS_WAITING;
        mInvalidRecordings = 0;
        updateRecorderStatus();
        updateGraphCaptions();
        updateProgress();

        emit modeChanged(mmc->getMode());

        // hide all groups first and enable if required
        if (mCalculationProgressGroup) {
            mCalculationProgressGroup->setVisible(false);
        }

        // ask user if he wants to save (not for the step chosen by the program after opening a file)
        const bool suppressSavePrompt = mSuppressSavePrompt;
        mSuppressSavePrompt = false;
        if (!suppressSavePrompt && mCore && mCore->getProjectManager()->hasChangesInFile()) {
            if (DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::MODE_CHANGE_SAVE, this) == QMessageBox::Yes) {
                // save
                if (mCore->getProjectManager()->onSaveFile() == ProjectManagerAdapter::R_CANCELED) {
                    // if the user cancels the dialog, reset the save state of the dialog
                    SettingsForQt::getSingleton().setDoNotShowAgainMessageBox(DoNotShowAgainMessageBox::MODE_CHANGE_SAVE, false, -1);
                }
            }
        }

        // display
        if (mmc->getMode() == MODE_CALCULATION) {
            // hide first for correct sizing
            mCalculationProgressGroup->setVisible(true);
            if (DisplaySizeDefines::getSingleton()->getGraphDisplayMode() == GDM_ONE_VISIBLE) {
                ui->spectrumPanel->setVisible(false);
            }
        } else {
            // hide first for correct sizing
            if (DisplaySizeDefines::getSingleton()->getGraphDisplayMode() != GDM_ONE_VISIBLE) {
                ui->spectrumPanel->setVisible(true);
            }
        }

        if (mmc->getMode() == MODE_TUNING) {

            // perform a small check if tuning is possible
            int missingKeyRecordings = 0;
            int missingComputedFrequencies = 0;

            for (const Key &key : mCore->getPianoManager()->getPiano().getKeyboard().getKeys()) {
                if (!key.isRecorded()) {
                    missingKeyRecordings++;
                }
                if (key.getComputedFrequency() <= 0) {
                    missingComputedFrequencies++;
                }
            }

            // print the result of the check
            if (missingKeyRecordings > 0 && !DoNotShowAgainMessageBox::doNotShowAgain(DoNotShowAgainMessageBox::NOT_ALL_KEYS_RECORDED)) {
                // manually check if reshow, that we reach other else and if's
                // we do not want to show more than one box at a time
                DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::NOT_ALL_KEYS_RECORDED, this);
            }
            else if (missingComputedFrequencies == mCore->getPianoManager()->getPiano().getKeyboard().getNumberOfKeys()) {
                DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::TUNING_CURVE_NOT_CALCULATED, this);
            } else if (missingComputedFrequencies > 0) {
                DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::TUNING_CURVE_NEEDS_UPDATE, this);
            }
        } else  {
        }

        updateFrequency(mKeyboardGraphicsView->getSelectedKey());
        break;
    }
    case Message::MSG_KEY_DATA_CHANGED:
    case Message::MSG_CLEAR_RECORDING:
        updateProgress();
        break;
    case Message::MSG_RECORDING_STARTED:
        mRecorderState = RS_RECORDING;
        updateRecorderStatus();
        statusBar()->showMessage(tr("Recording keystroke"));
        if (DisplaySizeDefines::getSingleton()->getGraphDisplayMode() == GDM_ONE_VISIBLE) {
            ui->tuningCurvePanel->setVisible(false);
            ui->spectrumPanel->setVisible(true);
        }
        mSignalAnalyzerGroup->setFrequency("-");
        break;
    case Message::MSG_SIGNAL_ANALYSIS: {
        auto msa(std::static_pointer_cast<MessageSignalAnalysis>(m));
        if (msa->status() == MessageSignalAnalysis::Status::STARTED) {
            mRecorderState = RS_ANALYSING;
            updateRecorderStatus();
            statusBar()->showMessage(tr("Signal analysis started"));
        } else {
            mRecorderState = RS_WAITING;
            updateRecorderStatus();
            mInvalidRecordings = (msa->result() == MessageSignalAnalysis::Result::INVALID) ? msa->invalidAttempts() : 0;
            updateGuide();
            if (DisplaySizeDefines::getSingleton()->getGraphDisplayMode() == GDM_ONE_VISIBLE) {
                ui->spectrumPanel->setVisible(false);
                ui->tuningCurvePanel->setVisible(true);
            }
            switch (msa->result()) {
            case MessageSignalAnalysis::Result::SUCCESSFULL:
                statusBar()->showMessage(tr("Signal analysis ended"));
                break;
            case MessageSignalAnalysis::Result::INVALID:
                statusBar()->showMessage(tr("Signal analysis failed"));
                if (!mClosing && mCurrentMode == MODE_RECORDING) {
                    if (msa->invalidAttempts() >= MAX_NUMBER_OF_INVALID_RECORDINGS_BEFORE_USER_INFORMATION) {
                        LogD("Maximum number of invalid recordings reached. Trying to inform the user.");
                        DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::FORCE_RECORDING_INFORMATION, this);
                    }
                }
            }
        }
        break;
    }
    case Message::MSG_KEY_SELECTION_CHANGED: {
        auto mksc(std::static_pointer_cast<MessageKeySelectionChanged>(m));
        updateNoteName(mksc->getKeyNumber());
        updateFrequency(mksc->getKey());
        updateGuide();
        // in play mode a newly selected key is played at once (locking or
        // unlocking the same key is not a new key)
        const int selected = mksc->getKeyNumber();
        if (mActionPlayKey && mActionPlayKey->isChecked() && selected >= 0 && selected != mLastSelectedKey) {
            playKey(selected, false);
        }
        mLastSelectedKey = selected;
        break;}
    case Message::MSG_RECORDER_ENERGY_CHANGED: {
        auto mrec(std::static_pointer_cast<MessageRecorderEnergyChanged>(m));
        if (mrec->getLevelType() == MessageRecorderEnergyChanged::LevelType::LEVEL_OFF) {
            // off level changed, adjust the volume bar indicator positions
            updateVolumeBar();
        }
        break;
    }
    case Message::MSG_FINAL_KEY: {
        auto message(std::static_pointer_cast<MessageFinalKey>(m));
        auto keyptr = message->getFinalKey(); // get shared pointer to the new key
        updateFrequency(keyptr.get());
        updateProgress();
        break;
    }
    case Message::MSG_CALCULATION_PROGRESS: {
        auto mcp(std::static_pointer_cast<MessageCaluclationProgress>(m));
        switch (mcp->getCalculationType()) {
        case MessageCaluclationProgress::CALCULATION_FAILED:
            statusBar()->showMessage(tr("Calculation failed"));
            mCalculationRunning = false;
            updateProgress();
            break;
        case MessageCaluclationProgress::CALCULATION_ENDED:
            statusBar()->showMessage(tr("Calculation ended"));
            mCalculationRunning = false;
            updateProgress();
            break;
        case MessageCaluclationProgress::CALCULATION_STARTED:
            statusBar()->showMessage(tr("Calculation started"));
            mCalculationRunning = true;
            updateProgress();
            break;
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void MainWindow::changesInFileUpdated(bool) {
    updateWindowTitle();
}

void MainWindow::updateNoteName(int key) {
    if (key < 0) {
        mSignalAnalyzerGroup->setKey("-");
        return;
    }
    QString text(QString::fromStdString(mCore->getPianoManager()->getPiano().getKeyboard().getNoteName(key)));
    // add super script to #
    text.replace("#", "<sup>#</sup>");
    //text.replace(QRegExp("([0-9])"), "<sub>\\1</sub>");
    mSignalAnalyzerGroup->setKey(text);
}

void MainWindow::updateFrequency(const Key *key) {
    if (!key) {
        mSignalAnalyzerGroup->setFrequency(QString("-"));
    } else {
        double frequency = key->getRecordedFrequency();
        if (mCurrentMode == MODE_TUNING) {
            frequency = key->getTunedFrequency();
        }
        // a key without a measurement has no frequency to show
        mSignalAnalyzerGroup->setFrequency(frequency > 0 ? QString("%1").arg(frequency, 0, 'f', 1) : QString("-"));
    }
}

void MainWindow::updateWindowTitle() {
    QFileInfo fi(QString::fromStdWString(mCore->getProjectManager()->getCurrentFilePath()));
    QString asterix = mCore->getProjectManager()->hasChangesInFile() ? "*" : "";
    QString pianoName(QString::fromStdWString(mCore->getPianoManager()->getPiano().getName()));

    QString title = tr("Entropy piano tuner");
    if (pianoName.isEmpty() == false) {
        title = "[" + pianoName + "] - " + title;
    }
    if (fi.fileName().isEmpty() == false) {
        title = fi.fileName() + asterix + " - " + title;
    }
    setWindowTitle(title);
}

void MainWindow::updateVolumeBar() {
    mVolumeControlGroup->updateLevels(mCore->getAudioRecorder()->getStopLevel(), AudioRecorder::LEVEL_TRIGGER);
}

void MainWindow::onOpenSoundControl() {
    QList<QPair<QString, QStringList> > programNames;
#ifdef __linux__
    programNames.append(qMakePair(QString("pavucontrol"), QStringList()));
    programNames.append(qMakePair(QString("gnome-control-center"), QStringList() << "sound"));
#elif __APPLE__
    // not supported yet
    programNames.append(qMakePair(QString("open"), QStringList() << "/System/Library/PreferencePanes/Sound.prefPane/"));
#elif _WIN32
    // untested, see http://support.microsoft.com/kb/192806/de
    programNames.append(qMakePair(QString("control"), QStringList() << "mmsys.cpl" << "sounds"));
#endif

#ifdef QT_NO_PROCESS
    // no processes allowed on the platform (e.g. windows RT)
#else
    QProcess *process = new QProcess(this);
    for (auto &program : programNames) {
        process->start(program.first, program.second);
        if (process->waitForStarted()) {
            LogI("Sound control program '%s' started", program.first.toStdString().c_str());
            return;
        }
    }

    // no program could be started
    QMessageBox::warning(this, tr("Warning"), tr("Unable to find a supported sound control."));
#endif
}

bool MainWindow::isSoundControlSupported() {
#ifdef __ANDROID__
    return false;
#elif __APPLE__
#   if TARGET_IPHONE_SIMULATOR
    return false;
#   elif TARGET_OS_IPHONE
    return false;
#   endif
#endif

    return true;
}

void MainWindow::onResetNoiseLevel() {
    mCore->getAudioRecorder()->resetInputLevelControl();
}

void MainWindow::onToggleMicroMute(bool checked) {
    if (!mCore) {return;}
    mCore->getAudioInput()->suspend(checked);
}

void MainWindow::onToggleSpeakerMute(bool checked) {
    mCore->getAudioPlayer()->suspend(checked);
}

void MainWindow::onFileNew() {
    mCore->getProjectManager()->onNewFile();
}

void MainWindow::onFileSave() {
    mCore->getProjectManager()->onSaveFile();
}

void MainWindow::onFileSaveAs() {
    mCore->getProjectManager()->onSaveFileAs();
}

void MainWindow::onFileOpen() {
    mCore->getProjectManager()->onOpenFile();
}

void MainWindow::onFileShare() {
    if (mCore->getProjectManager()->onShare() != ProjectManagerAdapter::R_ACCEPTED) {
        QMessageBox::information(this, tr("Canceled"), tr("You need to save the file before you can share it."));
    }
}

void MainWindow::onEditPianoDataSheet() {
    mCore->getProjectManager()->onEditFile();
}

void MainWindow::onResetRecording() {
    if (DoNotShowAgainMessageBox::show(DoNotShowAgainMessageBox::RESET_PITCHES, this) == QMessageBox::Yes) {
        mCore->getPianoManager()->resetPitches();
    }
}

void MainWindow::onOptions() {
    options::OptionsDialog options(this);
    options.exec();
}

void MainWindow::onOpenPlots() {
    PlotsDialog pd(mCore->getPianoManager()->getPiano(), this);
    pd.exec();
}

void MainWindow::onTutorial() {
    mActionTutorial->toggle();
}

void MainWindow::onEscape() {
    if (mActionTutorial->isChecked()) {
        mActionTutorial->setChecked(false);
    } else {
        mKeyboardGraphicsView->deselectKey();
    }
}

void MainWindow::onShowTutorial(bool show) {
    if (show && !mTutorialPage) {
        // the page is built when it is needed for the first time
        mTutorialPage = new QWidget;
        QVBoxLayout *layout = new QVBoxLayout(mTutorialPage);
        layout->setContentsMargins(20, 14, 20, 14);
        layout->setSpacing(22);

        auto label = [](const QString &text, int pixelSize, int weight, const QColor &color) {
            QLabel *l = new QLabel(text);
            QFont f(l->font());
            f.setPixelSize(pixelSize);
            f.setWeight(weight);
            l->setFont(f);
            l->setWordWrap(true);
            l->setStyleSheet(QString("color: %1; background: transparent;").arg(color.name()));
            return l;
        };

        QVBoxLayout *intro = new QVBoxLayout;
        intro->setSpacing(6);
        intro->addWidget(label(tr("Getting started"), 26, QFont::Bold, Theme::text()));
        QLabel *lead = label(tr("Tuning takes three steps. Each step has its own tab at the top right, and you can come back "
                                "to this tutorial at any time from the toolbar."), 15, QFont::Normal, Theme::textMuted());
        lead->setMaximumWidth(760);
        intro->addWidget(lead);
        layout->addLayout(intro);

        QHBoxLayout *steps = new QHBoxLayout;
        steps->setSpacing(16);
        struct Step {QString head; QString title; QString text;};
        const QList<Step> stepList = {
            {tr("STEP 1, KEY 1"), tr("Record"),
             tr("Play each key once, firmly, and let it ring. The dot above the key turns green when the key is recorded.")},
            {tr("STEP 2, KEY 2"), tr("Calculate"),
             tr("Work out the tuning curve from your recordings. The green line in the pitch graph shows where each key should end up.")},
            {tr("STEP 3, KEY 3"), tr("Tune"),
             tr("Play a key and turn its pin until the marker of the tuning indicator sits in the middle. The dot above the key is amber once its pitch is measured and green once the key is in tune.")},
        };
        for (const Step &step : stepList) {
            QFrame *card = new QFrame;
            card->setStyleSheet(QString("QFrame { background: %1; border: none; border-radius: 8px; }").arg(Theme::raised().name()));
            QVBoxLayout *cardLayout = new QVBoxLayout(card);
            cardLayout->setContentsMargins(18, 18, 18, 18);
            cardLayout->setSpacing(8);
            cardLayout->addWidget(label(step.head, 12, QFont::DemiBold, Theme::accent()));
            cardLayout->addWidget(label(step.title, 17, QFont::DemiBold, Theme::text()));
            cardLayout->addWidget(label(step.text, 14, QFont::Normal, Theme::text()));
            cardLayout->addStretch(1);
            steps->addWidget(card, 1);
        }
        layout->addLayout(steps);

        QVBoxLayout *tips = new QVBoxLayout;
        tips->setSpacing(8);
        tips->addWidget(label(tr("Tips"), 14, QFont::DemiBold, Theme::text()));
        tips->addWidget(label(tr("Rest the mouse on a step tab or on the title of a graph to read what it is for."), 14, QFont::Normal, Theme::text()));
        tips->addWidget(label(tr("Use Mute mic and Mute speakers while you talk or play reference tones. A piano that was just opened starts with the microphone muted."), 14, QFont::Normal, Theme::text()));
        tips->addWidget(label(tr("If the tuner does not recognise a key, select it on the keyboard and press Return to lock it, then play it again."), 14, QFont::Normal, Theme::text()));
        tips->addWidget(label(tr("Press ? at any time to see every keyboard shortcut."), 14, QFont::Normal, Theme::text()));
        layout->addLayout(tips);

        QHBoxLayout *buttons = new QHBoxLayout;
        QPushButton *back = new QPushButton(tr("Back to tuning"));
        back->setObjectName("cardButton");
        back->setCursor(Qt::PointingHandCursor);
        back->setFocusPolicy(Qt::NoFocus);
        connect(back, &QPushButton::clicked, this, [this]() {mActionTutorial->setChecked(false);});
        buttons->addWidget(back);
        QPushButton *manual = new QPushButton(tr("Open the full manual"));
        manual->setObjectName("cardButton");
        manual->setCursor(Qt::PointingHandCursor);
        manual->setFocusPolicy(Qt::NoFocus);
        connect(manual, SIGNAL(clicked(bool)), this, SLOT(onManual()));
        buttons->addWidget(manual);
        buttons->addStretch(1);
        layout->addLayout(buttons);
        layout->addStretch(1);

        mPages->addWidget(mTutorialPage);
    }

    if (mTutorialPage) {
        mPages->setCurrentWidget(show ? mTutorialPage : mPages->widget(0));
    }
    mPageFrame->setCardColored(show);
    if (!show) {
        mKeyboardGraphicsView->setFocus();
    }
    syncModeButtons();
}

void MainWindow::onManual() {
    QDesktopServices::openUrl(QUrl(serverinfo::getManualFileAddress(SettingsForQt::getSingleton().getUserLanguageId()).c_str()));
}

void MainWindow::onAbout() {
    AboutDialog d(this, mIconPostfix);
    d.exec();
}


void MainWindow::onViewLog() {
    LogViewer logViewer(LogViewer::CURRENT_LOG, this);
    logViewer.exec();
}

void MainWindow::onModeIdle(bool checked) {
    if (checked) {
        setMode(MODE_IDLE);
    }
}

void MainWindow::onModeRecord(bool checked) {
    if (checked) {
        setMode(MODE_RECORDING);
    }
}

void MainWindow::onModeCalculate(bool checked) {
    if (checked) {
        setMode(MODE_CALCULATION);
    }
}

void MainWindow::onModeTune(bool checked) {
    if (checked) {
        setMode(MODE_TUNING);
    }
}

void MainWindow::onSelectNextMode() {
    // Record, Calculate, Tune and around again
    const int step = (mCurrentMode == MODE_IDLE ? mLastWorkMode : mCurrentMode) - MODE_RECORDING;
    selectMode(static_cast<OperationMode>(MODE_RECORDING + (step + 1) % 3));
}

void MainWindow::onSelectPreviousMode() {
    const int step = (mCurrentMode == MODE_IDLE ? mLastWorkMode : mCurrentMode) - MODE_RECORDING;
    selectMode(static_cast<OperationMode>(MODE_RECORDING + (step + 2) % 3));
}

void MainWindow::onToggleFullscreen() {
    if (this->windowState() & Qt::WindowFullScreen) {
        showNormal();
    } else {
        showFullScreen();
    }
}


void MainWindow::onToggleTuningIndictator()
{
    if (mTuningIndicatorGroup)
         mTuningIndicatorGroup->getTunincIndicatorView()->toggleSpectralAndStroboscopeMode();
}


void MainWindow::onExport() {
    mCore->getProjectManager()->onExport();
}

void MainWindow::onVersionUpdate(VersionInformation information) {
    QMessageBox mb;
    mb.setText(tr("A new update is available!"));
    mb.setInformativeText(tr("The online app version is %1. Do you want to install this update?").arg(information.mAppVersion));
    mb.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    if (mb.exec() == QMessageBox::Yes) {
#ifdef Q_OS_MACX
        // download new dmg file
        if (!QDesktopServices::openUrl(QUrl::fromUserInput(serverinfo::getDownloadsFileAddress(serverinfo::MAC_X86_64_DMG).c_str()))) {
            LogW("Online installer file for mac could not be found.");
            QDesktopServices::openUrl(QUrl::fromUserInput(serverinfo::SERVER_ADDRESS.c_str()));
        } else {
            this->close();
        }
#else
#   ifdef QT_NO_PROCESS
        // no processes allowed on this device, usually mobile devices (e.g. WinRT/WinPhone)
#   else
        // run maintenace tool in updater mode
        if (QProcess::startDetached("maintenancetool", QStringList() << "--updater") == false) {
            LogW("Maintenace tool could not be started.");
            QMessageBox::warning(this, tr("Warning"), tr("The maintenance tool could not be started automatically. To update the program you have to start the maintenance tool manually."));
        } else {
            // close the program for the installer
            this->close();
        }
#   endif  // QT_NO_PROCESS

#endif  // Q_OS_MACX
    }
}

void MainWindow::onMidiInputDeviceCreated(const QMidiInput *input) {
    connect(input, &QMidiInput::notify, this, &MainWindow::onMidiMessageReceived);
}

void MainWindow::onMidiMessageReceived(const QMidiMessage &message) {
    mCore->getMidiInterface()->receiveMessage(message.byte0(), message.byte1(), message.byte2(), message.timestamp());
}

//-----------------------------------------------------------------------------
//                 Progress of the workflow and the guide
//-----------------------------------------------------------------------------

void MainWindow::updateProgress() {
    if (!mCore || !mModeToolButtons[MODE_RECORDING]) {return;}

    Piano &piano = mCore->getPianoManager()->getPiano();
    const double concertPitch = piano.getConcertPitch();

    mNumberOfKeys = piano.getKeyboard().getNumberOfKeys();
    mRecordedKeys = 0;
    mComputedKeys = 0;
    mKeysInTune = 0;
    for (const Key &key : piano.getKeyboard().getKeys()) {
        if (key.isRecorded()) {++mRecordedKeys;}
        if (key.getComputedFrequency() > 0) {
            ++mComputedKeys;
            // same measure as the tuning curve: deviation from the target in cents
            const double target = key.getComputedFrequency() * concertPitch / 440.0;
            if (key.getTunedFrequency() > 0 && target > 0) {
                const double cents = 1200.0 * std::log2(key.getTunedFrequency() / target);
                if (std::fabs(cents) <= 3.0) {++mKeysInTune;}
            }
        }
    }

    const bool allRecorded = mNumberOfKeys > 0 && mRecordedKeys == mNumberOfKeys;
    const bool allComputed = mNumberOfKeys > 0 && mComputedKeys == mNumberOfKeys;

    mStepButtons[MODE_RECORDING]->setSubtitle(tr("%1 of %2 recorded").arg(mRecordedKeys).arg(mNumberOfKeys));
    mStepButtons[MODE_RECORDING]->setDone(allRecorded);

    QString calculation;
    if (mCalculationRunning) {calculation = tr("Calculating");}
    else if (allComputed) {calculation = tr("Curve ready");}
    else if (mComputedKeys > 0) {calculation = tr("Needs recalculation");}
    else {calculation = tr("Not calculated yet");}
    mStepButtons[MODE_CALCULATION]->setSubtitle(calculation);
    mStepButtons[MODE_CALCULATION]->setDone(allComputed && !mCalculationRunning);

    mStepButtons[MODE_TUNING]->setSubtitle(tr("%1 of %2 in tune").arg(mKeysInTune).arg(mNumberOfKeys));
    mStepButtons[MODE_TUNING]->setDone(allComputed && mKeysInTune == mNumberOfKeys);


    if (mStatusPitchLabel) {
        mStatusPitchLabel->setText(tr("A4 = %1 Hz").arg(concertPitch, 0, 'f', 1));
    }

    updateGuide();
}

QString MainWindow::guideText(OperationMode mode) const {
    using Theme::keyCap;
    const bool allRecorded = mNumberOfKeys > 0 && mRecordedKeys == mNumberOfKeys;
    const bool allComputed = mNumberOfKeys > 0 && mComputedKeys == mNumberOfKeys;
    const bool current = (mode == mCurrentMode);
    const int selected = mKeyboardGraphicsView ? mKeyboardGraphicsView->getSelectedKeyIndex() : -1;
    const bool locked = selected >= 0 && mKeyboardGraphicsView->getSelectedKeyState() == piano::STATE_FORCED;
    QString selectedName;
    if (selected >= 0 && mCore) {
        selectedName = QString::fromStdString(mCore->getPianoManager()->getPiano().getKeyboard().getNoteName(selected));
    }

    QString text;
    switch (mode) {
    case MODE_RECORDING:
        if (current && locked) {
            text = tr("Locked on %1: the next keystroke is recorded as this key, whatever the tuner hears. "
                      "Press %2 to unlock.").arg("<b>" + selectedName + "</b>", keyCap("Return"));
        } else if (current && mInvalidRecordings >= 2) {
            text = tr("The tuner could not recognise the last keystrokes. Select the key with the arrow keys or the mouse "
                      "and press %1 to lock it, then play it again.").arg(keyCap("Return"));
        } else if (allRecorded) {
            text = tr("All keys are recorded. Play a key again to replace its recording. Press %1 to calculate the tuning curve.")
                    .arg(keyCap("2"));
        } else {
            text = tr("Play one key at a time, firmly, and let it ring until the red dot disappears. "
                      "The tuner recognises the key by itself. %1 of %2 keys are recorded. Press %3 to jump to the next missing key.")
                    .arg(mRecordedKeys).arg(mNumberOfKeys).arg(keyCap("N"));
        }
        break;
    case MODE_CALCULATION:
        if (mCalculationRunning) {
            text = tr("Calculating the tuning curve. Press %1 to stop.").arg(keyCap("Return"));
        } else if (allComputed) {
            text = tr("The tuning curve is ready. Recalculate after changing options. Drag the green curve to adjust single keys by hand. "
                      "Press %1 to start tuning.").arg(keyCap("3"));
        } else if (!allRecorded) {
            text = tr("%1 keys are not recorded yet. The calculation needs every key, record them first with %2.")
                    .arg(mNumberOfKeys - mRecordedKeys).arg(keyCap("1"));
        } else {
            text = tr("Calculate the tuning curve from your recordings: open this step and press %1.").arg(keyCap("Return"));
        }
        break;
    case MODE_TUNING:
        if (mComputedKeys == 0) {
            text = tr("There is no tuning curve yet. Calculate it first with %1.").arg(keyCap("2"));
        } else {
            text = tr("Play a key and turn its pin until the marker sits in the middle and turns green. "
                      "%1 of %2 keys are in tune. %3 switches between spectrum and stroboscope.")
                    .arg(mKeysInTune).arg(mNumberOfKeys).arg(keyCap("Space"));
        }
        break;
    default:
        break;
    }

    if (micMuted() && mode != MODE_CALCULATION) {
        text += " " + tr("The microphone is muted, press %1 to listen.").arg(keyCap("M"));
    }
    return text;
}

void MainWindow::updateGuide() {
    if (!mModeToolButtons[MODE_RECORDING] || !mKeyboardGraphicsView) {return;}

    // What the guide line used to say is in the popovers of the step tabs.
    // Things that need attention right now are also told in the status bar.
    const bool listeningStep = (mCurrentMode == MODE_RECORDING || mCurrentMode == MODE_TUNING);
    const int selected = mKeyboardGraphicsView->getSelectedKeyIndex();
    const bool locked = selected >= 0 && mKeyboardGraphicsView->getSelectedKeyState() == piano::STATE_FORCED;

    QString notice;
    if (listeningStep && micMuted()) {
        notice = tr("Microphone muted: the tuner is not listening. Press M or the Mic muted button to listen.");
    } else if (mCurrentMode == MODE_RECORDING && locked && mCore) {
        notice = tr("Locked on %1: the next keystroke is recorded as this key. Press Return to unlock.")
                .arg(QString::fromStdString(mCore->getPianoManager()->getPiano().getKeyboard().getNoteName(selected)));
    } else if (mCurrentMode == MODE_RECORDING && mInvalidRecordings >= 2) {
        notice = tr("Keystroke not recognised. Select the key and press Return to lock it, then play it again.");
    }
    if (notice != mGuideNotice) {
        mGuideNotice = notice;
        if (!notice.isEmpty()) {
            statusBar()->showMessage(notice);
        } else if (statusBar()->currentMessage() == mShownNotice) {
            statusBar()->clearMessage();    // only if nothing newer is shown
        }
        mShownNotice = notice;
    }
}

void MainWindow::updateGraphCaptions() {
    // a coloured line as used in the graph, followed by its meaning
    auto legend = [](const QColor &color, const QString &name) {
        return QString("&nbsp;&nbsp;&nbsp;&nbsp;<span style=\"color:%1;\">%2</span>&nbsp;%3")
                .arg(color.name(), QString(QChar(0x25AC)), name);
    };
    auto title = [](const QString &name) {return QString("<b>%1</b>").arg(name);};

    QString curve;
    switch (mCurrentMode) {
    case MODE_RECORDING:
        curve = title(tr("Pitch of each key"))
                + legend(Theme::info(), tr("recorded pitch"))
                + legend(Theme::gridStrong(), tr("inharmonicity"));
        mTuningCurveInfo = tr("Shows each key's recorded pitch relative to equal temperament. Each horizontal line is 10 cents. "
                              "The grey line is the measured inharmonicity of the strings.");
        break;
    case MODE_CALCULATION:
        curve = title(tr("Tuning curve"))
                + legend(Theme::good(), tr("calculated target"))
                + legend(Theme::gridStrong(), tr("recorded pitch"));
        mTuningCurveInfo = tr("Shows the calculated target of each key relative to equal temperament. Each horizontal line is 10 cents. "
                              "Drag the green line of a key up or down to adjust it by hand.");
        break;
    case MODE_TUNING:
        curve = title(tr("Distance to the target"))
                + legend(Theme::bad(), tr("current pitch"))
                + legend(Theme::overpull(), tr("overpull"));
        mTuningCurveInfo = tr("Shows how far each key is from its calculated target. Keys inside the green band are in tune.");
        break;
    default:
        curve = title(tr("Pitch of each key"))
                + legend(Theme::info(), tr("recorded pitch"))
                + legend(Theme::bad(), tr("tuned pitch"));
        mTuningCurveInfo = tr("Shows each key's pitch relative to equal temperament. Each horizontal line is 10 cents.");
        break;
    }
    ui->tuningCurveCaption->setText(curve);

    ui->spectrumCaption->setText(title(tr("Spectrum"))
                                 + legend(Theme::bad(), tr("spectrum"))
                                 + legend(Theme::info(), tr("partials found")));
    mSpectrumInfo = tr("The spectrum of the last keystroke. Each column is one key of the piano.");
}

void MainWindow::updateRecorderStatus() {
    if (!mSignalAnalyzerGroup) {return;}
    const bool listening = (mCurrentMode == MODE_RECORDING || mCurrentMode == MODE_TUNING) && !micMuted();
    if (!listening) {
        mSignalAnalyzerGroup->setStatus(tr("Paused"));
        return;
    }
    switch (mRecorderState) {
    case RS_RECORDING: mSignalAnalyzerGroup->setStatus(tr("Recording")); break;
    case RS_ANALYSING: mSignalAnalyzerGroup->setStatus(tr("Analysing")); break;
    default:           mSignalAnalyzerGroup->setStatus(tr("Listening")); break;
    }
}

void MainWindow::onShortcuts() {
    ShortcutsDialog dialog(ui->menuBar, this);
    dialog.exec();
}

void MainWindow::onConfirm() {
    if (mCurrentMode == MODE_CALCULATION) {
        if (mCalculationProgressGroup) {mCalculationProgressGroup->startCancelPressed();}
    } else {
        mKeyboardGraphicsView->toggleForceSelected();
    }
}

void MainWindow::onToggleCalculation() {
    if (mCurrentMode != MODE_CALCULATION) {
        selectMode(MODE_CALCULATION);
    }
    if (mCurrentMode == MODE_CALCULATION && mCalculationProgressGroup) {
        mCalculationProgressGroup->startCancelPressed();
    }
}

//-----------------------------------------------------------------------------
//                  Play the recording of the selected key
//-----------------------------------------------------------------------------

void MainWindow::onPlayModeToggled(bool on) {
    if (on) {
        statusBar()->showMessage(tr("Play mode on: every key you select is played. Press P again to stop."), 4000);
        playKey(mKeyboardGraphicsView->getSelectedKeyIndex(), false);
        return;
    }
    // stop at once and listen again
    ++mPlaybackCount;
    if (mPlayingKey >= 0 && mCore && mCore->getSoundGenerator()) {
        mCore->getSoundGenerator()->getSynthesizer().releaseSound(mPlayingKey);
    }
    mPlayingKey = -1;
    if (mMicMutedForPlayback) {
        mMicMutedForPlayback = false;
        mVolumeControlGroup->muteMicroAction()->setChecked(false);
    }
    statusBar()->showMessage(tr("Play mode off"), 2000);
}

void MainWindow::playKey(int key, bool explain) {
    if (!mCore || !mCore->getSoundGenerator()) {return;}

    if (key < 0) {
        if (explain) {statusBar()->showMessage(tr("Select a key to hear its recording."), 5000);}
        return;
    }
    Piano &piano = mCore->getPianoManager()->getPiano();
    if (key >= piano.getKeyboard().getNumberOfKeys()) {return;}
    if (!piano.getKey(key).isRecorded() || piano.getKey(key).getRecordedFrequency() <= 0) {
        statusBar()->showMessage(tr("%1 is not recorded yet, there is nothing to play.")
                                 .arg(QString::fromStdString(piano.getKeyboard().getNoteName(key))), 3000);
        return;
    }

    // The tuner keeps the spectrum of a recording, not its sound. The
    // synthesizer rebuilds the sound from the spectrum, as it does for a MIDI
    // keyboard, here in the pitch that was recorded.
    Synthesizer &synthesizer = mCore->getSoundGenerator()->getSynthesizer();
    if (mPlayingKey >= 0 && mPlayingKey != key) {
        synthesizer.releaseSound(mPlayingKey);      // one note at a time while moving along the keys
    }
    const int keyOfA4 = piano.getKeyboard().getKeyNumberOfA4();
    const double decay = (key <= 12 ? 1.0 / 6 : 1.0 / 210 * std::pow(key, 1.43));    // as a piano string fades
    const double release = (key - keyOfA4 >= 22 ? decay : 30);
    synthesizer.playSound(key, 1, 0.1, Envelope(40, decay, 0, release, true));
    mPlayingKey = key;

    // The microphone must not record the playback as a new keystroke.
    QAction *mute = mVolumeControlGroup->muteMicroAction();
    if (!mute->isChecked()) {
        mute->setChecked(true);
        mMicMutedForPlayback = true;
    }
    statusBar()->showMessage(tr("Playing %1 (rebuilt from its spectrum)")
                             .arg(QString::fromStdString(piano.getKeyboard().getNoteName(key))), 2000);

    ++mPlaybackCount;
    const int playback = mPlaybackCount;
    QTimer::singleShot(2500, this, [this, key, playback]() {
        if (mCore && mCore->getSoundGenerator()) {
            mCore->getSoundGenerator()->getSynthesizer().releaseSound(key);
        }
        if (playback != mPlaybackCount) {return;}   // a later playback took over
        mPlayingKey = -1;
        // listen again once the last playback has faded
        if (mMicMutedForPlayback) {
            mMicMutedForPlayback = false;
            QTimer::singleShot(600, this, [this, playback]() {
                if (playback == mPlaybackCount) {mVolumeControlGroup->muteMicroAction()->setChecked(false);}
            });
        }
    });
}
