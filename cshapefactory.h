#ifndef CSHAPEFACTORY_H
#define CSHAPEFACTORY_H
#pragma once

#include <memory>

class CShape;
class QString;
class QTextStream;

class CShapeFactory
{
public:
    virtual ~CShapeFactory() = default;

    std::unique_ptr<CShape> readShape(QTextStream& in) const;

protected:
    virtual std::unique_ptr<CShape> createShape(const QString& type) const = 0;
};

#endif // CSHAPEFACTORY_H
