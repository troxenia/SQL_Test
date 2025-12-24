#include "UsersViewer.h"
#include <QVBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QComboBox>
#include <QMessageBox>
#include "database/DatabaseManager.h"

UsersViewer::UsersViewer(const User &currentUser, QWidget *parent)
    : QWidget(parent), currentUser(currentUser)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    usersTable = new QTableWidget();
    usersTable->setColumnCount(5);
    usersTable->setHorizontalHeaderLabels(
        QStringList() << "Username" << "Имя" << "Фамилия" << "Роль" << "Удалить");

    mainLayout->addWidget(usersTable);

    QPushButton *saveButton = new QPushButton("Сохранить");
    connect(saveButton, &QPushButton::clicked, this, &UsersViewer::onSaveClicked);
    mainLayout->addWidget(saveButton);

    loadUsers();
}

void UsersViewer::loadUsers()
{
    QVector<User> users = DatabaseManager::instance().getAllUsers();

    usersTable->setRowCount(0);

    for (int i = 0; i < users.size(); i++) {
        const User &user = users[i];
        usersTable->insertRow(i);

        QTableWidgetItem *usernameItem = new QTableWidgetItem(user.username);
        usernameItem->setFlags(Qt::ItemIsEnabled);
        usersTable->setItem(i, 0, usernameItem);

        QTableWidgetItem *firstNameItem = new QTableWidgetItem(user.firstName);
        firstNameItem->setFlags(Qt::ItemIsEnabled);
        usersTable->setItem(i, 1, firstNameItem);

        QTableWidgetItem *lastNameItem = new QTableWidgetItem(user.lastName);
        lastNameItem->setFlags(Qt::ItemIsEnabled);
        usersTable->setItem(i, 2, lastNameItem);

        if (user.username == currentUser.username) {
            QTableWidgetItem *roleItem = new QTableWidgetItem(
                user.role == UserRole::Admin ? "admin" :
                    user.role == UserRole::Teacher ? "teacher" :
                    user.role == UserRole::Student ? "student" : "disabled"
                );
            roleItem->setFlags(Qt::ItemIsEnabled);
            usersTable->setItem(i, 3, roleItem);
            usersTable->setItem(i, 4, new QTableWidgetItem("—"));
        } else {
            QComboBox *roleCombo = new QComboBox();
            roleCombo->addItem("admin", static_cast<int>(UserRole::Admin));
            roleCombo->addItem("teacher", static_cast<int>(UserRole::Teacher));
            roleCombo->addItem("student", static_cast<int>(UserRole::Student));
            roleCombo->addItem("disabled", static_cast<int>(UserRole::Disabled));
            int index = roleCombo->findData(static_cast<int>(user.role));
            if (index != -1) {
                roleCombo->setCurrentIndex(index);
            }
            roleCombo->setProperty("username", user.username);
            usersTable->setCellWidget(i, 3, roleCombo);

            QPushButton *deleteButton = new QPushButton("Удалить");
            deleteButton->setProperty("username", user.username);
            connect(deleteButton, &QPushButton::clicked, this, &UsersViewer::onDeleteUserClicked);
            usersTable->setCellWidget(i, 4, deleteButton);
        }
    }
}

void UsersViewer::onDeleteUserClicked()
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());
    if (!button) return;

    QString username = button->property("username").toString();

    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
                                                              "Удалить пользователя " + username + "?", QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteUser(username)) {
            loadUsers();
        }
    }
}

void UsersViewer::onSaveClicked()
{
    for (int i = 0; i < usersTable->rowCount(); i++) {
        QComboBox *combo = qobject_cast<QComboBox*>(usersTable->cellWidget(i, 3));
        if (combo) {
            QString username = combo->property("username").toString();
            if (username == currentUser.username) continue;
            UserRole role = static_cast<UserRole>(combo->currentData().toInt());
            DatabaseManager::instance().updateUserRole(username, role);
        }
    }
    QMessageBox::information(this, "Сохранено", "Изменения сохранены");
}
