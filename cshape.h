#ifndef CSHAPE_H
#define CSHAPE_H
#pragma once
#include <QRectF>
#include <QColor>
#include <QPainter>
#include <QPen>
#include <QTextStream>
#include <cmath>
#include <QtGlobal>
#include <QList>
#include <QObject>


class QPointF;
class CShapeFactory;
class CShapeMoveEvents : public QObject
{
    Q_OBJECT

signals:
    void moveRequested(QList<quint64>& pending);
};

class CShape
{
public:
    virtual ~CShape() = default;
    virtual void draw(QPainter& painter, bool highlighted) const = 0;
    virtual bool contains(const QPointF& point) const = 0;

    bool isSelected() const { return selected_; }
    void setSelected(bool selected) { selected_ = selected; }
    virtual QRectF bounds() const { return bounds_; }
    virtual void setBounds(const QRectF& bounds)
    {
        bounds_ = bounds;
    }

    static QRectF withOutlineMargin(const QRectF& bounds)
    {
        constexpr qreal margin = 1.0;
        return bounds.adjusted(-margin, -margin, margin, margin);
    }

    static bool fitsInside(const QRectF& candidate, const QRectF& workspace)
    {
        return candidate.isValid() && workspace.isValid()
        && workspace.contains(withOutlineMargin(candidate));
    }
    virtual QColor color() const { return color_; }
    virtual void setColor(const QColor& color) { color_ = color; }
    virtual bool meetsMinimumSize(const QRectF& candidate, qreal minimumExtent) const
    {
        return candidate.width() >= minimumExtent
               && candidate.height() >= minimumExtent;
    }
    virtual void save(QTextStream& out) const = 0;
    virtual bool load(QTextStream& in, const CShapeFactory& factory) = 0;
    CShape(const CShape&) = delete;
    CShape& operator=(const CShape&) = delete;

    quint64 id() const { return id_; }
    const CShapeMoveEvents& moveEvents() const { return moveEvents_; }

    void publishMoveRequest(QList<quint64>& pending)
    {
        emit moveEvents_.moveRequested(pending);
    }



protected:
    explicit CShape(const QRectF& bounds) : bounds_(bounds) {}

    void applyPen(QPainter& painter, bool highlighted) const
    {
        QPen pen(color());
        pen.setStyle(highlighted ? Qt::DashLine : Qt::SolidLine);
        painter.setPen(pen);
    }

    void saveGeometry(QTextStream& out, const char* type) const
    {
        const QRectF rect = bounds();

        out << type << ' '
            << rect.x() << ' ' << rect.y() << ' '
            << rect.width() << ' ' << rect.height() << ' '
            << color().name(QColor::HexArgb) << '\n';
    }

    bool loadGeometry(QTextStream& in, bool requireSquare)
    {
        qreal x = 0.0, y = 0.0, width = 0.0, height = 0.0;
        QString colorText;
        in >> x >> y >> width >> height >> colorText;

        if (in.status() != QTextStream::Ok
            || !std::isfinite(x) || !std::isfinite(y)
            || !std::isfinite(width) || !std::isfinite(height)
            || width <= 0.0 || height <= 0.0
            || (requireSquare && width != height)) {
            return false;
        }

        const QColor loadedColor = QColor::fromString(colorText);
        if (!loadedColor.isValid()) {
            return false;
        }

        setBounds(QRectF{x, y, width, height});
        setColor(loadedColor);
        return true;
    }

private:
    bool selected_ = false;
    QRectF bounds_;
    QColor color_{Qt::red};
    inline static quint64 nextId_ = 1;
    const quint64 id_ = nextId_++;
    CShapeMoveEvents moveEvents_;

};

#endif // CSHAPE_H
