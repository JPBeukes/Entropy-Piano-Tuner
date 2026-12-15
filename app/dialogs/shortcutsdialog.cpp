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

#include "shortcutsdialog.h"

#include <QAction>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QScrollArea>
#include <QVBoxLayout>

#include "theme.h"

ShortcutsDialog::ShortcutsDialog(const QMenuBar *menuBar, QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle(tr("Keyboard shortcuts"));

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *intro = new QLabel(tr("Everything in the main window can be done from the keyboard. "
                                  "The same shortcuts are shown in the menus and in the tool tips."));
    intro->setWordWrap(true);
    intro->setObjectName("captionLabel");
    mainLayout->addWidget(intro);

    QScrollArea *scrollArea = new QScrollArea;
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mainLayout->addWidget(scrollArea, 1);

    QWidget *contents = new QWidget;
    scrollArea->setWidget(contents);

    // two columns of sections
    QHBoxLayout *columnsLayout = new QHBoxLayout(contents);
    columnsLayout->setSpacing(28);
    QVBoxLayout *columns[2] = {new QVBoxLayout, new QVBoxLayout};
    columns[0]->setSpacing(4);
    columns[1]->setSpacing(4);
    columnsLayout->addLayout(columns[0], 1);
    columnsLayout->addLayout(columns[1], 1);

    // collect the sections first to balance the two columns
    struct Section {QString title; QList<QAction*> actions;};
    QList<Section> sections;
    int totalRows = 0;
    for (QAction *menuAction : menuBar->actions()) {
        QMenu *menu = menuAction->menu();
        if (!menu) {continue;}
        Section section;
        section.title = menu->title().remove('&');
        for (QAction *action : menu->actions()) {
            if (action->isSeparator() || !action->isVisible() || action->shortcuts().isEmpty()) {continue;}
            section.actions.append(action);
        }
        if (section.actions.isEmpty()) {continue;}
        totalRows += section.actions.size() + 2;
        sections.append(section);
    }

    int rows = 0;
    for (const Section &section : sections) {
        QVBoxLayout *column = columns[rows * 2 >= totalRows ? 1 : 0];
        rows += section.actions.size() + 2;

        QLabel *title = new QLabel(section.title);
        QFont titleFont(title->font());
        titleFont.setWeight(QFont::DemiBold);
        title->setFont(titleFont);
        QPalette titlePalette(title->palette());
        titlePalette.setColor(QPalette::WindowText, Theme::accent());
        title->setPalette(titlePalette);
        if (column->count() > 0) {column->addSpacing(12);}
        column->addWidget(title);

        QGridLayout *grid = new QGridLayout;
        grid->setContentsMargins(0, 2, 0, 0);
        grid->setHorizontalSpacing(16);
        grid->setVerticalSpacing(5);
        grid->setColumnStretch(0, 1);
        column->addLayout(grid);

        int row = 0;
        for (QAction *action : section.actions) {
            QString name = action->text().remove('&');
            grid->addWidget(new QLabel(name), row, 0);

            QStringList caps;
            for (const QKeySequence &sequence : action->shortcuts()) {
                const QString cap = Theme::keyCaps(sequence);
                if (!caps.contains(cap)) {caps.append(cap);}
            }
            QLabel *keys = new QLabel(caps.join(tr(" or ")));
            keys->setTextFormat(Qt::RichText);
            keys->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            grid->addWidget(keys, row, 1);
            ++row;
        }
    }
    columns[0]->addStretch(1);
    columns[1]->addStretch(1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    QObject::connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));
    mainLayout->addWidget(buttons);

    resize(820, 720);
}
