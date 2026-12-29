#include "cshapefactory.h"
#include "cshape.h"

std::unique_ptr<CShape> CShapeFactory::readShape(QTextStream& in) const
{
    QString type;
    in >> type;
    if (in.status() != QTextStream::Ok) {
        return {};
    }

    auto shape = createShape(type);
    if (!shape || !shape->load(in, *this)) {
        return {};
    }

    return shape;
}
