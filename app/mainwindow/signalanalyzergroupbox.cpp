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

#include "signalanalyzergroupbox.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

#include "recordingqualitybar.h"
#include "recordingstatusgraphicsview.h"

SignalAnalyzerGroupBox::SignalAnalyzerGroupBox(QWidget *parent) :
    DisplaySizeDependingGroupBox(parent, new QHBoxLayout, toFlag(MODE_IDLE) | toFlag(MODE_RECORDING) | toFlag(MODE_TUNING))
{
    setTitle(tr("Selected key"));
    // the card is as wide as its contents, the input level beside it takes the rest
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    QHBoxLayout *mainLayout = qobject_cast<QHBoxLayout*>(mMainWidgetContainer->layout());
    mainLayout->setContentsMargins(22, 14, 22, 10);
    mainLayout->setSpacing(0);

    // Three columns with a line between them. Each column has its value on
    // top and its name in small letters below, the three names in one row.
    auto addColumn = [this, mainLayout](QWidget *value, QLabel *name, int stretch, int paddingLeft, int paddingRight) {
        if (mainLayout->count() > 0) {
            QFrame *divider = new QFrame;
            divider->setObjectName("cardDivider");
            divider->setFixedWidth(1);
            mainLayout->addWidget(divider);
        }
        QVBoxLayout *column = new QVBoxLayout;
        column->setContentsMargins(paddingLeft, 0, paddingRight, 0);
        column->setSpacing(8);
        column->addWidget(value, 1, Qt::AlignCenter);
        QFont small(name->font());
        small.setPixelSize(12);
        name->setFont(small);
        name->setObjectName("smallLabel");
        column->addWidget(name, 0, Qt::AlignHCenter);
        mainLayout->addLayout(column, stretch);
    };

    // state of the recorder
    RecordingStatusGraphicsView *statusView = mStatusView = new RecordingStatusGraphicsView(this);
    mStatusLabel = new QLabel;
    mStatusLabel->setAlignment(Qt::AlignCenter);
    mStatusLabel->setMinimumWidth(QFontMetrics(mStatusLabel->font()).horizontalAdvance(tr("Recording")) + 4);
    addColumn(statusView, mStatusLabel, 0, 0, 24);

    // name of the key, with its frequency below
    mKeyLabel = new QLabel("-");
    mKeyLabel->setObjectName("bigValue");
    mKeyLabel->setAlignment(Qt::AlignCenter);
    QFont keyLabelFont;
    keyLabelFont.setPixelSize(36);
    keyLabelFont.setWeight(QFont::Bold);
    keyLabelFont.setLetterSpacing(QFont::PercentageSpacing, 97);
    mKeyLabel->setFont(keyLabelFont);
    mKeyLabel->setMinimumWidth(mKeyLabel->fontMetrics().horizontalAdvance("A#0") + 4);
    mFrequencyLabel = new QLabel(tr("- Hz"));
    mFrequencyLabel->setAlignment(Qt::AlignCenter);
    addColumn(mKeyLabel, mFrequencyLabel, 0, 24, 24);

    // quality of the recording of this key
    RecordingQualityBar *qualityBar = new RecordingQualityBar(this);
    QLabel *qualityLabel = new QLabel(tr("Recording quality"));
    addColumn(qualityBar, qualityLabel, 0, 24, 0);

    // set whats this texts
    mKeyLabel->setWhatsThis(tr("This label displays the current selected key."));
    mKeyLabel->setToolTip(tr("The selected key. Use the arrow keys or click the keyboard to choose another one."));
    mFrequencyLabel->setWhatsThis(tr("This label shows the ground frequency of the selected key."));
    mFrequencyLabel->setToolTip(tr("Fundamental frequency of the selected key"));
}

void SignalAnalyzerGroupBox::setPaused(bool paused) {
    mStatusView->setPaused(paused);
}
