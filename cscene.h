#ifndef CSCENE_H
#define CSCENE_H
#pragma once

#include "cshape.h"
#include "cstorage.h"
#include "cgroup.h"
#include "cshapefactory.h"
#include "carrow.h"

#include <cstddef>
#include <memory>
#include <utility>
#include <QSize>
#include <QtMath>
#include <algorithm>
#include <QLocale>
#include <limits>
#include <QList>
#include <QSet>
#include <QHash>

class CScene
{
public:
    void add(std::unique_ptr<CShape> shape, const QRectF& workspace)
    {
        if (CShape::fitsInside(shape->bounds(), workspace)) {
            shapes_.add(std::move(shape));
            shapes_.notifyContentsChanged();
        }
    }

    std::size_t size() const { return shapes_.size(); }

    const CShape& at(std::size_t index) const
    {
        return *shapes_.at(index);
    }

    void selectAt(const QPointF& point, bool extendSelection)
    {
        CShape* hit = findTopmost(point);

        if (extendSelection) {
            if (hit) {
                hit->setSelected(!hit->isSelected());
                shapes_.notifySelectionChanged();
            }
            return;
        }

        selectById(hit ? hit->id() : 0);
    }


    void removeSelected()
    {
        const auto oldSize = shapes_.size();
        shapes_.removeIf([](const auto& shape) {
            return shape->isSelected();
        });
        if (shapes_.size() != oldSize) {
            pruneArrowsWithoutEndpoints();
            shapes_.notifyContentsChanged();
        }
    }


    bool groupSelected()
    {
        std::size_t selectedCount = 0;
        for (std::size_t i = 0; i < size(); ++i) {
            if (at(i).isSelected()) {
                ++selectedCount;
            }
        }

        if (selectedCount < 2) {
            return false;
        }

        auto group = std::make_unique<CGroup>();

        for (std::size_t i = 0; i < shapes_.size();) {
            if (!shapes_.at(i)->isSelected()) {
                ++i;
                continue;
            }

            auto child = shapes_.takeAt(i);
            child->setSelected(false);
            group->addChild(std::move(child));
        }

        group->setSelected(true);
        shapes_.add(std::move(group));
        shapes_.notifyContentsChanged();
        return true;
    }

    bool ungroupSelected()
    {
        bool changed = false;
        CStorage<std::unique_ptr<CShape>> result;

        for (std::size_t i = 0; i < shapes_.size(); ++i) {
            auto& shape = shapes_.at(i);
            auto* group = shape->isSelected()
                              ? dynamic_cast<CGroup*>(shape.get())
                              : nullptr;

            if (!group) {
                result.add(std::move(shape));
                continue;
            }

            auto children = group->takeChildren();
            for (std::size_t j = 0; j < children.size(); ++j) {
                auto& child = children.at(j);
                child->setSelected(true);
                result.add(std::move(child));
            }
            changed = true;
        }

        shapes_.replaceItems(std::move(result));
        if (changed)
        {
            pruneArrowsWithoutEndpoints();
            shapes_.notifyContentsChanged();
        }
        return changed;
    }


    QColor selectedColor() const
    {
        for (std::size_t i = 0; i < size(); ++i) {
            if (at(i).isSelected()) {
                return at(i).color();
            }
        }
        return {};
    }

    void setSelectedColor(const QColor& color)
    {
        for (std::size_t i = 0; i < size(); ++i) {
            auto& shape = shapes_.at(i);
            if (shape->isSelected()) {
                shape->setColor(color);
            }
        }
    }

    QSize minimumCanvasSize() const
    {
        qreal right = 0.0;
        qreal bottom = 0.0;

        for (std::size_t i = 0; i < size(); ++i) {
            const QRectF bounds = CShape::withOutlineMargin(at(i).bounds());
            right = std::max(right, bounds.right());
            bottom = std::max(bottom, bounds.bottom());
        }

        return QSize{qCeil(right), qCeil(bottom)};
    }

    bool moveSelected(const QPointF& delta, const QRectF& workspace)
    {
        QList<quint64> pending;
        for (std::size_t i = 0; i < size(); ++i) {
            collectSelectedForMove(at(i), pending);
        }

        const auto targets = collectMoveTargets(std::move(pending));
        constexpr qreal minimumExtent = 8.0;

        for (const CShape* shape : targets) {
            const QRectF next = shape->bounds().translated(delta);
            if (!CShape::fitsInside(next, workspace)
                || !shape->meetsMinimumSize(next, minimumExtent)) {
                return false;
            }
        }

        for (CShape* shape : targets) {
            shape->setBounds(shape->bounds().translated(delta));
        }

        return !targets.isEmpty();
    }

