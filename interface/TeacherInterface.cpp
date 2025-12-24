#include "TeacherInterface.h"
#include <QStandardItemModel>
#include <QListView>
#include "windows/GroupsViewer.h"
#include "windows/SubjectsViewer.h"
#include "windows/QuestionsViewer.h"
#include "windows/GroupViewer.h"
#include "windows/SubjectViewer.h"
#include "windows/QuestionViewer.h"
#include "windows/TestEditor.h"
#include "windows/TestViewer.h"
#include "windows/QuestionEditor.h"
#include "database/DatabaseManager.h"

TeacherInterface::TeacherInterface(const User &currentUser, QWidget *parent)
    : BaseInterface(currentUser, parent)
{
    setupMenu();

    myGroupsViewer = new GroupsViewer(currentUser);
    mySubjectsViewer = new SubjectsViewer(currentUser);
    myQuestionsViewer = new QuestionsViewer(currentUser);

    connect(myGroupsViewer, &GroupsViewer::groupSelected, this, &TeacherInterface::onGroupSelectedInViewer);
    connect(mySubjectsViewer, &SubjectsViewer::subjectSelected, this, &TeacherInterface::onSubjectSelectedInViewer);
    connect(myQuestionsViewer, &QuestionsViewer::questionSelected, this, &TeacherInterface::onQuestionSelectedInViewer);

    if (menuModel->rowCount() > 0) {
        QModelIndex firstIndex = menuModel->index(0, 0);
        menuList->setCurrentIndex(firstIndex);
        onMenuItemClicked(firstIndex);
    }
}

void TeacherInterface::setupMenu()
{
    menuModel->clear();
    addMenuItem("Мои группы", "my_groups");
    addMenuItem("Мои предметы", "my_subjects");
    addMenuItem("Мои вопросы", "my_questions");
}

void TeacherInterface::onMenuItemClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    QString itemType = index.data(Qt::UserRole).toString();

    if (itemType == "my_groups") {
        showMyGroupsViewer();
    } else if (itemType == "my_subjects") {
        showMySubjectsViewer();
    } else if (itemType == "my_questions") {
        showMyQuestionsViewer();
    }
}

void TeacherInterface::showMyGroupsViewer()
{
    showViewer(myGroupsViewer, "Мои группы");
    myGroupsViewer->loadGroups();
}

void TeacherInterface::showMySubjectsViewer()
{
    showViewer(mySubjectsViewer, "Мои предметы");
    mySubjectsViewer->loadSubjects();
}

void TeacherInterface::showMyQuestionsViewer()
{
    showViewer(myQuestionsViewer, "Мои вопросы");
    myQuestionsViewer->loadQuestions();
}

void TeacherInterface::onGroupSelectedInViewer(const QString &groupName)
{
    GroupViewer *groupViewer = new GroupViewer(groupName, currentUser);
    showViewer(groupViewer, "Группа");
}

void TeacherInterface::onSubjectSelectedInViewer(const QString &subjectName)
{
    SubjectViewer *subjectViewer = new SubjectViewer(subjectName, currentUser);
    connect(subjectViewer, &SubjectViewer::testSelected, this,
            [this, subjectViewer, subjectName](const QString &testName, const QString &testSubjectName) {
                Q_UNUSED(testSubjectName); // already known via subjectName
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
                connect(testViewer, &TestViewer::questionSelected, this,
                        [this, testViewer, subjectName, testName](const QString &questionTitle) {
                            QuestionViewer *questionViewer = new QuestionViewer(questionTitle, testName, subjectName, currentUser);
                            connect(questionViewer, &QuestionViewer::editRequested,
                                    [this, questionTitle, questionViewer, testViewer]() {
                                        QuestionEditor editor(questionTitle, this);
                                        if (editor.exec() == QDialog::Accepted) {
                                            auto question = DatabaseManager::instance().getQuestion(questionTitle);
                                            if (!question.title.isEmpty()) {
                                                questionViewer->loadQuestionData();
                                                testViewer->loadQuestions();
                                                myQuestionsViewer->loadQuestions();
                                            } else {
                                                QuestionViewer::closeAllForQuestion(questionTitle);
                                                showViewer(testViewer, "Тест");
                                                testViewer->loadQuestions();
                                                myQuestionsViewer->loadQuestions();
                                            }
                                        }
                                    });
                            showViewer(questionViewer, "Вопрос");
                        });
                showViewer(testViewer, "Тест");
            });
    showViewer(subjectViewer, "Предмет");
}

void TeacherInterface::onQuestionSelectedInViewer(const QString &questionTitle)
{
    QuestionViewer *questionViewer = new QuestionViewer(questionTitle, QString(), QString(), currentUser);
    connect(questionViewer, &QuestionViewer::editRequested,
            [this, questionTitle, questionViewer]() {
                QuestionEditor editor(questionTitle, this);
                if (editor.exec() == QDialog::Accepted) {
                    auto question = DatabaseManager::instance().getQuestion(questionTitle);
                    if (!question.title.isEmpty()) {
                        questionViewer->loadQuestionData();
                        myQuestionsViewer->loadQuestions();
                    } else {
                        QuestionViewer::closeAllForQuestion(questionTitle);
                        showMyQuestionsViewer();
                        myQuestionsViewer->loadQuestions();
                    }
                }
            });
    showViewer(questionViewer, "Вопрос");
}
