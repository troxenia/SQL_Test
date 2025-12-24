#ifndef GROUPVIEWER_H
#define GROUPVIEWER_H

#include <QWidget>
#include <QMap>
#include "models/User.h"

class QLabel;
class QTableView;
class QStandardItemModel;
class QPushButton;

class GroupViewer : public QWidget
{
    Q_OBJECT

public:
    explicit GroupViewer(const QString &groupName, const User &currentUser, QWidget *parent = nullptr);

    void loadGroupData();
    void loadStudents();

signals:
    void editRequested(const QString &groupName);

private slots:
    void onEditClicked();

private:
    void setupUI();

    QMap<QString, int> calculateStudentRatings(const QString &studentUsername);

    QString groupName;
    User currentUser;
    QVector<QString> subjects;

    QLabel *groupNameLabel = nullptr;
    QLabel *teacherLabel = nullptr;
    QTableView *studentsTable = nullptr;
    QStandardItemModel *studentsModel = nullptr;
    QPushButton *editButton = nullptr;
};

#endif // GROUPVIEWER_H
