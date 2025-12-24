#ifndef STUDENTINTERFACE_H
#define STUDENTINTERFACE_H

#include "BaseInterface.h"

class SubjectsViewer;
class GroupsViewer;

class StudentInterface : public BaseInterface
{
    Q_OBJECT

public:
    explicit StudentInterface(const User &currentUser, QWidget *parent = nullptr);

private slots:
    void onMenuItemClicked(const QModelIndex &index) override;
    void onSubjectSelectedInViewer(const QString &subjectName);
    void onGroupSelectedInViewer(const QString &groupName);

private:
    void setupMenu();
    void showSubjectsViewer();
    void showGroupsViewer();

    SubjectsViewer *subjectsViewer;
    GroupsViewer *groupsViewer;
};

#endif // STUDENTINTERFACE_H
