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

#ifndef UISNAPSHOT_H
#define UISNAPSHOT_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <QPointer>
#include <QWidget>
#include <QStringList>

class MainWindow;

///////////////////////////////////////////////////////////////////////////////
/// \brief Developer tool that walks through the user interface and saves
///        pictures of it.
///
/// It is only active if the environment variable EPT_SNAPSHOT_DIR names a
/// folder. The tool then triggers a list of menu actions one after another
/// (EPT_SNAPSHOT_STEPS, separated by commas, or a built in tour; a step
/// "wait:20" pauses for 20 seconds), saves a
/// picture of the main window after each of them, saves and closes every
/// dialog that opens, and quits. Together with QT_QPA_PLATFORM=offscreen
/// this checks the interface without showing a window.
///////////////////////////////////////////////////////////////////////////////
class UiSnapshot : public QObject
{
    Q_OBJECT
public:
    static bool isRequested();

    explicit UiSnapshot(MainWindow *mainWindow);

private slots:
    void nextStep();
    void captureDialogs();

private:
    void save(QWidget *widget, const QString &name);
    QWidget *openDialog() const;

    MainWindow *mMainWindow;
    QString mDirectory;
    QStringList mSteps;
    int mStep = 0;
    int mPicture = 0;
    QPointer<QWidget> mHovered;
    QTimer mStepTimer;
    QTimer mDialogTimer;
};

#endif // UISNAPSHOT_H
