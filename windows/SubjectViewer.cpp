#include "SubjectViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QMessageBox>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"
#include "TestEditor.h"
#include "SubjectEditor.h"

SubjectViewer::SubjectViewer(const QString &subjectName, const User &currentUser, QWidget *parent)
    : QWidget(parent), subjectName(subjectName), currentUser(currentUser)
{
    setupUI();
    if (!subjectName.isEmpty()) {
        loadSubjectData();
        loadTests();
    }
}

void SubjectViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QHBoxLayout *nameLayout = new QHBoxLayout();
    QLabel *nameLabel = new QLabel("Название:");
    subjectNameLabel = new QLabel();
    nameLayout->addWidget(nameLabel);
    nameLayout->addWidget(subjectNameLabel);
    mainLayout->addLayout(nameLayout);

    if (currentUser.role == UserRole::Admin) {
        QHBoxLayout *editLayout = new QHBoxLayout();
        editButton = new QPushButton("Редактировать");
        editLayout->addStretch();
        editLayout->addWidget(editButton);
        mainLayout->addLayout(editLayout);
        connect(editButton, &QPushButton::clicked, this, &SubjectViewer::onEditClicked);
    }

    QLabel *testsLabel = new QLabel("Тесты:");
    mainLayout->addWidget(testsLabel);

    testsModel = new QStandardItemModel(this);
    testsList = new QListView();
    testsList->setModel(testsModel);
    mainLayout->addWidget(testsList);

    if (currentUser.role == UserRole::Admin || currentUser.role == UserRole::Teacher) {
        QHBoxLayout *addLayout = new QHBoxLayout();
        addButton = new QPushButton("Добавить тест");
        addLayout->addStretch();
        addLayout->addWidget(addButton);
        mainLayout->addLayout(addLayout);
        connect(addButton, &QPushButton::clicked, this, &SubjectViewer::addTestRequested);
    }

    connect(testsList, &QListView::doubleClicked, this, &SubjectViewer::onTestDoubleClicked);
}

void SubjectViewer::loadSubjectData()
{
    subjectNameLabel->setText(subjectName);
}

void SubjectViewer::onEditClicked()
{
    SubjectEditor editor(subjectName, this);
    if (editor.exec() == QDialog::Accepted) {
        loadSubjectData();
        loadTests();
        emit subjectEdited(subjectName);
    } else {
        auto subjects = DatabaseManager::instance().getSubjectsForUser(User());
        bool exists = std::any_of(subjects.begin(), subjects.end(),
                                  [this](const SubjectInfo& s) { return s.name == subjectName; });
        if (!exists) {
            emit subjectDeleted(subjectName);
        }
    }
}

void SubjectViewer::loadTests()
{
    auto tests = DatabaseManager::instance().getTestsForSubject(subjectName, currentUser);
    testsModel->clear();
    for (const auto &test : tests) {
        QStandardItem *item = new QStandardItem(test.name);
        QVariantMap data;
        data["testName"] = test.name;
        data["subjectName"] = subjectName;
        item->setData(data, Qt::UserRole);
        testsModel->appendRow(item);
    }
    if (testsModel->rowCount() == 0) {
        QStandardItem *item = new QStandardItem("Нет тестов");
        item->setEnabled(false);
        testsModel->appendRow(item);
    }
}

void SubjectViewer::onTestDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        QVariantMap data = index.data(Qt::UserRole).toMap();
        QString testName = data.value("testName").toString();
        QString subjectName = data.value("subjectName").toString();
        if (!testName.isEmpty() && !subjectName.isEmpty()) {
            emit testSelected(testName, subjectName);
        }
    }
}

void SubjectViewer::addTestRequested()
{
    TestEditor editor(QString(), subjectName, currentUser, this);
    if (editor.exec() == QDialog::Accepted) {
        loadTests();
    }
}
