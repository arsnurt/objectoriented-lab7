#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include "cscene.h"

#include <memory>
class QTreeView;
class QStandardItemModel;

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    enum class Tool { Select, Circle, Rectangle, Arrow };

    void setTool(Tool tool)
    {
        tool_ = tool;
        arrowSourceId_ = 0;
        update();
    }

    void chooseColor();
    void groupSelection();
    void ungroupSelection();
    void saveScene();
    void openScene();
    void attachObjectTree(QTreeView& tree);


    ~Widget() override;
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;


private:
    CScene scene_;
    Tool tool_ = Tool::Select;

    void refreshCanvas();
    QStandardItemModel* objectTreeModel_ = nullptr;
    void rebuildObjectTree();
    QTreeView* objectTree_ = nullptr;
    void syncTreeSelection();
    quint64 arrowSourceId_ = 0;
};
#endif // WIDGET_H
