#ifndef DRAGDROPTREEWIDGET_H
#define DRAGDROPTREEWIDGET_H

#include <QTreeWidget>

class dragdroptreewidget : public QTreeWidget
{
    Q_OBJECT
public:
    explicit dragdroptreewidget(QWidget *parent = nullptr);

protected:
    void startDrag(Qt::DropActions) override;
    void dragMoveEvent(QDragMoveEvent*) override;
    void dropEvent(QDropEvent*) override;

private:
    void initTestData();
};

#endif // DRAGDROPTREEWIDGET_H
