#include "LoginDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QPushButton>
#include <QLabel>
#include <QSettings>
#include "database/DatabaseManager.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
    setupConnections();

    setWindowTitle("SQL Тесты - Вход");
    setModal(true);
    resize(400, 400);

    loadSavedSettings();
}

void LoginDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QGroupBox *loginGroup = new QGroupBox("Вход");
    QVBoxLayout *loginGroupLayout = new QVBoxLayout(loginGroup);

    QFormLayout *loginForm = new QFormLayout();
    loginUsernameEdit = new QLineEdit();
    loginPasswordEdit = new QLineEdit();
    loginPasswordEdit->setEchoMode(QLineEdit::Password);

    loginForm->addRow("Имя пользователя:", loginUsernameEdit);
    loginForm->addRow("Пароль:", loginPasswordEdit);

    loginButton = new QPushButton("Войти");
    loginErrorLabel = new QLabel();
    loginErrorLabel->setStyleSheet("color: red;");
    loginErrorLabel->setVisible(false);

    loginGroupLayout->addLayout(loginForm);
    loginGroupLayout->addWidget(loginErrorLabel);
    loginGroupLayout->addWidget(loginButton);

    QGroupBox *registerGroup = new QGroupBox("Регистрация");
    QVBoxLayout *registerGroupLayout = new QVBoxLayout(registerGroup);

    QFormLayout *registerForm = new QFormLayout();
    regUsernameEdit = new QLineEdit();
    regFirstNameEdit = new QLineEdit();
    regLastNameEdit = new QLineEdit();
    regPasswordEdit = new QLineEdit();
    regPasswordEdit->setEchoMode(QLineEdit::Password);
    regConfirmPasswordEdit = new QLineEdit();
    regConfirmPasswordEdit->setEchoMode(QLineEdit::Password);

    registerForm->addRow("Имя пользователя:", regUsernameEdit);
    registerForm->addRow("Имя:", regFirstNameEdit);
    registerForm->addRow("Фамилия:", regLastNameEdit);
    registerForm->addRow("Пароль:", regPasswordEdit);
    registerForm->addRow("Подтвердите пароль:", regConfirmPasswordEdit);

    registerButton = new QPushButton("Зарегистрироваться");
    registerButton->setEnabled(false);
    regErrorLabel = new QLabel();
    regErrorLabel->setStyleSheet("color: red;");
    regErrorLabel->setVisible(false);

    registerGroupLayout->addLayout(registerForm);
    registerGroupLayout->addWidget(regErrorLabel);
    registerGroupLayout->addWidget(registerButton);

    mainLayout->addWidget(loginGroup);
    mainLayout->addWidget(registerGroup);
}

void LoginDialog::setupConnections()
{
    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::onRegisterClicked);

    connect(regUsernameEdit, &QLineEdit::textChanged, this, &LoginDialog::validateRegistrationForm);
    connect(regFirstNameEdit, &QLineEdit::textChanged, this, &LoginDialog::validateRegistrationForm);
    connect(regLastNameEdit, &QLineEdit::textChanged, this, &LoginDialog::validateRegistrationForm);
    connect(regPasswordEdit, &QLineEdit::textChanged, this, &LoginDialog::validateRegistrationForm);
    connect(regConfirmPasswordEdit, &QLineEdit::textChanged, this, &LoginDialog::validateRegistrationForm);
}

void LoginDialog::onLoginClicked()
{
    QString username = loginUsernameEdit->text().trimmed();
    QString password = loginPasswordEdit->text();

    if (username.isEmpty() || password.isEmpty())
    {
        loginErrorLabel->setText("Заполните все поля");
        loginErrorLabel->setVisible(true);
        return;
    }

    DatabaseManager &db = DatabaseManager::instance();
    User user = db.authenticate(username, password);

    if (user.username.isEmpty())
    {
        loginErrorLabel->setText("Неверное имя пользователя или пароль");
        loginErrorLabel->setVisible(true);
        return;
    }

    if (user.role == UserRole::Disabled)
    {
        loginErrorLabel->setText("Аккаунт отключен. Обратитесь к администратору.");
        loginErrorLabel->setVisible(true);
        return;
    }

    loginErrorLabel->setVisible(false);

    loggedInUser = user;
    emit loginSuccessful(user);
    saveSettings();
    accept();
}

