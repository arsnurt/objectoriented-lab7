#include "widget.h"
#include "ccircle.h"
#include "crectangle.h"
#include <QMouseEvent>
#include <QPainter>
#include <QKeyEvent>
#include <QColorDialog>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QSaveFile>
#include <QTextStream>
#include <QStandardItemModel>
#include <QTreeView>
#include <QVariant>
#include <QItemSelectionModel>
#include <QSet>
#include <QLineF>

#include "ceditorshapefactory.h"
namespace {

QStandardItem* makeObjectItem(const CShape& shape)
{
    const auto* group = dynamic_cast<const CGroup*>(&shape);
    QString label = QStringLiteral("Фигура");

    if (group) {
        label = QStringLiteral("Группа");
    } else if (dynamic_cast<const CCircle*>(&shape)) {
        label = QStringLiteral("Круг");
    } else if (dynamic_cast<const CRectangle*>(&shape)) {
        label = QStringLiteral("Прямоугольник");
    }

    auto* item = new QStandardItem(label);
    item->setData(QVariant::fromValue(shape.id()), Qt::UserRole);

    if (group) {
        for (std::size_t i = 0; i < group->childCount(); ++i) {
            item->appendRow(makeObjectItem(group->childAt(i)));
        }
    }

    return item;
}

void collectSelectedIds(const CShape& shape, QSet<quint64>& ids)
{
    if (shape.isSelected()) {
        ids.insert(shape.id());
    }

    if (const auto* group = dynamic_cast<const CGroup*>(&shape)) {
        for (std::size_t i = 0; i < group->childCount(); ++i) {
            collectSelectedIds(group->childAt(i), ids);
        }
    }
}

void collectMatchingRows(const QStandardItem& parent,
                         const QSet<quint64>& ids,
                         QItemSelection& selection)
{
    for (int i = 0; i < parent.rowCount(); ++i) {
        const auto* item = parent.child(i);
        if (!item) {
            continue;
        }

        if (ids.contains(item->data(Qt::UserRole).toULongLong())) {
            selection.select(item->index(), item->index());
        }
        collectMatchingRows(*item, ids, selection);
    }
}

}

Widget::Widget(QWidget* parent)
    : QWidget(parent)
{
    resize(640, 480);
    setFocusPolicy(Qt::StrongFocus);

}

Widget::~Widget() = default;

void Widget::attachObjectTree(QTreeView& tree)
{
    objectTree_ = &tree;
    objectTreeModel_ = new QStandardItemModel(this);
    tree.setModel(objectTreeModel_);
    tree.setHeaderHidden(true);
    tree.setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(&scene_.storageEvents(), &CStorageEvents::selectionChanged,
            this, &Widget::syncTreeSelection);
    rebuildObjectTree();
    connect(&scene_.storageEvents(), &CStorageEvents::contentsChanged,
            this, &Widget::rebuildObjectTree);
    connect(&tree, &QTreeView::clicked, this,
            [this](const QModelIndex& index) {
                const quint64 id = index.data(Qt::UserRole).toULongLong();
                scene_.selectById(id);
                update();
            });
}

void Widget::syncTreeSelection()
{
    if (!objectTree_) {
        return;
    }

    QSet<quint64> selectedIds;
    for (std::size_t i = 0; i < scene_.size(); ++i) {
        collectSelectedIds(scene_.at(i), selectedIds);
    }

    QItemSelection matchingRows;
    collectMatchingRows(*objectTreeModel_->invisibleRootItem(),
                        selectedIds, matchingRows);


    objectTree_->selectionModel()->select(
        matchingRows, QItemSelectionModel::ClearAndSelect);
}

void Widget::rebuildObjectTree()
{
    if (!objectTreeModel_) {
        return;
    }

    objectTreeModel_->removeRows(0, objectTreeModel_->rowCount());

    for (std::size_t i = 0; i < scene_.size(); ++i) {
        objectTreeModel_->appendRow(makeObjectItem(scene_.at(i)));
    }
    syncTreeSelection();
}

void Widget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPointF click = event->position();
    const QRectF workspace{rect()};

    if (tool_ == Tool::Select) {
        const bool extend = event->modifiers().testFlag(Qt::ControlModifier);
        scene_.selectAt(click, extend);
    } else if (tool_ == Tool::Circle) {
        scene_.add(std::make_unique<CCircle>(click, 30.0), workspace);
    } else if (tool_ == Tool::Arrow) {
        const quint64 id = scene_.shapeIdAt(click);

        if (id == 0) {
            arrowSourceId_ = 0;
        } else if (arrowSourceId_ == 0) {
            arrowSourceId_ = id;
        } else {
            scene_.addArrow(arrowSourceId_, id);
            arrowSourceId_ = 0;
        }
    } else {
        scene_.add(std::make_unique<CRectangle>(click, 90.0, 50.0), workspace);
    }

    refreshCanvas();
}


