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

#include "graphicsviewadapterforqt.h"

#include "graphicsitemforqt.h"
#include "../core/drawers/drawerbase.h"
#include "../core/system/eptexception.h"
#include "../core/math/mathtools.h"
#include "theme.h"

//-----------------------------------------------------------------------------
//                              Constructor
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Constructor.
/// \param parent : The parent widget
/// \param drawer : The drawer that draws into this graphics view
/// \param sceneRect : The scene rectange for QGraphicsView
///
///////////////////////////////////////////////////////////////////////////////

GraphicsViewAdapterForQt::GraphicsViewAdapterForQt (QWidget *parent,
                                                    DrawerBase *drawer,
                                                    QRectF sceneRect)
    : QGraphicsView(parent),
      GraphicsViewAdapter(),
      mDrawer(drawer),
      mScene(sceneRect),
      mSceneRect(sceneRect)
{
    setScene(&mScene);

    // antialiasing for nice lines
    setRenderHints(QPainter::Antialiasing |
                   QPainter::SmoothPixmapTransform |
                   QPainter::HighQualityAntialiasing);

    // the colours live in the items of the scene, draw them again if they change
    QObject::connect(Theme::Notifier::instance(), &Theme::Notifier::changed, this, [this]() {
        mDrawer->redraw(true);
    });
}


//-----------------------------------------------------------------------------
//                                Destructor
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Destructor, removing all graphics items from the list
///////////////////////////////////////////////////////////////////////////////

GraphicsViewAdapterForQt::~GraphicsViewAdapterForQt()
{
    // upon delete the QGraphicItems may not be deleted,
    // this was already done by the QGraphicsView
    for (GraphicsItem *item : getGraphicItems())
    {
        // so set them to 0
        static_cast<GraphicsItemForQt*>(item)->setItem(nullptr);
    }
}


//-----------------------------------------------------------------------------
//                        Modify the scene rectangle
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Setter function for the scene rectangle.
/// \param rect : The new scene rect of QGraphicsView
///
/// Changing the scene rect will also force the drawer to redraw.
///////////////////////////////////////////////////////////////////////////////

void GraphicsViewAdapterForQt::setSceneRect(const QRectF &rect)
{
    mSceneRect = rect;
    mDrawer->redraw(true);  // force redraw
}


//-----------------------------------------------------------------------------
//                              Show the scene
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Show the scene (reimplemented show event).
/// \param event : The QShowEvent event
///
/// This function fits the mSceneRect into the view of the QGraphicsViewer.
///////////////////////////////////////////////////////////////////////////////

void GraphicsViewAdapterForQt::showEvent(QShowEvent *event)
{
    fitInView(mScene.sceneRect());
    QGraphicsView::showEvent(event);
}


//-----------------------------------------------------------------------------
//                            Resize the scene
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Resize the scene (reimplemented resize event).
/// \param event : The QResizeEvent event
///
/// This function resizes the existing mSceneRect in the QGraphicsViewer.
///////////////////////////////////////////////////////////////////////////////

void GraphicsViewAdapterForQt::resizeEvent(QResizeEvent *event)
{
    fitInView(mScene.sceneRect());
    QGraphicsView::resizeEvent(event);
}


//-----------------------------------------------------------------------------
//                              Clear the scene
//-----------------------------------------------------------------------------

///////////////////////////////////////////////////////////////////////////////
/// \brief Clear the scene.
///
/// This function clears the QGraphicsScene and calls
/// GraphicsViewAdapter::clear()
///////////////////////////////////////////////////////////////////////////////

