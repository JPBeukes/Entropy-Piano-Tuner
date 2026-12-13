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

#ifndef HEADERWIDGETS_H
#define HEADERWIDGETS_H

#include <QAbstractButton>
#include <QAction>
#include <QHBoxLayout>
#include <QList>
#include <QWidget>

///////////////////////////////////////////////////////////////////////////////
/// Geometry shared by everything in the head of the main window.
///
/// The head is a band in the colour of the title bar. All tabs stand on the
/// upper edge of the page below. A tab that is not selected is TAB_HEIGHT
/// high. The selected tab is taller by TAB_RISE and reaches down over the
/// edge of the page, which joins the two.
///////////////////////////////////////////////////////////////////////////////
namespace Header {
const int TAB_HEIGHT = 52;
const int TAB_RISE = 6;
const int EDGE = 1;                                         ///< The line along the top of the page
const int HEIGHT = TAB_HEIGHT + TAB_RISE + EDGE;            ///< Height of the whole head
const int RADIUS = 8;
const int PAGE_RADIUS = 12;                                 ///< Round corner of the page at the top left

/// Paint the body of a tab into a widget of Header::HEIGHT.
void paintTab(QPainter &p, const QRectF &rect, bool selected, bool hovered);
}

///////////////////////////////////////////////////////////////////////////////
/// \brief The band with the tools on the left and the steps on the right.
///////////////////////////////////////////////////////////////////////////////
class HeaderBar : public QWidget
{
public:
    explicit HeaderBar(QWidget *parent = nullptr);
    QHBoxLayout *layout() const {return mLayout;}

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QHBoxLayout *mLayout;
};

///////////////////////////////////////////////////////////////////////////////
/// \brief A tool in the head of the window: a symbol with its name below.
///
/// The button shows and triggers an action. A plain button has no frame. A
/// tab is drawn like the tabs of the steps; it is selected while its action
/// is checked (the tutorial).
///////////////////////////////////////////////////////////////////////////////
class HeaderToolButton : public QAbstractButton
{
public:
    enum Kind {PLAIN, TAB};

    HeaderToolButton(QAction *action, Kind kind, QWidget *parent = nullptr);

    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override {return sizeHint();}

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QFont labelFont() const;

    QAction *mAction;
    const Kind mKind;
    bool mHovered = false;
};

///////////////////////////////////////////////////////////////////////////////
/// \brief Tabs that stand side by side and share the line between them.
///////////////////////////////////////////////////////////////////////////////
class JoinedTabs : public QWidget
{
public:
    explicit JoinedTabs(QWidget *parent = nullptr);
    void addTab(QWidget *tab);

    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override {return sizeHint();}

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QList<QWidget*> mTabs;
};

///////////////////////////////////////////////////////////////////////////////
/// \brief The arrow between two steps.
///////////////////////////////////////////////////////////////////////////////
class StepArrow : public QWidget
{
public:
    explicit StepArrow(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

///////////////////////////////////////////////////////////////////////////////
/// \brief The page in front of the band. Its top left corner is round.
///////////////////////////////////////////////////////////////////////////////
class PageFrame : public QWidget
{
public:
    explicit PageFrame(QWidget *parent = nullptr);

    /// The tutorial is shown on a page in the colour of the cards.
    void setCardColored(bool cardColored);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool mCardColored = false;
};

#endif // HEADERWIDGETS_H
