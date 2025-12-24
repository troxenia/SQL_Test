#include "QuestionEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include "database/DatabaseManager.h"

QuestionEditor::QuestionEditor(const QString &questionTitle, QWidget *parent)
    : QDialog(parent), questionTitle(questionTitle)
{
    isNewQuestion = questionTitle.isEmpty();
    setWindowTitle(isNewQuestion ? "Создать вопрос" : "Редактировать вопрос");
    setupUI();
    if (!isNewQuestion) {
        loadQuestionData();
    }
}

void QuestionEditor::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *titleLabel = new QLabel("Название вопроса:");
    titleEdit = new QLineEdit();
    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(titleEdit);

    QLabel *descriptionLabel = new QLabel("Описание вопроса:");
    descriptionEdit = new QTextEdit();
    descriptionEdit->setMaximumHeight(100);
    mainLayout->addWidget(descriptionLabel);
    mainLayout->addWidget(descriptionEdit);

    QLabel *imageLabelTitle = new QLabel("Ссылка на изображение (GitHub raw URL):");
    imageUrlEdit = new QLineEdit();
    mainLayout->addWidget(imageLabelTitle);
    mainLayout->addWidget(imageUrlEdit);

    QLabel *preprocessLabel = new QLabel("Препроцессинг SQL:");
    preprocessEdit = new QTextEdit();
    preprocessEdit->setMaximumHeight(80);
    mainLayout->addWidget(preprocessLabel);
    mainLayout->addWidget(preprocessEdit);

    QLabel *expectedLabel = new QLabel("Эталонный SQL:");
    expectedEdit = new QTextEdit();
    expectedEdit->setMaximumHeight(80);
    mainLayout->addWidget(expectedLabel);
    mainLayout->addWidget(expectedEdit);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    deleteButton = new QPushButton(isNewQuestion ? "Отмена" : "Удалить");
    saveButton = new QPushButton(isNewQuestion ? "Создать" : "Сохранить");

    buttonLayout->addWidget(deleteButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(saveButton);

    mainLayout->addLayout(buttonLayout);

    connect(deleteButton, &QPushButton::clicked, this, &QuestionEditor::onDelete);
    connect(saveButton, &QPushButton::clicked, this, &QuestionEditor::onSave);
}

void QuestionEditor::loadQuestionData()
{
    auto question = DatabaseManager::instance().getQuestion(questionTitle);
    titleEdit->setText(question.title);
    descriptionEdit->setText(question.description);
    preprocessEdit->setText(question.preprocessSql);
    expectedEdit->setText(question.expectedSql);
    imageUrlEdit->setText(question.imagePath);
}

bool QuestionEditor::validateForm()
{
    if (titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите название вопроса");
        return false;
    }

    if (descriptionEdit->toPlainText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите описание вопроса");
        return false;
    }

    if (expectedEdit->toPlainText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите постпроцессинг SQL");
        return false;
    }

    if (titleEdit->text().trimmed().length() > 50) {
        QMessageBox::warning(this, "Ошибка", "Название вопроса не должно превышать 50 символов");
        return false;
    }

    return true;
}

void QuestionEditor::onSave()
{
    if (!validateForm()) return;

    QString title = titleEdit->text().trimmed();
    QString imagePath = imageUrlEdit->text().trimmed();

    if (isNewQuestion) {
        bool success = DatabaseManager::instance().createQuestion(
            title,
            descriptionEdit->toPlainText().trimmed(),
            imagePath,
            preprocessEdit->toPlainText().trimmed(),
            expectedEdit->toPlainText().trimmed()
            );
        if (success) {
            QMessageBox::information(this, "Успех", "Вопрос создан");
            accept();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось создать вопрос");
        }
    } else {
        bool success = DatabaseManager::instance().updateQuestion(
            questionTitle,
            title,
            descriptionEdit->toPlainText().trimmed(),
            imagePath,
            preprocessEdit->toPlainText().trimmed(),
            expectedEdit->toPlainText().trimmed()
            );
        if (success) {
            questionTitle = title;
            QMessageBox::information(this, "Успех", "Вопрос сохранен");
            accept();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось сохранить вопрос");
        }
    }
}

void QuestionEditor::onDelete()
{
    if (isNewQuestion) {
        reject();
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
                                                              "Удалить вопрос?", QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        if (DatabaseManager::instance().deleteQuestion(questionTitle)) {
            QMessageBox::information(this, "Успех", "Вопрос удален");
            accept();
        } else {
            QMessageBox::critical(this, "Ошибка", "Не удалось удалить вопрос");
        }
    }
}
