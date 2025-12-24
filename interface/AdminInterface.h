#ifndef ADMININTERFACE_H
#define ADMININTERFACE_H

#include "BaseInterface.h"

class UsersViewer;
class GroupsViewer;
class SubjectsViewer;
class QuestionsViewer;
class QuestionViewer;

class AdminInterface : public BaseInterface
{
    Q_OBJECT

public:
    explicit AdminInterface(const User &currentUser, QWidget *parent = nullptr);

private slots:
    void onMenuItemClicked(const QModelIndex &index) override;
    void onGroupSelectedInViewer(const QString &groupName);
    void onSubjectSelectedInViewer(const QString &subjectName);
    void onQuestionSelectedInViewer(const QString &questionTitle);

private:
    void setupMenu();
    void showUsersViewer();
    void showGroupsViewer();
    void showSubjectsViewer();
    void showQuestionsViewer();

    UsersViewer *usersViewer;
    GroupsViewer *groupsViewer;
    SubjectsViewer *subjectsViewer;
    QuestionsViewer *questionsViewer;
};

#endif // ADMININTERFACE_H
