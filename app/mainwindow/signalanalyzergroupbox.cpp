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

#include "recordingqualitybar.h"
#include "recordingstatusgraphicsview.h"

SignalAnalyzerGroupBox::SignalAnalyzerGroupBox(QWidget *parent) :
    DisplaySizeDependingGroupBox(parent, new QHBoxLayout, toFlag(MODE_IDLE) | toFlag(MODE_RECORDING) | toFlag(MODE_TUNING))
{
    setTitle(tr("Selected key"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QHBoxLayout *mainLayout = qobject_cast<QHBoxLayout*>(mMainWidgetContainer->layout());
    mainLayout->setSpacing(12);

    // recorder state: symbol with its meaning in words below
    QVBoxLayout *statusLayout = new QVBoxLayout;
    statusLayout->setMargin(0);
    statusLayout->setSpacing(2);
    mainLayout->addLayout(statusLayout);

    RecordingStatusGraphicsView *statusView = mStatusView = new RecordingStatusGraphicsView(this);
    statusLayout->addWidget(statusView, 1, Qt::AlignHCenter);

    mStatusLabel = new QLabel;
    mStatusLabel->setObjectName("captionLabel");
    mStatusLabel->setAlignment(Qt::AlignCenter);
    mStatusLabel->setMinimumWidth(mStatusLabel->fontMetrics().horizontalAdvance(tr("Analysing")) + 12);
    statusLayout->addWidget(mStatusLabel);

    // note name and frequency
    QVBoxLayout *labelsLayout = new QVBoxLayout;
    mainLayout->addLayout(labelsLayout, 1);
    labelsLayout->setMargin(0);
    labelsLayout->setSpacing(0);

    labelsLayout->addStretch();

    mKeyLabel = new QLabel("-");
    mKeyLabel->setObjectName("bigValue");
    mKeyLabel->setAlignment(Qt::AlignCenter);
    QFont keyLabelFont;
    keyLabelFont.setPointSize(30);
    keyLabelFont.setWeight(QFont::DemiBold);
    mKeyLabel->setFont(keyLabelFont);
    mKeyLabel->setMinimumWidth(mKeyLabel->fontMetrics().horizontalAdvance("A#0") + 8);
    labelsLayout->addWidget(mKeyLabel);

    QHBoxLayout *frequencyLayout = new QHBoxLayout;
    frequencyLayout->setSpacing(4);
    labelsLayout->addLayout(frequencyLayout);
    frequencyLayout->addStretch();

    mFrequencyLabel = new QLabel("-");
    mFrequencyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    frequencyLayout->addWidget(mFrequencyLabel);

    QLabel *hzLabel = new QLabel(tr("Hz"));
    hzLabel->setObjectName("captionLabel");
    frequencyLayout->addWidget(hzLabel);
    hzLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    hzLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    frequencyLayout->addStretch();

    labelsLayout->addStretch();

    RecordingQualityBar *qualityBar = new RecordingQualityBar(this);
    mainLayout->addSpacing(6);
    mainLayout->addWidget(qualityBar, 0, Qt::AlignVCenter);

    // set whats this texts
    mKeyLabel->setWhatsThis(tr("This label displays the current selected key."));
    mKeyLabel->setToolTip(tr("The selected key. Use the arrow keys or click the keyboard to choose another one."));
    mFrequencyLabel->setWhatsThis(tr("This label shows the ground frequency of the selected key."));
    mFrequencyLabel->setToolTip(tr("Fundamental frequency of the selected key"));
    hzLabel->setWhatsThis(mFrequencyLabel->whatsThis());
}

void SignalAnalyzerGroupBox::setPaused(bool paused) {
    mStatusView->setPaused(paused);
}
