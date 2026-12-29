#ifndef CRECTANGLE_H
#define CRECTANGLE_H
#pragma once

#include "cshape.h"

#include <QPainter>
#include <QPointF>
#include <QRectF>

class CRectangle : public CShape
{
public:
    CRectangle(const QPointF& center, qreal width, qreal height)
        : CShape(QRectF{center.x() - width / 2.0,
                        center.y() - height / 2.0,
                        width, height})
    {
    }

    void draw(QPainter& painter, bool highlighted) const override
    {
        applyPen(painter, highlighted);

        painter.drawRect(bounds());
    }

    bool contains(const QPointF& point) const override
    {
        return bounds().contains(point);
    }
    void save(QTextStream& out) const override
    {
        saveGeometry(out, "rectangle");
    }
    bool load(QTextStream& in, const CShapeFactory&) override
    {
        return loadGeometry(in, false);
    }
};


#endif // CRECTANGLE_H
