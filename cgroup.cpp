#include "cgroup.h"
#include "cshapefactory.h"
#include <cstddef>
#include <utility>

CGroup::CGroup()
    : CShape(QRectF{})
{
}

void CGroup::addChild(std::unique_ptr<CShape> child)
{
    children_.add(std::move(child));
}

void CGroup::draw(QPainter& painter, bool highlighted) const
{
    for (std::size_t i = 0; i < children_.size(); ++i) {
        const auto& child = children_.at(i);
        child->draw(painter, highlighted || child->isSelected());
    }
}

bool CGroup::contains(const QPointF& point) const
{
    for (std::size_t i = 0; i < children_.size(); ++i) {
        if (children_.at(i)->contains(point)) {
            return true;
        }
    }

    return false;
}

QRectF CGroup::bounds() const
{
    if (children_.size() == 0) {
        return {};
    }

    QRectF result = children_.at(0)->bounds();

    for (std::size_t i = 1; i < children_.size(); ++i) {
        result = result.united(children_.at(i)->bounds());
    }

    return result;
}

CStorage<std::unique_ptr<CShape>> CGroup::takeChildren()
{
    return std::exchange(children_, {});
}

QRectF CGroup::mappedChildBounds(const QRectF& child,
                                 const QRectF& from,
                                 const QRectF& to)
{
    const qreal factor = to.width() / from.width();
    const QPointF offset = child.center() - from.center();

    QRectF result{QPointF{}, child.size() * factor};
    result.moveCenter(to.center() + offset * factor);
    return result;
}

void CGroup::setBounds(const QRectF& next)
{
    const QRectF previous = bounds();

    if (!previous.isValid() || !next.isValid()) {
        return;
    }

    for (std::size_t i = 0; i < children_.size(); ++i) {
        auto& child = children_.at(i);
        child->setBounds(mappedChildBounds(child->bounds(), previous, next));
    }
}

bool CGroup::meetsMinimumSize(const QRectF& candidate,
                              qreal minimumExtent) const
{
    const QRectF previous = bounds();

    if (!previous.isValid()
        || !CShape::meetsMinimumSize(candidate, minimumExtent)) {
        return false;
    }

    for (std::size_t i = 0; i < children_.size(); ++i) {
        const auto& child = children_.at(i);
        const QRectF next = mappedChildBounds(child->bounds(), previous, candidate);

        if (!child->meetsMinimumSize(next, minimumExtent)) {
            return false;
        }
    }

    return true;
}
QColor CGroup::color() const
{
    if (children_.size() == 0) {
        return {};
    }

    return children_.at(0)->color();
}

void CGroup::setColor(const QColor& color)
{
    for (std::size_t i = 0; i < children_.size(); ++i) {
        children_.at(i)->setColor(color);
    }
}
void CGroup::save(QTextStream& out) const
{
    out << "group " << static_cast<qulonglong>(children_.size()) << '\n';

    for (std::size_t i = 0; i < children_.size(); ++i) {
        children_.at(i)->save(out);
    }
}
bool CGroup::load(QTextStream& in, const CShapeFactory& factory)
{
    qlonglong count = 0;
    in >> count;

    if (in.status() != QTextStream::Ok || count < 1) {
        return false;
    }

    CStorage<std::unique_ptr<CShape>> loaded;
    for (qlonglong i = 0; i < count; ++i) {
        auto child = factory.readShape(in);
        if (!child) {
            return false;
        }
        loaded.add(std::move(child));
    }

    children_ = std::move(loaded);
    return true;
}

