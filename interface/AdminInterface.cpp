#include "AdminInterface.h"
#include <QStandardItemModel>
#include <QListView>
#include "database/DatabaseManager.h"
#include "windows/UsersViewer.h"
#include "windows/GroupsViewer.h"
#include "windows/SubjectsViewer.h"
#include "windows/QuestionsViewer.h"
#include "windows/GroupViewer.h"
#include "windows/SubjectViewer.h"
#include "windows/QuestionViewer.h"
#include "windows/GroupEditor.h"
#include "windows/TestEditor.h"
#include "windows/TestViewer.h"
#include "windows/QuestionEditor.h"

AdminInterface::AdminInterface(const User &currentUser, QWidget *parent)
    : BaseInterface(currentUser, parent)
{
    setupMenu();

    usersViewer = new UsersViewer(currentUser);
    groupsViewer = new GroupsViewer(currentUser);
    subjectsViewer = new SubjectsViewer(currentUser);
    questionsViewer = new QuestionsViewer(currentUser);

    connect(groupsViewer, &GroupsViewer::groupSelected, this, &AdminInterface::onGroupSelectedInViewer);
    connect(subjectsViewer, &SubjectsViewer::subjectSelected, this, &AdminInterface::onSubjectSelectedInViewer);
    connect(questionsViewer, &QuestionsViewer::questionSelected, this, &AdminInterface::onQuestionSelectedInViewer);

    if (menuModel->rowCount() > 0) {
        QModelIndex firstIndex = menuModel->index(0, 0);
        menuList->setCurrentIndex(firstIndex);
        onMenuItemClicked(firstIndex);
    }
}

void AdminInterface::setupMenu()
{
    menuModel->clear();
    addMenuItem("Пользователи", "users");
    addMenuItem("Группы", "groups");
    addMenuItem("Предметы", "subjects");
    addMenuItem("Вопросы", "questions");
}

void AdminInterface::onMenuItemClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    QString itemType = index.data(Qt::UserRole).toString();

    if (itemType == "users") {
        showUsersViewer();
    } else if (itemType == "groups") {
        showGroupsViewer();
    } else if (itemType == "subjects") {
        showSubjectsViewer();
    } else if (itemType == "questions") {
        showQuestionsViewer();
    }
}

void AdminInterface::showUsersViewer()
{
    showViewer(usersViewer, "Пользователи");
    usersViewer->loadUsers();
}

void AdminInterface::showGroupsViewer()
{
    showViewer(groupsViewer, "Группы");
    groupsViewer->loadGroups();
}

void AdminInterface::showSubjectsViewer()
{
    showViewer(subjectsViewer, "Предметы");
    subjectsViewer->loadSubjects();
}

void AdminInterface::showQuestionsViewer()
{
    showViewer(questionsViewer, "Вопросы");
    questionsViewer->loadQuestions();
}

void AdminInterface::onGroupSelectedInViewer(const QString &groupName)
{
    GroupViewer *groupViewer = new GroupViewer(groupName, currentUser);
    connect(groupViewer, &GroupViewer::editRequested, this, [this, groupName, groupViewer]() {
        GroupEditor editor(groupName, currentUser, this);
        if (editor.exec() == QDialog::Accepted) {
            auto groups = DatabaseManager::instance().getGroupsForUser(currentUser);
            bool groupExists = std::any_of(groups.begin(), groups.end(),
                                           [&groupName](const GroupInfo& g) { return g.name == groupName; });
            if (groupExists) {
                groupViewer->loadGroupData();
                groupViewer->loadStudents();
                groupsViewer->loadGroups();
            } else {
                showGroupsViewer();
                groupsViewer->loadGroups();
                delete groupViewer;
            }
        }
    });
    showViewer(groupViewer, "Группа");
}

void AdminInterface::onSubjectSelectedInViewer(const QString &subjectName)
{
    SubjectViewer *subjectViewer = new SubjectViewer(subjectName, currentUser);
    connect(subjectViewer, &SubjectViewer::testSelected, this,
            [this, subjectViewer, subjectName](const QString &testName, const QString &testSubjectName) {
                Q_UNUSED(testSubjectName);
                TestViewer *testViewer = new TestViewer(testName, subjectName, currentUser);
                connect(testViewer, &TestViewer::editRequested, this,
                        [this, testName, subjectName, testViewer, subjectViewer]() {
                            TestEditor editor(testName, subjectName, currentUser, this);
                            if (editor.exec() == QDialog::Accepted) {
                                auto test = DatabaseManager::instance().getTest(testName, subjectName);
                                if (!test.name.isEmpty()) {
                                    testViewer->loadTestData();
                                    testViewer->loadQuestions();
                                    subjectViewer->loadTests();
                                } else {
                                    showViewer(subjectViewer, "Предмет");
                                    testViewer->deleteLater();
                                    subjectViewer->loadTests();
                                }
                            }
                        });
                connect(testViewer, &TestViewer::questionSelected, this, [this, testViewer, subjectName, testName](const QString &questionTitle) {
                    QuestionViewer *questionViewer = new QuestionViewer(questionTitle, testName, subjectName, currentUser);
                    connect(questionViewer, &QuestionViewer::editRequested,
                            [this, questionTitle, questionViewer, testViewer]() {
                                QuestionEditor editor(questionTitle, this);
                                if (editor.exec() == QDialog::Accepted) {
                                    auto question = DatabaseManager::instance().getQuestion(questionTitle);
                                    if (!question.title.isEmpty()) {
                                        questionViewer->loadQuestionData();
                                        testViewer->loadQuestions();
                                        questionsViewer->loadQuestions();
                                    } else {
                                        QuestionViewer::closeAllForQuestion(questionTitle);
                                        showViewer(testViewer, "Тест");
                                        testViewer->loadQuestions();
                                        questionsViewer->loadQuestions();
                                    }
                                }
                            });
                    showViewer(questionViewer, "Вопрос");
                });
                showViewer(testViewer, "Тест");
            });
    connect(subjectViewer, &SubjectViewer::subjectEdited, this, [this](const QString &) {
        subjectsViewer->loadSubjects();
    });
    connect(subjectViewer, &SubjectViewer::subjectDeleted, this, [this, subjectViewer](const QString &) {
        subjectsViewer->loadSubjects();
        subjectViewer->deleteLater();
        showSubjectsViewer();
    });
    showViewer(subjectViewer, "Предмет");
}

void AdminInterface::onQuestionSelectedInViewer(const QString &questionTitle)
{
    QuestionViewer *questionViewer = new QuestionViewer(questionTitle, QString(), QString(), currentUser);
    connect(questionViewer, &QuestionViewer::editRequested, [this, questionTitle, questionViewer]() {
        QuestionEditor editor(questionTitle, this);
        if (editor.exec() == QDialog::Accepted) {
            auto question = DatabaseManager::instance().getQuestion(questionTitle);
            if (!question.title.isEmpty()) {
                questionViewer->loadQuestionData();
                questionsViewer->loadQuestions();
            } else {
                QuestionViewer::closeAllForQuestion(questionTitle);
                showQuestionsViewer();
                questionsViewer->loadQuestions();
            }
        }
    });
    showViewer(questionViewer, "Вопрос");
}
