#ifndef SUBJECTSVIEWER_H
#define SUBJECTSVIEWER_H

#include <QWidget>
#include "models/User.h"

class QListView;
class QPushButton;
class QStandardItemModel;

class SubjectsViewer : public QWidget
{
    Q_OBJECT

public:
    explicit SubjectsViewer(const User &currentUser, QWidget *parent = nullptr);

    void loadSubjects();

signals:
    void subjectSelected(const QString &subjectName);

private slots:
    void onSubjectDoubleClicked(const QModelIndex &index);
    void addSubjectRequested();

private:
    void setupUI();

    User currentUser;
    QListView *subjectsList;
    QPushButton *addButton;
    QStandardItemModel *subjectsModel;
};

#endif // SUBJECTSVIEWER_H
