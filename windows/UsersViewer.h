#ifndef USERSVIEWER_H
#define USERSVIEWER_H

#include <QWidget>
#include "models/User.h"

class QTableWidget;
class QPushButton;
class QVBoxLayout;
class QComboBox;

class UsersViewer : public QWidget
{
    Q_OBJECT

public:
    explicit UsersViewer(const User &currentUser, QWidget *parent = nullptr);
    ~UsersViewer() {};

    void loadUsers();

signals:
    void usersUpdated();

private slots:
    void onDeleteUserClicked();
    void onSaveClicked();

private:
    void setupUI();
    void updateUserRole(const QString &username, UserRole newRole);
    bool deleteUser(const QString &username);
    UserRole getRoleFromComboBox(QComboBox *comboBox);

    User currentUser;
    QVBoxLayout *mainLayout;
    QTableWidget *usersTable;
    QPushButton *saveButton;
};

#endif // USERSVIEWER_H
