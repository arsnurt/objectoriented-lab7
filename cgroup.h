#ifndef CGROUP_H
#define CGROUP_H
#pragma once

#include "cshape.h"
#include "cstorage.h"

#include <memory>

class CGroup : public CShape
{
public:
    CGroup();

    void addChild(std::unique_ptr<CShape> child);
    void draw(QPainter& painter, bool highlighted) const override;
    bool contains(const QPointF& point) const override;
    QRectF bounds() const override;
    CStorage<std::unique_ptr<CShape>> takeChildren();
    void setBounds(const QRectF& next) override;
    bool meetsMinimumSize(const QRectF& candidate, qreal minimumExtent) const override;
    QColor color() const override;
    void setColor(const QColor& color) override;
    void save(QTextStream& out) const override;
    bool load(QTextStream& in, const CShapeFactory& factory) override;
    std::size_t childCount() const { return children_.size(); }
    const CShape& childAt(std::size_t i) const { return *children_.at(i); }
    CShape& childAt(std::size_t i) { return *children_.at(i); }



private:
    CStorage<std::unique_ptr<CShape>> children_;
    static QRectF mappedChildBounds(const QRectF& child,
                                    const QRectF& from,
                                    const QRectF& to);

};

#endif // CGROUP_H