void GraphicsViewAdapterForQt::clear()
{
    GraphicsViewAdapter::clear();
    mScene.clear();
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

GraphicsItem *GraphicsViewAdapterForQt::drawLine(double x1, double y1, double x2, double y2, PenType pen) {
    if (x1 < 0 || x1 > 1) {return nullptr;}
    if (y1 < 0 || y1 > 1) {return nullptr;}
    if (x2 < 0 || x2 > 1) {return nullptr;}
    if (y2 < 0 || y2 > 1) {return nullptr;}
    QGraphicsLineItem *line(mScene.addLine(convertRelToAbsLine(0, 0, x2 - x1, y2 - y1), getPen(pen)));
    line->setPos(convertRelToAbs(QPointF(x1, y1)));
    return new GraphicsItemForQt(this, line);
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

GraphicsItem *GraphicsViewAdapterForQt::drawChart(const std::vector<Point> &points, PenType pen) {
    if (points.size() <= 1) {
        return nullptr;
    }

    QPainterPath path;
    size_t firstValidPointIndex = 0;
    for (; firstValidPointIndex < points.size(); firstValidPointIndex++) {
        if (points[firstValidPointIndex].x < 0 || points[firstValidPointIndex].x > 1) {continue;}
        if (points[firstValidPointIndex].y < 0 || points[firstValidPointIndex].y > 1) {continue;}
        path.moveTo(convertRelToAbs(QPointF(points[firstValidPointIndex].x, points[firstValidPointIndex].y)));
        break;
    }
    for (size_t i = firstValidPointIndex; i < points.size(); i++) {
        if (points[i].x < 0 || points[i].x > 1) {continue;}
        if (points[i].y < 0 || points[i].y > 1) {continue;}
        path.lineTo(convertRelToAbs(QPointF(points[i].x, points[i].y)));
    }

    return new GraphicsItemForQt(this, mScene.addPath(path, getPen(pen)));
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

GraphicsItem* GraphicsViewAdapterForQt::drawFilledRect(double x, double y, double w, double h, PenType pen, FillTypes fill)
{
    if (x < 0 || x > 1) {return nullptr;}
    if (y < 0 || y > 1) {return nullptr;}
    if (x + w > 1) {return nullptr;}
    if (y + h > 1) {return nullptr;}
    return new GraphicsItemForQt(this,
                                 mScene.addRect(QRectF(convertRelToAbs(QPointF(x, y)),
                                                       convertRelToAbs(QSizeF(w, h))),
                                                getPen(pen),
                                                getFill(fill)));
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QPen GraphicsViewAdapterForQt::getPen(PenType penType, bool cosmetic) const {
    QPen pen;

    // The names of the pens date from the light colour scheme. They are mapped
    // to colours of equal meaning and contrast on the dark background.
    switch (penType) {
    case PEN_THIN_BLACK:
        pen = QPen(QBrush(Theme::text()), 1);
        break;
    case PEN_MEDIUM_BLACK:
        pen = QPen(QBrush(Theme::text()), 2);
        break;
    case PEN_THIN_VERY_LIGHT_GRAY:
        pen = QPen(QBrush(Theme::gridFaint()), 1);
        break;
    case PEN_THIN_LIGHT_GRAY:
        pen = QPen(QBrush(Theme::gridStrong().darker(130)), 1);
        break;
    case PEN_MEDIUM_LIGHT_GRAY:
        pen = QPen(QBrush(Theme::gridStrong().darker(130)), 2);
        break;
    case PEN_THIN_DARK_GRAY:
        pen = QPen(QBrush(Theme::grid()), 1);
        break;
    case PEN_MEDIUM_DARK_GRAY:
        pen = QPen(QBrush(Theme::gridStrong()), 2);
        break;
    case PEN_MEDIUM_GRAY:
        pen = QPen(QBrush(Theme::textMuted()), 2);
        break;
    case PEN_MEDIUM_DARK_GREEN:
        pen = QPen(QBrush(Theme::good()), 2);
        break;
    case PEN_THIN_CYAN:
        pen = QPen(QBrush(QColor(0x4f, 0xd6, 0xe0)), 1);
        break;
    case PEN_MEDIUM_CYAN:
        pen = QPen(QBrush(QColor(0x4f, 0xd6, 0xe0)), 2);
        break;
    case PEN_MEDIUM_ORANGE:
        pen = QPen(QBrush(Theme::warn()), 2);
        break;
    case PEN_MEDIUM_MAGENTA:
        pen = QPen(QBrush(Theme::overpull()), 2);
        break;
    case PEN_THIN_MAGENTA:
        pen = QPen(QBrush(Theme::overpull()), 1);
        break;
    case PEN_THIN_RED:
        pen = QPen(QBrush(Theme::bad()), 1);
        break;
    case PEN_MEDIUM_RED:
        pen = QPen(QBrush(Theme::bad()), 2);
        break;
    case PEN_THIN_BLUE:
        pen = QPen(QBrush(Theme::info()), 1.5);
        break;
    case PEN_THIN_TRANSPARENT:
        pen = QPen(QBrush(Qt::transparent), 1);
        break;
    }

    pen.setCosmetic(cosmetic);

    return pen;
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QBrush GraphicsViewAdapterForQt::getFill(FillTypes fill) const {
    switch (fill) {
    case FILL_TRANSPARENT:
        return QBrush(Qt::transparent);
    case FILL_LIGHT_GRAY: {
        // column of the selected key
        QColor c(Theme::accent());
        c.setAlpha(46);
        return QBrush(c);
    }
    case FILL_RED:
        return QBrush(Theme::bad());
    case FILL_ORANGE:
        return QBrush(Theme::warn());
    case FILL_GREEN:
        return QBrush(Theme::good());
    case FILL_LIGHT_GREEN: {
        // band of tolerated deviation
        QColor c(Theme::good());
        c.setAlpha(50);
        return QBrush(c);
    }
    case FILL_BLUE:
        return QBrush(Theme::info());
    }

    return QBrush();
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QPointF GraphicsViewAdapterForQt::convertRelToAbs(const QPointF &p) const {
    return QPointF(p.x() * mSceneRect.width(), p.y() * mSceneRect.height());
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QSizeF GraphicsViewAdapterForQt::convertRelToAbs(const QSizeF &s) const {
    return QSizeF(s.width() * mSceneRect.width(), s.height() * mSceneRect.height());
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QLineF GraphicsViewAdapterForQt::convertRelToAbsLine(qreal x1, qreal y1, qreal x2, qreal y2) const {
    return QLineF(x1 * mSceneRect.width(),
                 y1 * mSceneRect.height(),
                 x2 * mSceneRect.width(),
                 y2 * mSceneRect.height());
}

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------

QPointF GraphicsViewAdapterForQt::convertAbsToRel(const QPointF &p) const {
    return QPointF(p.x() / mSceneRect.width(), p.y() / mSceneRect.height());
}
