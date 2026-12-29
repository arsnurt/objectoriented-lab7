#ifndef CCIRCLE_H
#define CCIRCLE_H
#pragma once

#include "cshape.h"

#include <QPainter>
#include <QPointF>

class CCircle : public CShape
{
public:
    CCircle(QPointF center, qreal radius)
        : CShape(QRectF{center.x() - radius, center.y() - radius,
                        2.0 * radius, 2.0 * radius})
    {
    }

    void draw(QPainter& painter, bool highlighted) const override
    {
        applyPen(painter, highlighted);
        painter.drawEllipse(bounds());
    }

    bool contains(const QPointF& point) const override
    {
        const QPointF delta = point - bounds().center();
        const qreal radius = bounds().width() / 2.0;

        return delta.x() * delta.x() + delta.y() * delta.y()
               <= radius * radius;
    }
    void save(QTextStream& out) const override
    {
        saveGeometry(out, "circle");
    }
    bool load(QTextStream& in, const CShapeFactory&) override
    {
        return loadGeometry(in, true);
    }

};


#endif // CCIRCLE_H
