#include <QApplication>
#include <QMessageBox>
#include "interface/MainWindow.h"
#include "interface/LoginDialog.h"
#include "database/DatabaseManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName("BMSTU");
    QCoreApplication::setOrganizationDomain("www.bmstu.ru");
    QCoreApplication::setApplicationName("SQL Тесты");

    DatabaseManager &db = DatabaseManager::instance();
    if (!db.connectToServer("virtual.fn11.bmstu.ru", 5432, "fn11_student", "student", "bmstu")) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось подключиться к БД");
        return 1;
    }

    LoginDialog loginDialog;

    while (true) {
        if (loginDialog.exec() == QDialog::Accepted) {
            User user = loginDialog.getLoggedInUser();
            if (user.role != UserRole::Disabled) {
                MainWindow mainWindow(user);
                mainWindow.show();
                app.exec();
            }
        } else {
            break;
        }
    }

    return 0;
}
