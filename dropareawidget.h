#ifndef DROPAREAWIDGET_H
#define DROPAREAWIDGET_H

#include <QWidget>
#include <QTreeWidget>
#include <QMenu>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include "DataManager.h"
#include <QDebug>
#include<QTextEdit>

enum UndoType { Drop, Delete, EditValue };
struct UndoAction
{
    UndoType type;
    QString parentPath;
    int index = -1;
    QStringList texts;
    QString oldValue;
    QString newValue;
};

class DropAreaWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DropAreaWidget(QWidget *parent = nullptr);

    void refreshJsonPreview();     // 刷新预览

public slots:
    void saveDropState(const QStringList&, QTreeWidgetItem*, int);

protected:
    bool eventFilter(QObject*, QEvent*) override;

private slots:
    void saveNodeValue();
    void deleteSelectedNode();
    void undoLastAction();
    void exportJson();

private:
    QString getItemPath(QTreeWidgetItem* item);
    QTreeWidgetItem* getItemByPath(const QString& path);
    void saveDeleteState(QTreeWidgetItem*);
    void saveEditState(QTreeWidgetItem*, const QString&, const QString&);
    void updateDataManagerByPath(const QString& path, const QString& value);

    QTreeWidget* m_tree;
    QLabel* m_nodeNameLabel;
    QLineEdit* m_valueEdit;
    QPushButton* m_saveBtn;
    QPushButton* m_exportBtn;
    QMenu* m_menu;
    QList<UndoAction> m_undoStack;

    QTextEdit* m_jsonPreviewEdit;  // 实时JSON预览

};

#endif // DROPAREAWIDGET_H
