#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "models/User.h"
#include "BaseInterface.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const User &user, QWidget *parent = nullptr);

private:
    User currentUser;
    BaseInterface *currentInterface;
};

#endif // MAINWINDOW_H
