#ifndef GENERATIONJSON_H
#define GENERATIONJSON_H

#include <QWidget>
#include"dragdroptreewidget.h"
#include"dropareawidget.h"
namespace Ui {
class generationJson;
}

class generationJson : public QWidget
{
    Q_OBJECT

public:
    explicit generationJson(QWidget *parent = nullptr);
    ~generationJson();

private:
    Ui::generationJson *ui;
};

#endif // GENERATIONJSON_H
