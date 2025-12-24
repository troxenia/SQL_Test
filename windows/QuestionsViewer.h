#ifndef QUESTIONSVIEWER_H
#define QUESTIONSVIEWER_H

#include <QWidget>
#include "models/User.h"

class QListView;
class QPushButton;
class QStandardItemModel;

class QuestionsViewer : public QWidget
{
    Q_OBJECT

public:
    explicit QuestionsViewer(const User &currentUser, QWidget *parent = nullptr);

    void loadQuestions();

signals:
    void questionSelected(const QString &questionTitle);

private slots:
    void onQuestionDoubleClicked(const QModelIndex &index);
    void addQuestionRequested();

private:
    void setupUI();

    User currentUser;
    QListView *questionsList;
    QPushButton *addButton;
    QStandardItemModel *questionsModel;
};

#endif // QUESTIONSVIEWER_H
