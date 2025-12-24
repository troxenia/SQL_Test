#include "GroupViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTableView>
#include <QPushButton>
#include <QHeaderView>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"

GroupViewer::GroupViewer(const QString &groupName, const User &currentUser, QWidget *parent)
    : QWidget(parent), groupName(groupName), currentUser(currentUser)
{
    setupUI();
    loadGroupData();
    loadStudents();
}

void GroupViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    groupNameLabel = new QLabel();
    mainLayout->addWidget(groupNameLabel);

    teacherLabel = new QLabel();
    mainLayout->addWidget(teacherLabel);

    studentsModel = new QStandardItemModel(0, 0, this);
    studentsTable = new QTableView();
    studentsTable->setModel(studentsModel);
    studentsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    studentsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    studentsTable->verticalHeader()->hide();
    mainLayout->addWidget(studentsTable);

    if (currentUser.role == UserRole::Admin) {
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        editButton = new QPushButton("Редактировать");
        buttonLayout->addStretch();
        buttonLayout->addWidget(editButton);
        mainLayout->addLayout(buttonLayout);
        connect(editButton, &QPushButton::clicked, this, &GroupViewer::onEditClicked);
    }
}

void GroupViewer::loadGroupData()
{
    auto groups = DatabaseManager::instance().getGroupsForUser(currentUser);
    for (const auto &group : groups) {
        if (group.name == groupName) {
            groupNameLabel->setText(group.name);
            teacherLabel->setText("Преподаватель: " + group.teacherName);
            subjects = DatabaseManager::instance().getGroupSubjects(group.name);
            break;
        }
    }
}

void GroupViewer::loadStudents()
{
    studentsModel->clear();
    QStringList targetStudents;
    if (currentUser.role == UserRole::Student) {
        targetStudents.append(currentUser.username);
    } else {
        targetStudents = DatabaseManager::instance().getGroupStudents(groupName);
    }

    if (targetStudents.isEmpty()) {
        studentsModel->setRowCount(1);
        studentsModel->setColumnCount(1);
        studentsModel->setItem(0, 0, new QStandardItem("Нет студентов"));
        return;
    }

    int columnCount = 2 + subjects.size();
    studentsModel->setColumnCount(columnCount);
    QStringList headers;
    headers << "Имя" << "Фамилия";
    for (const QString &subject : subjects) {
        headers << subject;
    }
    studentsModel->setHorizontalHeaderLabels(headers);

    auto allUsers = DatabaseManager::instance().getAllUsers();
    for (int i = 0; i < targetStudents.size(); ++i) {
        QString username = targetStudents[i];
        QString firstName, lastName;
        for (const auto &user : allUsers) {
            if (user.username == username && user.role == UserRole::Student) {
                firstName = user.firstName;
                lastName = user.lastName;
                break;
            }
        }
        if (firstName.isEmpty()) continue;

        auto ratings = calculateStudentRatings(username);
        studentsModel->insertRow(i);
        studentsModel->setItem(i, 0, new QStandardItem(firstName));
        studentsModel->setItem(i, 1, new QStandardItem(lastName));

        for (int j = 0; j < subjects.size(); ++j) {
            QString subject = subjects[j];
            int rating = ratings.value(subject, 0);
            studentsModel->setItem(i, 2 + j, new QStandardItem(QString::number(rating)));
        }
    }
}

QMap<QString, int> GroupViewer::calculateStudentRatings(const QString &studentUsername)
{
    QMap<QString, int> ratings = DatabaseManager::instance().getStudentSubjectTotalScores(studentUsername);

    for (const QString &subject : std::as_const(subjects)) {
        if (!ratings.contains(subject)) {
            ratings[subject] = 0;
        }
    }

    return ratings;
}

void GroupViewer::onEditClicked()
{
    emit editRequested(groupName);
}
