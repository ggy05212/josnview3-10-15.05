/********************************************************************************
** Form generated from reading UI file 'generationjson.ui'
**
** Created by: Qt User Interface Compiler version 5.12.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_GENERATIONJSON_H
#define UI_GENERATIONJSON_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QWidget>
#include <dragdroptreewidget.h>
#include <dropareawidget.h>

QT_BEGIN_NAMESPACE

class Ui_generationJson
{
public:
    dragdroptreewidget *treeWidget;
    DropAreaWidget *widget;

    void setupUi(QWidget *generationJson)
    {
        if (generationJson->objectName().isEmpty())
            generationJson->setObjectName(QString::fromUtf8("generationJson"));
        generationJson->resize(1178, 609);
        treeWidget = new dragdroptreewidget(generationJson);
        QTreeWidgetItem *__qtreewidgetitem = new QTreeWidgetItem();
        __qtreewidgetitem->setText(0, QString::fromUtf8("1"));
        treeWidget->setHeaderItem(__qtreewidgetitem);
        treeWidget->setObjectName(QString::fromUtf8("treeWidget"));
        treeWidget->setGeometry(QRect(10, 40, 451, 192));
        widget = new DropAreaWidget(generationJson);
        widget->setObjectName(QString::fromUtf8("widget"));
        widget->setEnabled(true);
        widget->setGeometry(QRect(10, 249, 441, 331));
        widget->setMinimumSize(QSize(0, 200));

        retranslateUi(generationJson);

        QMetaObject::connectSlotsByName(generationJson);
    } // setupUi

    void retranslateUi(QWidget *generationJson)
    {
        generationJson->setWindowTitle(QApplication::translate("generationJson", "Form", nullptr));
    } // retranslateUi

};

namespace Ui {
    class generationJson: public Ui_generationJson {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_GENERATIONJSON_H
