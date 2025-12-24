#include "GroupEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QTableWidget>
#include <QCheckBox>
#include <QHeaderView>
#include "database/DatabaseManager.h"

GroupEditor::GroupEditor(const QString &groupName, const User &currentUser, QWidget *parent)
    : QDialog(parent), groupName(groupName), currentUser(currentUser)
{
    isNewGroup = groupName.isEmpty();
    setWindowTitle(isNewGroup ? "Создать группу" : "Редактировать группу");
    setupUI();
    if (!isNewGroup) {
        loadGroupData();
    }
}

void GroupEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *nameLabel = new QLabel("Название группы:");
    groupNameEdit = new QLineEdit();
    mainLayout->addWidget(nameLabel);
    mainLayout->addWidget(groupNameEdit);

    QLabel *teacherLabel = new QLabel("Преподаватель:");
    teacherEdit = new QLineEdit();
    mainLayout->addWidget(teacherLabel);
    mainLayout->addWidget(teacherEdit);

    manageSubjectsButton = new QPushButton("Управление предметами");
    mainLayout->addWidget(manageSubjectsButton);
    connect(manageSubjectsButton, &QPushButton::clicked, this, &GroupEditor::onManageSubjects);

    subjectsLabel = new QLabel("Предметы: не выбрано");
    mainLayout->addWidget(subjectsLabel);

    manageStudentsButton = new QPushButton("Управление студентами");
    mainLayout->addWidget(manageStudentsButton);
    connect(manageStudentsButton, &QPushButton::clicked, this, &GroupEditor::onManageStudents);

    studentsLabel = new QLabel("Студенты: не выбрано");
    mainLayout->addWidget(studentsLabel);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    deleteButton = new QPushButton(isNewGroup ? "Отмена" : "Удалить");
    saveButton = new QPushButton(isNewGroup ? "Создать" : "Сохранить");
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(saveButton);
    mainLayout->addLayout(buttonLayout);

    connect(deleteButton, &QPushButton::clicked, this, &GroupEditor::onDelete);
    connect(saveButton, &QPushButton::clicked, this, &GroupEditor::onSave);
}

void GroupEditor::loadGroupData()
{
    auto groups = DatabaseManager::instance().getGroupsForUser(currentUser);
    for (const auto &group : groups) {
        if (group.name == groupName) {
            groupNameEdit->setText(group.name);
            originalGroupName = group.name;
            teacherEdit->setText(group.teacherUsername);

            auto subjects = DatabaseManager::instance().getGroupSubjects(groupName);
            if (!subjects.isEmpty()) {
                subjectsLabel->setText("Предметы: " + subjects.join(", "));
            }

            auto students = DatabaseManager::instance().getGroupStudents(groupName);
            if (!students.isEmpty()) {
                studentsLabel->setText("Студенты: " + QString::number(students.size()));
            }
            break;
        }
    }
}

bool GroupEditor::validateForm()
{
    QString groupName = groupNameEdit->text().trimmed();
    QString teacherUsername = teacherEdit->text().trimmed();

    if (!isNewGroup && groupName == originalGroupName) {
    } else if (DatabaseManager::instance().groupExists(groupName)) {
        QMessageBox::warning(this, "Ошибка", "Группа с таким названием уже существует");
        return false;
    }
    if (groupName.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите название группы");
        return false;
    }
    if (groupName.length() > 20) {
        QMessageBox::warning(this, "Ошибка", "Название группы не должно превышать 20 символов");
        return false;
    }
    if (teacherUsername.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите username преподавателя");
        return false;
    }
    if (teacherUsername.length() > 20) {
        QMessageBox::warning(this, "Ошибка", "Username преподавателя не должен превышать 20 символов");
        return false;
    }

    auto users = DatabaseManager::instance().getAllUsers();
    bool isValidTeacher = false;
    for (const auto &user : users) {
        if (user.username == teacherUsername && user.role == UserRole::Teacher) {
            isValidTeacher = true;
            break;
        }
    }
    if (!isValidTeacher) {
        QMessageBox::warning(this, "Ошибка", "Пользователь не найден или не является преподавателем");
        return false;
    }
    return true;
}

void GroupEditor::onSave()
{
    if (!validateForm()) return;
    QString newGroupName = groupNameEdit->text().trimmed();
    QString teacherUsername = teacherEdit->text().trimmed();
    bool success = false;

    if (isNewGroup) {
        success = DatabaseManager::instance().createGroup(newGroupName, teacherUsername);
        if (success) {
            for (const QString &subj : pendingSubjects) {
                DatabaseManager::instance().addSubjectToGroup(newGroupName, subj);
            }
            for (const QString &stud : pendingStudents) {
                DatabaseManager::instance().addStudentToGroup(newGroupName, stud);
            }
        }
    } else {
        success = DatabaseManager::instance().updateGroup(originalGroupName, newGroupName, teacherUsername);
        if (success) {
            groupName = newGroupName;
        }
    }

    if (success) {
        QMessageBox::information(this, "Успех", "Группа сохранена");
        emit groupSaved();
        accept();
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить группу");
    }
}

