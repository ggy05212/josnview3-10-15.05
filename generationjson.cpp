#include "generationjson.h"
#include "ui_generationjson.h"

generationJson::generationJson(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::generationJson)
{
    ui->setupUi(this);
}

generationJson::~generationJson()
{
    delete ui;
}
