#ifndef TESTEDITOR_H
#define TESTEDITOR_H

#include <QDialog>
#include "models/User.h"

class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;

class TestEditor : public QDialog
{
    Q_OBJECT

public:
    explicit TestEditor(const QString &testName, const QString &subjectName, const User &currentUser, QWidget *parent = nullptr);

signals:
    void testSaved();
    void editingCancelled();

private slots:
    void onManageQuestions();
    void onSave();
    void onDelete();

private:
    void setupUI();
    void loadTestData();
    void loadSubjects();
    bool validateForm();

    bool isNewTest;
    QString testName;
    QString subjectName;
    User currentUser;

    QLineEdit *testNameEdit;
    QComboBox *subjectCombo;
    QPushButton *deleteButton;
    QPushButton *saveButton;
    QPushButton *manageQuestionsButton;
    QLabel *questionsLabel;
};

#endif // TESTEDITOR_H
