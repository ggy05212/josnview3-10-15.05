#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include"generationjson.h"
namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    generationJson* m_generationJson;
};

#endif // MAINWINDOW_H
