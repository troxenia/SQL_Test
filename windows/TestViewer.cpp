#include "TestViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTableView>
#include <QPushButton>
#include <QHeaderView>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"

TestViewer::TestViewer(const QString &testName, const QString &subjectName, const User &currentUser, QWidget *parent)
    : QWidget(parent), testName(testName), subjectName(subjectName), currentUser(currentUser)
{
    setupUI();
    loadTestData();
    loadQuestions();
}

void TestViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    testNameLabel = new QLabel();
    mainLayout->addWidget(testNameLabel);

    questionsModel = new QStandardItemModel(0, 2, this);
    questionsModel->setHorizontalHeaderLabels(QStringList() << "Вопрос" << "Результат");

    questionsTable = new QTableView();
    questionsTable->setModel(questionsModel);
    questionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    questionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    questionsTable->verticalHeader()->hide();
    mainLayout->addWidget(questionsTable);

    if (currentUser.role == UserRole::Admin || currentUser.role == UserRole::Teacher) {
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        editButton = new QPushButton("Редактировать");
        buttonLayout->addStretch();
        buttonLayout->addWidget(editButton);
        mainLayout->addLayout(buttonLayout);

        connect(editButton, &QPushButton::clicked, this, &TestViewer::onEditClicked);
    }

    connect(questionsTable, &QTableView::doubleClicked, this, &TestViewer::onQuestionDoubleClicked);
}

void TestViewer::loadTestData()
{
    testNameLabel->setText(testName);
}

void TestViewer::loadQuestions()
{
    auto questionTitles = DatabaseManager::instance().getTestQuestions(testName, subjectName);
    questionsModel->removeRows(0, questionsModel->rowCount());
    for (const QString &questionTitle : questionTitles) {
        QList<QStandardItem*> rowItems;
        QStandardItem *questionItem = new QStandardItem(questionTitle);
        questionItem->setData(questionTitle, Qt::UserRole);
        rowItems.append(questionItem);

        int score = 0;
        if (currentUser.role == UserRole::Student) {
            score = DatabaseManager::instance().getStudentScoreForQuestion(currentUser.username, testName, subjectName, questionTitle);
        }
        QStandardItem *scoreItem = new QStandardItem(QString::number(score));
        rowItems.append(scoreItem);
        questionsModel->appendRow(rowItems);
    }
}

void TestViewer::onEditClicked()
{
    emit editRequested(testName, subjectName);
}

void TestViewer::onQuestionDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        int row = index.row();
        QStandardItem *item = questionsModel->item(row, 0);
        if (item) {
            QString questionTitle = item->data(Qt::UserRole).toString();
            emit questionSelected(questionTitle);
        }
    }
}
