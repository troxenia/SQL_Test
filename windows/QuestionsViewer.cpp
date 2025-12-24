#include "QuestionsViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QPushButton>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"
#include "QuestionEditor.h"

QuestionsViewer::QuestionsViewer(const User &currentUser, QWidget *parent)
    : QWidget(parent), currentUser(currentUser)
{
    setupUI();
    loadQuestions();
}

void QuestionsViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    questionsModel = new QStandardItemModel(this);
    questionsList = new QListView();
    questionsList->setModel(questionsModel);
    mainLayout->addWidget(questionsList);

    if (currentUser.role == UserRole::Admin || currentUser.role == UserRole::Teacher) {
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        addButton = new QPushButton("Добавить вопрос");
        buttonLayout->addStretch();
        buttonLayout->addWidget(addButton);
        mainLayout->addLayout(buttonLayout);

        connect(addButton, &QPushButton::clicked, this, &QuestionsViewer::addQuestionRequested);
    }

    connect(questionsList, &QListView::doubleClicked, this, &QuestionsViewer::onQuestionDoubleClicked);
}

void QuestionsViewer::loadQuestions()
{
    auto questions = DatabaseManager::instance().getQuestionsForUser();
    questionsModel->clear();
    for (const auto &question : questions) {
        QStandardItem *item = new QStandardItem(question.title);
        item->setData(question.title, Qt::UserRole);
        questionsModel->appendRow(item);
    }
    if (questionsModel->rowCount() == 0) {
        QStandardItem *item = new QStandardItem("Нет вопросов");
        item->setEnabled(false);
        questionsModel->appendRow(item);
    }
}

void QuestionsViewer::onQuestionDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        QString questionTitle = index.data(Qt::UserRole).toString();
        if (!questionTitle.isEmpty()) {
            emit questionSelected(questionTitle);
        }
    }
}

void QuestionsViewer::addQuestionRequested()
{
    QuestionEditor editor(QString(), this);
    if (editor.exec() == QDialog::Accepted) {
        loadQuestions();
    }
}
