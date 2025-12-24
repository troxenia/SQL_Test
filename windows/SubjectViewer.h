#ifndef SUBJECTVIEWER_H
#define SUBJECTVIEWER_H

#include <QWidget>
#include "models/User.h"

class QLabel;
class QListView;
class QPushButton;
class QStandardItemModel;

class SubjectViewer : public QWidget
{
    Q_OBJECT

public:
    explicit SubjectViewer(const QString &subjectName, const User &currentUser, QWidget *parent = nullptr);

    void loadTests();
    void loadSubjectData();

signals:
    void subjectEdited(const QString &subjectName);
    void subjectDeleted(const QString &subjectName);
    void testSelected(const QString &testName, const QString &subjectName);

private slots:
    void onEditClicked();
    void onTestDoubleClicked(const QModelIndex &index);
    void addTestRequested();

private:
    void setupUI();

    QString subjectName;
    User currentUser;

    QLabel *subjectNameLabel;
    QPushButton *editButton = nullptr;
    QPushButton *addButton = nullptr;
    QListView *testsList;
    QStandardItemModel *testsModel;
};

#endif // SUBJECTVIEWER_H
