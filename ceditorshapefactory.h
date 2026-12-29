#ifndef CEDITORSHAPEFACTORY_H
#define CEDITORSHAPEFACTORY_H
#pragma once

#include "cshapefactory.h"
#include "ccircle.h"
#include "crectangle.h"
#include "cgroup.h"

class CEditorShapeFactory : public CShapeFactory
{
protected:
    std::unique_ptr<CShape> createShape(const QString& type) const override
    {
        if (type == QStringLiteral("circle")) {
            return std::make_unique<CCircle>(QPointF{}, 1.0);
        }
        if (type == QStringLiteral("rectangle")) {
            return std::make_unique<CRectangle>(QPointF{}, 1.0, 1.0);
        }
        if (type == QStringLiteral("group")) {
            return std::make_unique<CGroup>();
        }
        return {};
    }
};

#endif // CEDITORSHAPEFACTORY_H