    bool scaleSelected(qreal factor, const QRectF& workspace)
    {
        return changeSelectedBounds(workspace, [factor](const QRectF& bounds) {
            QRectF candidate(0.0, 0.0,
                             bounds.width() * factor,
                             bounds.height() * factor);
            candidate.moveCenter(bounds.center());
            return candidate;
        });
    }

    void save(QTextStream& out) const
    {
        out.setLocale(QLocale::c());
        out.setRealNumberPrecision(std::numeric_limits<qreal>::max_digits10);

        out << "scene 2\n" << static_cast<qulonglong>(size()) << '\n';

        QList<quint64> fileIds;
        for (std::size_t i = 0; i < size(); ++i) {
            at(i).save(out);
            collectFileOrder(at(i), fileIds);
        }

        out << "arrows " << static_cast<qulonglong>(arrows_.size()) << '\n';
        for (std::size_t i = 0; i < arrows_.size(); ++i) {
            const CArrow& arrow = arrows_.at(i);
            out << fileIds.indexOf(arrow.sourceId) << ' '
                << fileIds.indexOf(arrow.targetId) << '\n';
        }

    }
    bool load(QTextStream& in,
              const CShapeFactory& factory,
              const QRectF& canvasLimit)
    {
        in.setLocale(QLocale::c());

        QString signature;
        int version = 0;
        qlonglong count = 0;
        in >> signature >> version >> count;

        if (in.status() != QTextStream::Ok
            || signature != QStringLiteral("scene")
            || (version != 1 && version != 2)
            || count < 0) {
            return false;
        }

        CStorage<std::unique_ptr<CShape>> loaded;
        for (qlonglong i = 0; i < count; ++i) {
            auto shape = factory.readShape(in);
            if (!shape || !CShape::fitsInside(shape->bounds(), canvasLimit)) {
                return false;
            }
            loaded.add(std::move(shape));
        }
        QList<CArrow> restoredArrows;
        if (version == 2) {
            QList<quint64> fileIds;
            for (std::size_t i = 0; i < loaded.size(); ++i) {
                collectFileOrder(*loaded.at(i), fileIds);
            }

            if (!readFileArrows(in, fileIds, restoredArrows)) {
                return false;
            }
        }

        in.skipWhiteSpace();
        if (!in.atEnd()) {
            return false;
        }

        shapes_.replaceItems(std::move(loaded));
        arrows_.replaceItems(CStorage<CArrow>{});

        for (const CArrow& arrow : restoredArrows) {
            addArrow(arrow.sourceId, arrow.targetId);
        }

        shapes_.notifyContentsChanged();
        return true;
    }

    CStorageEvents& storageEvents()
    {
        return shapes_.events();
    }

    void selectById(quint64 id)
    {
        bool changed = false;

        for (std::size_t i = 0; i < shapes_.size(); ++i) {
            selectInSubtree(*shapes_.at(i), id, changed);
        }

        if (changed) {
            shapes_.notifySelectionChanged();
        }
    }

    const CShape* findById(quint64 id) const
    {
        for (std::size_t i = 0; i < size(); ++i) {
            if (const auto* found = findInSubtree(at(i), id)) {
                return found;
            }
        }

        return nullptr;
    }

    CShape* findById(quint64 id)
    {
        return const_cast<CShape*>(std::as_const(*this).findById(id));
    }

    quint64 shapeIdAt(const QPointF& point)
    {
        const CShape* hit = findTopmost(point);
        return hit ? hit->id() : 0;
    }

    bool addArrow(quint64 source, quint64 target)
    {
        const auto* sourceShape = findById(source);
        const auto* targetShape = findById(target);

        if (source == target || !sourceShape || !targetShape) {
            return false;
        }

        for (std::size_t i = 0; i < arrows_.size(); ++i) {
            const CArrow& arrow = arrows_.at(i);
            if (arrow.sourceId == source && arrow.targetId == target) {
                return false;
            }
        }

        const CArrow arrow{source, target};
        arrows_.add(arrow);

        QObject::connect(&sourceShape->moveEvents(),
                         &CShapeMoveEvents::moveRequested,
                         &targetShape->moveEvents(),
                         [arrow](QList<quint64>& pending) {
                             arrow.onMoveRequested(pending);
                         },
                         Qt::DirectConnection);

        return true;
    }
    std::size_t arrowCount() const { return arrows_.size(); }
    const CArrow& arrowAt(std::size_t i) const { return arrows_.at(i); }


private:
    template <typename Transform>
    bool changeSelectedBounds(const QRectF& workspace, Transform transform)
    {
        constexpr qreal minimumExtent = 8.0;
        bool hasSelection = false;

        for (std::size_t i = 0; i < size(); ++i) {
            const CShape& shape = at(i);
            if (!shape.isSelected()) {
                continue;
            }

            hasSelection = true;
            const QRectF candidate = transform(shape.bounds());

            if (!CShape::fitsInside(candidate, workspace)
                || !shape.meetsMinimumSize(candidate, minimumExtent)) {
                return false;
            }

        }

        if (!hasSelection) {
            return false;
        }

        for (std::size_t i = 0; i < size(); ++i) {
            auto& shape = shapes_.at(i);
            if (shape->isSelected()) {
                shape->setBounds(transform(shape->bounds()));
            }
        }

        return true;
    }

