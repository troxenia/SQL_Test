#ifndef TEACHERINTERFACE_H
#define TEACHERINTERFACE_H

#include "BaseInterface.h"

class GroupsViewer;
class SubjectsViewer;
class QuestionsViewer;

class TeacherInterface : public BaseInterface
{
    Q_OBJECT

public:
    explicit TeacherInterface(const User &currentUser, QWidget *parent = nullptr);

private slots:
    void onMenuItemClicked(const QModelIndex &index) override;
    void onGroupSelectedInViewer(const QString &groupName);
    void onSubjectSelectedInViewer(const QString &subjectName);
    void onQuestionSelectedInViewer(const QString &questionTitle);

private:
    void setupMenu();
    void showMyGroupsViewer();
    void showMySubjectsViewer();
    void showMyQuestionsViewer();

    GroupsViewer *myGroupsViewer;
    SubjectsViewer *mySubjectsViewer;
    QuestionsViewer *myQuestionsViewer;
};

#endif // TEACHERINTERFACE_H
