#include "widget.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>
#include <QKeySequence>
#include <QDockWidget>
#include <QTreeView>


int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle(QStringLiteral("Visual Editor"));
    window.resize(800, 600);

    auto* canvas = new Widget;
    window.setCentralWidget(canvas);
    auto* objectsDock = new QDockWidget(QStringLiteral("Объекты"), &window);
    auto* objectsTree = new QTreeView(objectsDock);
    objectsDock->setWidget(objectsTree);
    window.addDockWidget(Qt::RightDockWidgetArea, objectsDock);
    canvas->attachObjectTree(*objectsTree);
    auto* fileMenu = window.menuBar()->addMenu(QStringLiteral("Файл"));

    auto* openAction = fileMenu->addAction(QStringLiteral("Открыть…"));
    QObject::connect(openAction, &QAction::triggered, canvas, &Widget::openScene);

    auto* saveAction = fileMenu->addAction(QStringLiteral("Сохранить…"));
    QObject::connect(saveAction, &QAction::triggered, canvas, &Widget::saveScene);

    auto* menu = window.menuBar()->addMenu(QStringLiteral("Инструменты"));
    auto* toolbar = window.addToolBar(QStringLiteral("Инструменты"));
    auto* tools = new QActionGroup(&window);
    tools->setExclusive(true);

    const auto addTool = [&](const QString& text, Widget::Tool tool) {
        auto* action = tools->addAction(text);
        action->setCheckable(true);

        menu->addAction(action);
        toolbar->addAction(action);

        QObject::connect(action, &QAction::triggered, canvas, [canvas, tool] {
            canvas->setTool(tool);
        });

        return action;
    };

    addTool(QStringLiteral("Выбор"), Widget::Tool::Select)->setChecked(true);
    addTool(QStringLiteral("Круг"), Widget::Tool::Circle);
    addTool(QStringLiteral("Прямоугольник"), Widget::Tool::Rectangle);
    addTool(QStringLiteral("Стрелка"), Widget::Tool::Arrow);
    auto* editMenu = window.menuBar()->addMenu(QStringLiteral("Правка"));
    auto* colorAction = editMenu->addAction(QStringLiteral("Цвет выделенных…"));
    colorAction->setShortcut(QKeySequence(Qt::Key_C));

    QObject::connect(colorAction, &QAction::triggered,
                     canvas, &Widget::chooseColor);

    auto* groupAction = editMenu->addAction(QStringLiteral("Сгруппировать"));
    QObject::connect(groupAction, &QAction::triggered,
                     canvas, &Widget::groupSelection);

    auto* ungroupAction = editMenu->addAction(QStringLiteral("Разгруппировать"));
    QObject::connect(ungroupAction, &QAction::triggered,
                     canvas, &Widget::ungroupSelection);


    window.show();
    return app.exec();
}
