#ifndef TESTVIEWER_H
#define TESTVIEWER_H

#include <QWidget>
#include "models/User.h"

class QLabel;
class QTableView;
class QPushButton;
class QStandardItemModel;

class TestViewer : public QWidget
{
    Q_OBJECT

public:
    explicit TestViewer(const QString &testName, const QString &subjectName, const User &currentUser, QWidget *parent = nullptr);

    void loadTestData();
    void loadQuestions();

signals:
    void editRequested(const QString &testName, const QString &subjectName);
    void questionSelected(const QString &questionTitle);

private slots:
    void onEditClicked();
    void onQuestionDoubleClicked(const QModelIndex &index);

private:
    void setupUI();

    QString testName;
    QString subjectName;
    User currentUser;

    QLabel *testNameLabel;
    QTableView *questionsTable;
    QStandardItemModel *questionsModel;
    QPushButton *editButton = nullptr;
};

#endif // TESTVIEWER_H
