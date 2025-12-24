#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QTabWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "models/User.h"

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

    User getLoggedInUser() const { return loggedInUser; }

signals:
    void loginSuccessful(const User &user);
    void registrationRequested(const QString &username,
                               const QString &firstName,
                               const QString &lastName,
                               const QString &password);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    void setupUI();
    void setupConnections();
    void clearRegistrationForm();
    void validateRegistrationForm();
    void loadSavedSettings();
    void saveSettings();

    QLineEdit *loginUsernameEdit;
    QLineEdit *loginPasswordEdit;
    QPushButton *loginButton;
    QLabel *loginErrorLabel;

    QLineEdit *regUsernameEdit;
    QLineEdit *regFirstNameEdit;
    QLineEdit *regLastNameEdit;
    QLineEdit *regPasswordEdit;
    QLineEdit *regConfirmPasswordEdit;
    QPushButton *registerButton;
    QLabel *regErrorLabel;

    User loggedInUser;
};

#endif // LOGINDIALOG_H
