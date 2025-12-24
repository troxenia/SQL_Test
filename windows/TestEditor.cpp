#include "TestEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QMessageBox>
#include <QDialog>
#include <QTableWidget>
#include <QCheckBox>
#include <QHeaderView>
#include "database/DatabaseManager.h"

TestEditor::TestEditor(const QString &testName, const QString &subjectName, const User &currentUser, QWidget *parent)
    : QDialog(parent), testName(testName), subjectName(subjectName), currentUser(currentUser)
{
    isNewTest = testName.isEmpty();
    setWindowTitle(isNewTest ? "Создать тест" : "Редактировать тест");
    setupUI();
    loadSubjects();
    if (!isNewTest) {
        loadTestData();
    }
}

void TestEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *nameLabel = new QLabel("Название теста:");
    testNameEdit = new QLineEdit();
    mainLayout->addWidget(nameLabel);
    mainLayout->addWidget(testNameEdit);

    QLabel *subjectLabel = new QLabel("Предмет:");
    subjectCombo = new QComboBox();
    mainLayout->addWidget(subjectLabel);
    mainLayout->addWidget(subjectCombo);

    manageQuestionsButton = new QPushButton("Управление вопросами");
    mainLayout->addWidget(manageQuestionsButton);
    connect(manageQuestionsButton, &QPushButton::clicked, this, &TestEditor::onManageQuestions);

    questionsLabel = new QLabel("Вопросы: не выбрано");
    mainLayout->addWidget(questionsLabel);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    deleteButton = new QPushButton(isNewTest ? "Отмена" : "Удалить");
    saveButton = new QPushButton(isNewTest ? "Создать" : "Сохранить");

    buttonLayout->addWidget(deleteButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(saveButton);

    mainLayout->addLayout(buttonLayout);

    connect(deleteButton, &QPushButton::clicked, this, &TestEditor::onDelete);
    connect(saveButton, &QPushButton::clicked, this, &TestEditor::onSave);
}

void TestEditor::loadSubjects()
{
    subjectCombo->clear();
    auto subjects = DatabaseManager::instance().getSubjectsForUser(currentUser);
    for (const auto &s : subjects) {
        subjectCombo->addItem(s.name);
    }
}

void TestEditor::loadTestData()
{
    testNameEdit->setText(testName);
    int index = subjectCombo->findText(subjectName);
    if (index != -1)
        subjectCombo->setCurrentIndex(index);

    auto questions = DatabaseManager::instance().getTestQuestions(testName, subjectName);
    if (!questions.isEmpty()) {
        questionsLabel->setText("Вопросов: " + QString::number(questions.size()));
    }
}

bool TestEditor::validateForm()
{
    if (testNameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите название теста");
        return false;
    }

    if (subjectCombo->currentText().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите предмет");
        return false;
    }

    return true;
}

void TestEditor::onSave()
{
    if (!validateForm()) return;
    QString newTestName = testNameEdit->text().trimmed();
    QString newSubjectName = subjectCombo->currentText();
    bool success = false;
    if (isNewTest) {
        success = DatabaseManager::instance().createTest(newTestName, newSubjectName);
    } else {
        success = DatabaseManager::instance().updateTest(testName, subjectName, newTestName, newSubjectName);
    }
    if (success) {
        testName = newTestName;
        subjectName = newSubjectName;
        QMessageBox::information(this, "Успех", "Тест сохранен");
        emit testSaved();
        accept();
    } else {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить тест");
    }
}

void TestEditor::onDelete()
{
    if (isNewTest) {
        reject();
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
                                                              "Удалить тест?", QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteTest(testName, subjectName)) {
            QMessageBox::information(this, "Успех", "Тест удален");
            emit testSaved();
            accept();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось удалить тест");
        }
    }
}

void TestEditor::onManageQuestions()
{
    if (isNewTest) {
        QMessageBox::warning(this, "Предупреждение", "Сначала сохраните тест");
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle("Управление вопросами");
    dialog.setMinimumSize(600, 400);
    QVBoxLayout *dialogLayout = new QVBoxLayout(&dialog);
    QTableWidget *table = new QTableWidget(&dialog);
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels(QStringList() << "Название" << "Выбрать");

    auto allQuestions = DatabaseManager::instance().getQuestionsForUser();
    auto testQuestions = DatabaseManager::instance().getTestQuestions(testName, subjectName);

    table->setRowCount(allQuestions.size());
    for (int i = 0; i < allQuestions.size(); ++i) {
        QTableWidgetItem *titleItem = new QTableWidgetItem(allQuestions[i].title);
        table->setItem(i, 0, titleItem);

        QCheckBox *checkBox = new QCheckBox();
        checkBox->setChecked(testQuestions.contains(allQuestions[i].title));
        table->setCellWidget(i, 1, checkBox);
    }

    dialogLayout->addWidget(table);
    QPushButton *okButton = new QPushButton("OK");
    dialogLayout->addWidget(okButton);
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    if (dialog.exec() == QDialog::Accepted) {
        for (int i = 0; i < allQuestions.size(); ++i) {
            QString title = allQuestions[i].title;
            QCheckBox *checkBox = qobject_cast<QCheckBox*>(table->cellWidget(i, 1));
            if (checkBox) {
                bool shouldHave = checkBox->isChecked();
                bool hasQuestion = testQuestions.contains(title);
                if (shouldHave && !hasQuestion) {
                    DatabaseManager::instance().addQuestionToTest(testName, subjectName, title);
                } else if (!shouldHave && hasQuestion) {
                    DatabaseManager::instance().removeQuestionFromTest(testName, subjectName, title);
                }
            }
        }
        auto newQuestions = DatabaseManager::instance().getTestQuestions(testName, subjectName);
        questionsLabel->setText("Вопросов: " + QString::number(newQuestions.size()));
    }
}
