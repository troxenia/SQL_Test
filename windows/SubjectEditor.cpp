#include "SubjectEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include "database/DatabaseManager.h"

SubjectEditor::SubjectEditor(const QString &subjectName, QWidget *parent)
    : QDialog(parent), subjectName(subjectName)
{
    isNewSubject = subjectName.isEmpty();
    setWindowTitle(isNewSubject ? "Создать предмет" : "Редактировать предмет");
    setupUI();
    if (!isNewSubject) {
        loadSubjectData();
    }
}

void SubjectEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *nameLabel = new QLabel("Название предмета:");
    subjectNameEdit = new QLineEdit();
    mainLayout->addWidget(nameLabel);
    mainLayout->addWidget(subjectNameEdit);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *cancelButton = new QPushButton("Отмена");
    if (!isNewSubject) {
        deleteButton = new QPushButton("Удалить");
        buttonLayout->addWidget(deleteButton);
        connect(deleteButton, &QPushButton::clicked, this, &SubjectEditor::onDelete);
    } else {
        deleteButton = nullptr;
    }
    QPushButton *saveButton = new QPushButton(isNewSubject ? "Создать" : "Сохранить");
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(saveButton);
    mainLayout->addLayout(buttonLayout);

    connect(cancelButton, &QPushButton::clicked, this, &SubjectEditor::onCancel);
    connect(saveButton, &QPushButton::clicked, this, &SubjectEditor::onSave);
}

void SubjectEditor::loadSubjectData()
{
    subjectNameEdit->setText(subjectName);
}

bool SubjectEditor::validateForm()
{
    if (subjectNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите название предмета.");
        return false;
    }
    return true;
}

void SubjectEditor::onSave()
{
    if (!validateForm()) return;
    QString newName = subjectNameEdit->text().trimmed();
    bool success = false;
    if (isNewSubject) {
        success = DatabaseManager::instance().createSubject(newName);
    } else {
        success = DatabaseManager::instance().updateSubject(subjectName, newName);
    }
    if (success) {
        accept();
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить предмет");
    }
}

void SubjectEditor::onCancel()
{
    reject();
}

void SubjectEditor::onDelete()
{
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
                                                              "Удалить предмет \"" + subjectNameEdit->text() + "\"?", QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteSubject(subjectName)) {
            QMessageBox::information(this, "Успех", "Предмет удален");
            reject();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось удалить предмет");
        }
    }
}
