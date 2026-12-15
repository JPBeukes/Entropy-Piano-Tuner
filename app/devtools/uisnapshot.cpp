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

#include "uisnapshot.h"

#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QDialog>
#include <QEvent>
#include <QDir>
#include <QMenu>
#include <QMenuBar>
#include <QPixmap>

#include "mainwindow/mainwindow.h"

bool UiSnapshot::isRequested() {
    return !qEnvironmentVariableIsEmpty("EPT_SNAPSHOT_DIR");
}

UiSnapshot::UiSnapshot(MainWindow *mainWindow) :
    QObject(mainWindow),
    mMainWindow(mainWindow),
    mDirectory(QString::fromLocal8Bit(qgetenv("EPT_SNAPSHOT_DIR")))
{
    QDir().mkpath(mDirectory);

    // Steps are the texts of menu actions without the mnemonic marks.
    const QString steps = QString::fromLocal8Bit(qgetenv("EPT_SNAPSHOT_STEPS"));
    if (steps.isEmpty()) {
        mSteps << "" << "Step 1: Record" << "Next key" << "Step 2: Calculate" << "Step 3: Tune"
               << "Keyboard shortcuts" << "Edit piano data sheet" << "Options" << "Graphs"
               << "Tutorial" << "About" << "Switch theme" << "Step 1: Record" << "Switch theme" << "Step 3: Tune";
    } else {
        mSteps = steps.split(',');
    }

    if (QGuiApplication::platformName() == "offscreen") {
        // no native menu bar there, it would take room that it never takes on screen
        mMainWindow->menuBar()->hide();
    }

    connect(&mStepTimer, SIGNAL(timeout()), this, SLOT(nextStep()));
    mStepTimer.start(1200);
    connect(&mDialogTimer, SIGNAL(timeout()), this, SLOT(captureDialogs()));
    mDialogTimer.start(400);
}

void UiSnapshot::save(QWidget *widget, const QString &name) {
    QString fileName = QString("%1/%2_%3.png").arg(mDirectory).arg(mPicture++, 2, 10, QChar('0'))
            .arg(QString(name).replace(QRegExp("[^A-Za-z0-9]+"), "_"));
    if (!widget->grab().save(fileName)) {
        qWarning() << "UiSnapshot: could not write" << fileName;
    }
}

QWidget *UiSnapshot::openDialog() const {
    if (QWidget *modal = QApplication::activeModalWidget()) {return modal;}
    // dialogs shown as plain windows are not reported as modal on every platform
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (widget != mMainWindow && widget->isVisible() && widget->inherits("QDialog")) {return widget;}
    }
    return nullptr;
}

void UiSnapshot::captureDialogs() {
    QWidget *dialog = openDialog();
    if (!dialog) {return;}
    if (!dialog->property("eptSnapshotSeen").toBool()) {
        // give the dialog one period to finish its layout
        dialog->setProperty("eptSnapshotSeen", true);
        return;
    }
    save(dialog, "dialog_" + dialog->windowTitle());
    dialog->close();
}

void UiSnapshot::nextStep() {
    if (openDialog()) {return;}   // wait for captureDialogs

    // a popover that the previous step opened
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (widget->isVisible() && widget->inherits("HoverPopover")) {
            save(widget, "popover_" + mSteps[mStep - 1]);
        }
    }
    if (mHovered) {
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(mHovered, &leave);
        mHovered = nullptr;
    }

    // picture of the result of the previous step
    if (mStep > 0) {
        save(mMainWindow, "main_" + (mSteps[mStep - 1].isEmpty() ? QString("start") : mSteps[mStep - 1]));
    }
    if (mStep >= mSteps.size()) {
        mStepTimer.stop();
        mDialogTimer.stop();
        QCoreApplication::exit(0);
        return;
    }

    const QString step = mSteps[mStep++].trimmed();
    if (step.isEmpty()) {return;}
    if (step.startsWith("hover:")) {
        // "hover:Record" rests the mouse on the step tab or graph title of that name
        const QString name = step.mid(6);
        for (QWidget *widget : mMainWindow->findChildren<QWidget*>()) {
            const bool tab = widget->inherits("WorkflowStepButton") && widget->whatsThis().contains(name);
            const bool caption = widget->objectName() == name;
            if (tab || caption) {
                QEvent enter(QEvent::Enter);
                QApplication::sendEvent(widget, &enter);
                mHovered = widget;
                return;
            }
        }
        qWarning() << "UiSnapshot: nothing to hover named" << name;
        return;
    }
    if (step.startsWith("capture:")) {
        // "capture:40" shows the cue of a captured recording on key 40
        for (QWidget *widget : mMainWindow->findChildren<QWidget*>()) {
            if (widget->inherits("KeyboardGraphicsView")) {
                QMetaObject::invokeMethod(widget, "showCapture", Q_ARG(int, step.mid(8).toInt()));
            }
        }
        mStepTimer.start(500);      // take the picture while the rings are spreading
        return;
    }
    if (step.startsWith("wait:")) {
        // "wait:20" lets the program work for 20 seconds before the next step
        mStepTimer.start(step.mid(5).toInt() * 1000);
        return;
    }
    mStepTimer.start(1200);
    for (QAction *menuAction : mMainWindow->menuBar()->actions()) {
        if (!menuAction->menu()) {continue;}
        for (QAction *action : menuAction->menu()->actions()) {
            if (action->text().remove('&') == step) {
                // queued, because actions that open a dialog block until it is closed
                QMetaObject::invokeMethod(action, "trigger", Qt::QueuedConnection);
                return;
            }
        }
    }
    qWarning() << "UiSnapshot: no menu action named" << step;
}