void Widget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);

    for (std::size_t i = 0; i < scene_.size(); ++i) {
        const CShape& shape = scene_.at(i);
        shape.draw(painter, shape.isSelected());
    }

    QPen arrowPen(Qt::darkBlue);
    arrowPen.setWidth(2);
    painter.setPen(arrowPen);

    for (std::size_t i = 0; i < scene_.arrowCount(); ++i) {
        const CArrow& arrow = scene_.arrowAt(i);
        const auto* source = scene_.findById(arrow.sourceId);
        const auto* target = scene_.findById(arrow.targetId);
        if (!source || !target) {
            continue;
        }

        const QPointF from = source->bounds().center();
        const QPointF to = target->bounds().center();
        const qreal length = QLineF(from, to).length();
        if (length < 1.0) {
            continue;
        }

        const QPointF back = (from - to) / length;
        const QPointF side(-back.y(), back.x());
        const qreal head = qMin(qreal(12), length / 2);
        const QPointF base = to + back * head;

        painter.drawLine(from, to);
        painter.drawLine(to, base + side * (head / 2));
        painter.drawLine(to, base - side * (head / 2));
    }

}

void Widget::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        scene_.removeSelected();
        refreshCanvas();
        event->accept();
        return;
    }

    const int key = event->key();
    if (key == Qt::Key_Plus || key == Qt::Key_Equal || key == Qt::Key_Minus) {
        constexpr qreal scaleStep = 1.1;
        const qreal factor = (key == Qt::Key_Minus)
                                 ? 1.0 / scaleStep
                                 : scaleStep;

        if (scene_.scaleSelected(factor, QRectF{rect()})) {
            refreshCanvas();
        }

        event->accept();
        return;
    }

    constexpr qreal step = 5.0;
    QPointF delta;

    switch (event->key()) {
    case Qt::Key_Left:  delta = QPointF{-step, 0.0}; break;
    case Qt::Key_Right: delta = QPointF{step, 0.0};  break;
    case Qt::Key_Up:    delta = QPointF{0.0, -step}; break;
    case Qt::Key_Down:  delta = QPointF{0.0, step};  break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }

    if (scene_.moveSelected(delta, QRectF{rect()})) {
        refreshCanvas();
    }

    event->accept();
}


void Widget::refreshCanvas()
{
    setMinimumSize(scene_.minimumCanvasSize());
    update();
}
void Widget::chooseColor()
{
    const QColor initial = scene_.selectedColor();
    if (!initial.isValid()) {
        return;
    }

    const QColor color = QColorDialog::getColor(
        initial, this, QStringLiteral("Цвет выделенных фигур"));

    if (color.isValid()) {
        scene_.setSelectedColor(color);
        update();
    }
}

void Widget::groupSelection()
{
    if (scene_.groupSelected()) {
        refreshCanvas();
    }
}

void Widget::ungroupSelection()
{
    if (scene_.ungroupSelected()) {
        refreshCanvas();
    }
}

void Widget::saveScene()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("Сохранить сцену"),
        QString{}, QStringLiteral("Сцены (*.scene);;Все файлы (*)"));

    if (path.isEmpty()) {
        return;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Сохранение"),
                             file.errorString());
        return;
    }

    bool written = false;
    {
        QTextStream out(&file);
        scene_.save(out);
        out.flush();
        written = out.status() == QTextStream::Ok;
    }

    if (!written || !file.commit()) {
        QMessageBox::warning(this, QStringLiteral("Сохранение"),
                             QStringLiteral("Не удалось сохранить сцену."));
    }
}

void Widget::openScene()
{
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Открыть сцену"),
        QString{}, QStringLiteral("Сцены (*.scene);;Все файлы (*)"));

    if (path.isEmpty()) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Открытие"),
                             file.errorString());
        return;
    }

    QTextStream in(&file);
    const CEditorShapeFactory factory;
    const QRectF canvasLimit(0.0, 0.0, maximumWidth(), maximumHeight());

    if (!scene_.load(in, factory, canvasLimit)) {
        QMessageBox::warning(this, QStringLiteral("Открытие"),
                             QStringLiteral("Файл повреждён или формат не поддерживается."));
        return;
    }

    refreshCanvas();
}

