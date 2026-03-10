#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_generationJson = new generationJson(this);
    ui->gridLayout->addWidget(m_generationJson);
}

MainWindow::~MainWindow()
{
    delete ui;
}
