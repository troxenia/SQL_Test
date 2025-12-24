#ifndef GROUPEDITOR_H
#define GROUPEDITOR_H

#include <QDialog>
#include <QVector>
#include "models/User.h"

class QLineEdit;
class QPushButton;
class QLabel;

class GroupEditor : public QDialog
{
    Q_OBJECT

public:
    explicit GroupEditor(const QString &groupName, const User &currentUser, QWidget *parent = nullptr);

signals:
    void groupSaved();
    void editingCancelled();

private slots:
    void onSave();
    void onDelete();
    void onManageSubjects();
    void onManageStudents();

private:
    void setupUI();
    void loadGroupData();
    bool validateForm();

    QString groupName;
    QString originalGroupName;
    bool isNewGroup = false;
    User currentUser;

    QLineEdit *groupNameEdit = nullptr;
    QLineEdit *teacherEdit = nullptr;
    QLabel *subjectsLabel = nullptr;
    QLabel *studentsLabel = nullptr;
    QPushButton *manageSubjectsButton = nullptr;
    QPushButton *manageStudentsButton = nullptr;
    QPushButton *deleteButton = nullptr;
    QPushButton *saveButton = nullptr;

    QVector<QString> pendingSubjects;
    QVector<QString> pendingStudents;
};

#endif // GROUPEDITOR_H