    CShape* findTopmost(const QPointF& point)
    {
        for (std::size_t n = shapes_.size(); n > 0; --n) {
            CShape* shape = shapes_.at(n - 1).get();
            if (shape->contains(point)) {
                return shape;
            }
        }
        return nullptr;
    }

    static void selectInSubtree(CShape& shape, quint64 id, bool& changed)
    {
        const bool selected = (shape.id() == id);
        if (shape.isSelected() != selected) {
            shape.setSelected(selected);
            changed = true;
        }

        if (auto* group = dynamic_cast<CGroup*>(&shape)) {
            for (std::size_t i = 0; i < group->childCount(); ++i) {
                selectInSubtree(group->childAt(i), id, changed);
            }
        }
    }

    static const CShape* findInSubtree(const CShape& shape, quint64 id)
    {
        if (shape.id() == id) {
            return &shape;
        }

        if (const auto* group = dynamic_cast<const CGroup*>(&shape)) {
            for (std::size_t i = 0; i < group->childCount(); ++i) {
                if (const auto* found = findInSubtree(group->childAt(i), id)) {
                    return found;
                }
            }
        }

        return nullptr;
    }

    QList<CShape*> collectMoveTargets(QList<quint64> pending)
    {
        QSet<quint64> seen;
        QList<CShape*> targets;

        for (qsizetype i = 0; i < pending.size(); ++i) {
            const quint64 id = pending.at(i);
            if (seen.contains(id)) {
                continue;
            }
            seen.insert(id);

            if (auto* shape = findById(id)) {
                if (const auto* group = dynamic_cast<const CGroup*>(shape)) {
                    for (std::size_t i = 0; i < group->childCount(); ++i) {
                        pending.append(group->childAt(i).id());
                    }
                } else {
                    targets.append(shape);
                }

                shape->publishMoveRequest(pending);
            }

        }

        return targets;
    }

    static void collectSelectedForMove(const CShape& shape,
                                       QList<quint64>& pending)
    {
        if (shape.isSelected()) {
            pending.append(shape.id());
            return;
        }

        if (const auto* group = dynamic_cast<const CGroup*>(&shape)) {
            for (std::size_t i = 0; i < group->childCount(); ++i) {
                collectSelectedForMove(group->childAt(i), pending);
            }
        }
    }
    void pruneArrowsWithoutEndpoints()
    {
        arrows_.removeIf([this](const CArrow& arrow) {
            return !findById(arrow.sourceId) || !findById(arrow.targetId);
        });
    }

    static void collectFileOrder(const CShape& shape, QList<quint64>& ids)
    {
        ids.append(shape.id());

        if (const auto* group = dynamic_cast<const CGroup*>(&shape)) {
            for (std::size_t i = 0; i < group->childCount(); ++i) {
                collectFileOrder(group->childAt(i), ids);
            }
        }
    }

    static bool readFileArrows(QTextStream& in,
                               const QList<quint64>& fileIds,
                               QList<CArrow>& restored)
    {
        QString tag;
        qlonglong count = 0;
        in >> tag >> count;
        if (in.status() != QTextStream::Ok
            || tag != QStringLiteral("arrows") || count < 0) {
            return false;
        }

        QHash<quint64, QSet<quint64>> seenTargets;
        for (qlonglong i = 0; i < count; ++i) {
            qlonglong from = 0;
            qlonglong to = 0;
            in >> from >> to;

            if (in.status() != QTextStream::Ok
                || from < 0 || from >= fileIds.size()
                || to < 0 || to >= fileIds.size()
                || from == to) {
                return false;
            }

            const quint64 source = fileIds.at(from);
            const quint64 target = fileIds.at(to);
            auto& targets = seenTargets[source];
            if (targets.contains(target)) {
                return false;
            }
            targets.insert(target);
            restored.append(CArrow{source, target});
        }

        return true;
    }


    CStorage<std::unique_ptr<CShape>> shapes_;
    CStorage<CArrow> arrows_;

};

#endif // CSCENE_H