void GroupEditor::onDelete()
{
    if (isNewGroup) {
        emit editingCancelled();
        reject();
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Подтверждение",
        "Удалить группу " + originalGroupName + "?", QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteGroup(originalGroupName)) {
            QMessageBox::information(this, "Успех", "Группа удалена");
            emit groupSaved();
            accept();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось удалить группу");
        }
    }
}

void GroupEditor::onManageSubjects()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Управление предметами");
    dialog.setMinimumSize(400, 300);
    QVBoxLayout *dialogLayout = new QVBoxLayout(&dialog);

    QTableWidget *table = new QTableWidget(&dialog);
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels(QStringList() << "Предмет" << "Выбрать");

    auto allSubjects = DatabaseManager::instance().getSubjectsForUser(User());
    QVector<QString> groupSubjectNames;
    if (!isNewGroup) {
        auto subjectNames = DatabaseManager::instance().getGroupSubjects(groupName);
        groupSubjectNames = subjectNames;
    }

    table->setRowCount(allSubjects.size());
    for (int i = 0; i < allSubjects.size(); ++i) {
        QString name = allSubjects[i].name;
        table->setItem(i, 0, new QTableWidgetItem(name));
        QCheckBox *cb = new QCheckBox();
        cb->setChecked(groupSubjectNames.contains(name));
        table->setCellWidget(i, 1, cb);
    }

    dialogLayout->addWidget(table);
    QPushButton *okButton = new QPushButton("OK");
    dialogLayout->addWidget(okButton);
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() == QDialog::Accepted) {
        QVector<QString> newSelection;
        for (int i = 0; i < allSubjects.size(); ++i) {
            QCheckBox *cb = qobject_cast<QCheckBox*>(table->cellWidget(i, 1));
            if (cb && cb->isChecked()) {
                newSelection.append(allSubjects[i].name);
            }
        }

        if (isNewGroup) {
            pendingSubjects = newSelection;
            subjectsLabel->setText(newSelection.isEmpty()
                                       ? "Предметы: не выбрано"
                                       : "Предметы: " + newSelection.join(", "));
        } else {
            auto currentNames = DatabaseManager::instance().getGroupSubjects(groupName);
            for (const QString &name : currentNames) {
                if (!newSelection.contains(name)) {
                    for (const auto &s : DatabaseManager::instance().getSubjectsForUser(User())) {
                        if (s.name == name) {
                            DatabaseManager::instance().removeSubjectFromGroup(groupName, s.name);
                            break;
                        }
                    }
                }
            }
            for (const QString &name : newSelection) {
                if (!currentNames.contains(name)) {
                    for (const auto &s : DatabaseManager::instance().getSubjectsForUser(User())) {
                        if (s.name == name) {
                            DatabaseManager::instance().addSubjectToGroup(groupName, name);
                            break;
                        }
                    }
                }
            }
            subjectsLabel->setText(newSelection.isEmpty()
                                       ? "Предметы: не выбрано"
                                       : "Предметы: " + newSelection.join(", "));
        }
    }
}

void GroupEditor::onManageStudents()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Управление студентами");
    dialog.setMinimumSize(500, 400);
    QVBoxLayout *dialogLayout = new QVBoxLayout(&dialog);

    QTableWidget *table = new QTableWidget(&dialog);
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels(QStringList() << "Username" << "Имя" << "Фамилия" << "Выбрать");

    auto allUsers = DatabaseManager::instance().getAllUsers();
    QVector<QString> groupStudents;
    if (!isNewGroup) {
        groupStudents = DatabaseManager::instance().getGroupStudents(groupName);
    }

    int row = 0;
    for (const auto &user : allUsers) {
        if (user.role == UserRole::Student) {
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(user.username));
            table->setItem(row, 1, new QTableWidgetItem(user.firstName));
            table->setItem(row, 2, new QTableWidgetItem(user.lastName));
            QCheckBox *cb = new QCheckBox();
            cb->setChecked(groupStudents.contains(user.username));
            table->setCellWidget(row, 3, cb);
            ++row;
        }
    }

    dialogLayout->addWidget(table);
    QPushButton *okButton = new QPushButton("OK");
    dialogLayout->addWidget(okButton);
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() == QDialog::Accepted) {
        QVector<QString> newSelection;
        for (int i = 0; i < table->rowCount(); ++i) {
            QString username = table->item(i, 0)->text();
            QCheckBox *cb = qobject_cast<QCheckBox*>(table->cellWidget(i, 3));
            if (cb && cb->isChecked()) {
                newSelection.append(username);
            }
        }

        if (isNewGroup) {
            pendingStudents = newSelection;
            studentsLabel->setText("Студенты: " + QString::number(newSelection.size()));
        } else {
            auto current = DatabaseManager::instance().getGroupStudents(groupName);
            for (const QString &u : current) {
                if (!newSelection.contains(u))
                    DatabaseManager::instance().removeStudentFromGroup(groupName, u);
            }
            for (const QString &u : newSelection) {
                if (!current.contains(u))
                    DatabaseManager::instance().addStudentToGroup(groupName, u);
            }
            studentsLabel->setText("Студенты: " + QString::number(newSelection.size()));
        }
    }
}
