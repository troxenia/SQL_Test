#ifndef QUESTIONVIEWER_H
#define QUESTIONVIEWER_H

#include <QWidget>
#include <QSqlDatabase>
#include <QMap>
#include <QList>
#include "models/User.h"

class QLabel;
class QTextEdit;
class QPushButton;
class QScrollArea;
class QTableWidget;
struct QueryResult;

class QuestionViewer : public QWidget
{
    Q_OBJECT

public:
    explicit QuestionViewer(const QString &questionTitle,
                            const QString &testName,
                            const QString &subjectName,
                            const User &currentUser,
                            QWidget *parent = nullptr);
    ~QuestionViewer();

    static void closeAllForQuestion(const QString &questionTitle);
    void loadQuestionData();

signals:
    void editRequested(const QString &questionTitle);
    void answerSubmitted();

private slots:
    void onCheckAnswer();
    void onEditClicked();

private:
    void setupUI();
    void loadImageFromFile(const QString &filePath);
    void loadImage(const QPixmap &pixmap);
    QueryResult fetchQueryResult(QSqlQuery &q);
    int executeStudentAnswer(const QString &studentSql);

    QString questionTitle;
    QString testName;
    QString subjectName;
    User currentUser;

    static QMap<QString, QList<QuestionViewer*>> viewersByQuestionId;

    QLabel *titleLabel;
    QLabel *descriptionLabel;
    QLabel *imageLabel;
    QTextEdit *answerEdit;
    QLabel *resultLabel;
    QPushButton *checkButton;
    QPushButton *editButton;
    QTableWidget *previewTable;
};

#endif // QUESTIONVIEWER_H