void LoginDialog::validateRegistrationForm()
{
    QString username = regUsernameEdit->text().trimmed();
    QString firstName = regFirstNameEdit->text().trimmed();
    QString lastName = regLastNameEdit->text().trimmed();
    QString password = regPasswordEdit->text();
    QString confirmPassword = regConfirmPasswordEdit->text();

    bool isValid = true;
    QString errorText;

    if (username.isEmpty() || username.length() > 20)
    {
        isValid = false;
        errorText = "Имя пользователя должно быть от 1 до 20 символов";
    }
    else if (firstName.isEmpty() || firstName.length() > 20)
    {
        isValid = false;
        errorText = "Имя должно быть от 1 до 20 символов";
    }
    else if (lastName.isEmpty() || lastName.length() > 20)
    {
        isValid = false;
        errorText = "Фамилия должна быть от 1 до 20 символов";
    }
    else if (password.length() < 6)
    {
        isValid = false;
        errorText = "Пароль должен содержать минимум 6 символов";
    }
    else if (password != confirmPassword)
    {
        isValid = false;
        errorText = "Пароли не совпадают";
    }

    registerButton->setEnabled(isValid);
    if (!isValid)
    {
        regErrorLabel->setText(errorText);
        regErrorLabel->setVisible(true);
    }
    else
    {
        regErrorLabel->setVisible(false);
    }
}

void LoginDialog::onRegisterClicked()
{
    QString username = regUsernameEdit->text().trimmed();
    QString firstName = regFirstNameEdit->text().trimmed();
    QString lastName = regLastNameEdit->text().trimmed();
    QString password = regPasswordEdit->text();
    QString confirmPassword = regConfirmPasswordEdit->text();

    if (username.isEmpty() || firstName.isEmpty() || lastName.isEmpty() ||
        password.isEmpty() || confirmPassword.isEmpty())
    {
        regErrorLabel->setText("Заполните все поля");
        regErrorLabel->setVisible(true);
        return;
    }

    if (password.length() < 6)
    {
        regErrorLabel->setText("Пароль должен содержать минимум 6 символов");
        regErrorLabel->setVisible(true);
        return;
    }

    if (password != confirmPassword)
    {
        regErrorLabel->setText("Пароли не совпадают");
        regErrorLabel->setVisible(true);
        return;
    }

    DatabaseManager &db = DatabaseManager::instance();

    if (db.usernameExists(username))
    {
        regErrorLabel->setText("Имя пользователя уже занято");
        regErrorLabel->setVisible(true);
        return;
    }

    if (db.registerUser(username, firstName, lastName, password))
    {
        QMessageBox::information(this, "Успешно",
                                 "Регистрация прошла успешно!\n"
                                 "Аккаунт будет активирован администратором.");
        clearRegistrationForm();
    }
    else
    {
        regErrorLabel->setText("Ошибка регистрации");
        regErrorLabel->setVisible(true);
    }
}

void LoginDialog::clearRegistrationForm()
{
    regUsernameEdit->clear();
    regFirstNameEdit->clear();
    regLastNameEdit->clear();
    regPasswordEdit->clear();
    regConfirmPasswordEdit->clear();
    regErrorLabel->clear();
    regErrorLabel->setVisible(false);
}

void LoginDialog::loadSavedSettings()
{
    QSettings settings("BMSTU", "SQL Тесты");
    QString savedUsername = settings.value("login/username", "").toString();
    QString savedPassword = settings.value("login/password", "").toString();

    if (!savedUsername.isEmpty() && !savedPassword.isEmpty()) {
        loginUsernameEdit->setText(savedUsername);
        loginPasswordEdit->setText(savedPassword);
        onLoginClicked();
    }
}

void LoginDialog::saveSettings()
{
    QSettings settings("BMSTU", "SQL Тесты");
    settings.setValue("login/username", loginUsernameEdit->text().trimmed());
    settings.setValue("login/password", loginPasswordEdit->text());
}
