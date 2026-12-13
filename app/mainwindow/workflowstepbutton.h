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

#ifndef WORKFLOWSTEPBUTTON_H
#define WORKFLOWSTEPBUTTON_H

#include <QAbstractButton>

///////////////////////////////////////////////////////////////////////////////
/// \brief One step of the workflow, drawn as a tab in the head of the main window.
///
/// The button shows the number of the step, its name, a line telling how far
/// this step has come and the key that selects it. The step that is active is
/// checked; a step whose work is complete shows a tick instead of its number.
///////////////////////////////////////////////////////////////////////////////
class WorkflowStepButton : public QAbstractButton
{
    Q_OBJECT
public:
    WorkflowStepButton(const QString &badge, const QString &title, const QString &keyHint, QWidget *parent = nullptr);

    /// Line below the title, e.g. "54 of 88 keys".
    void setSubtitle(const QString &subtitle);

    /// Mark the work of this step as complete.
    void setDone(bool done);

    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QFont titleFont() const;
    QFont smallFont() const;

    const QString mBadge;
    const QString mTitle;
    const QString mKeyHint;
    QString mSubtitle;
    bool mDone = false;
    bool mHovered = false;
};

#endif // WORKFLOWSTEPBUTTON_H
