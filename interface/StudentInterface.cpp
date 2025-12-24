#include "StudentInterface.h"
#include <QStandardItemModel>
#include <QListView>
#include "windows/SubjectsViewer.h"
#include "windows/GroupsViewer.h"
#include "windows/SubjectViewer.h"
#include "windows/GroupViewer.h"
#include "windows/TestViewer.h"
#include "windows/QuestionViewer.h"

StudentInterface::StudentInterface(const User &currentUser, QWidget *parent)
    : BaseInterface(currentUser, parent)
{
    setupMenu();

    subjectsViewer = new SubjectsViewer(currentUser);
    groupsViewer = new GroupsViewer(currentUser);

    connect(subjectsViewer, &SubjectsViewer::subjectSelected, this, &StudentInterface::onSubjectSelectedInViewer);
    connect(groupsViewer, &GroupsViewer::groupSelected, this, &StudentInterface::onGroupSelectedInViewer);

    if (menuModel->rowCount() > 0) {
        QModelIndex firstIndex = menuModel->index(0, 0);
        menuList->setCurrentIndex(firstIndex);
        onMenuItemClicked(firstIndex);
    }
}

void StudentInterface::setupMenu()
{
    menuModel->clear();
    addMenuItem("Предметы", "subjects");
    addMenuItem("Успеваемость", "progress");
}

void StudentInterface::onMenuItemClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    QString itemType = index.data(Qt::UserRole).toString();

    if (itemType == "subjects") {
        showSubjectsViewer();
    } else if (itemType == "progress") {
        showGroupsViewer();
    }
}

void StudentInterface::showSubjectsViewer()
{
    showViewer(subjectsViewer, "Предметы");
    subjectsViewer->loadSubjects();
}

void StudentInterface::showGroupsViewer()
{
    showViewer(groupsViewer, "Успеваемость");
    groupsViewer->loadGroups();
}

void StudentInterface::onSubjectSelectedInViewer(const QString &subjectName)
{
    SubjectViewer *subjectViewer = new SubjectViewer(subjectName, currentUser);
    connect(subjectViewer, &SubjectViewer::testSelected, this,
            [this, subjectName](const QString &testName, const QString &testSubjectName) {
                Q_UNUSED(testSubjectName);
                TestViewer *testViewer = new TestViewer(testName, subjectName, currentUser);
                connect(testViewer, &TestViewer::questionSelected, this, [this, testViewer, subjectName, testName](const QString &questionTitle) {
                    QuestionViewer *questionViewer = new QuestionViewer(questionTitle, testName, subjectName, currentUser);
                    connect(questionViewer, &QuestionViewer::answerSubmitted,
                            testViewer, &TestViewer::loadQuestions);
                    showViewer(questionViewer, "Вопрос");
                });
                showViewer(testViewer, "Тест");
            });
    showViewer(subjectViewer, "Предмет");
}

void StudentInterface::onGroupSelectedInViewer(const QString &groupName)
{
    GroupViewer *groupViewer = new GroupViewer(groupName, currentUser);
    showViewer(groupViewer, "Успеваемость");
}
