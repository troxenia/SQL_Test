#ifndef SUBJECTEDITOR_H
#define SUBJECTEDITOR_H

#include <QDialog>

class QLineEdit;
class QPushButton;

class SubjectEditor : public QDialog
{
    Q_OBJECT
public:
    explicit SubjectEditor(const QString &subjectName, QWidget *parent = nullptr);

private slots:
    void onSave();
    void onCancel();
    void onDelete();

private:
    void setupUI();
    void loadSubjectData();
    bool validateForm();

    bool isNewSubject;
    QString subjectName;
    QLineEdit *subjectNameEdit = nullptr;
    QPushButton *deleteButton = nullptr;
};

#endif // SUBJECTEDITOR_H
