#include "MainWindow.h"
#include "AdminInterface.h"
#include "TeacherInterface.h"
#include "StudentInterface.h"
#include "EmptyInterface.h"

MainWindow::MainWindow(const User &user, QWidget *parent)
    : QMainWindow(parent), currentUser(user)
{
    setWindowTitle("SQL Тесты");
    resize(1000, 600);

    switch (currentUser.role) {
    case UserRole::Admin:
        currentInterface = new AdminInterface(currentUser, this);
        setWindowTitle("SQL Тесты - Администратор");
        break;
    case UserRole::Teacher:
        currentInterface = new TeacherInterface(currentUser, this);
        setWindowTitle("SQL Тесты - Преподаватель");
        break;
    case UserRole::Student:
        currentInterface = new StudentInterface(currentUser, this);
        setWindowTitle("SQL Тесты - Студент");
        break;
    default:
        currentInterface = new EmptyInterface(currentUser, this);
        setWindowTitle("SQL Тесты - Неизвестная роль");
        break;
    }

    connect(currentInterface, &BaseInterface::logoutRequested, this, &MainWindow::close);

    setCentralWidget(currentInterface);
}
