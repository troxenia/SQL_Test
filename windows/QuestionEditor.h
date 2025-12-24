#ifndef QUESTIONEDITOR_H
#define QUESTIONEDITOR_H

#include <QDialog>

class QLineEdit;
class QTextEdit;
class QPushButton;
class QLabel;

class QuestionEditor : public QDialog
{
    Q_OBJECT

public:
    explicit QuestionEditor(const QString &questionTitle, QWidget *parent = nullptr);

signals:
    void editingCancelled();

private slots:
    void onSave();
    void onDelete();

private:
    void setupUI();
    void loadQuestionData();
    bool validateForm();
    void saveQuestion();
    void deleteQuestion();

    bool isNewQuestion;
    QString questionTitle;

    QLineEdit *titleEdit;
    QTextEdit *descriptionEdit;
    QLineEdit *imageUrlEdit;
    QTextEdit *preprocessEdit;
    QTextEdit *expectedEdit;
    QPushButton *deleteButton;
    QPushButton *saveButton;
};

#endif // QUESTIONEDITOR_H
