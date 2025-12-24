#include "QuestionViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QPixmap>
#include <QTableWidget>
#include <QMessageBox>
#include <QFile>
#include <QTemporaryFile>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QRegularExpression>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include "database/DatabaseManager.h"

QMap<QString, QList<QuestionViewer*>>QuestionViewer::viewersByQuestionId;

struct QueryResult {
    std::vector<QString> columns;
    std::vector<std::vector<QString>> rows;
};

QuestionViewer::QuestionViewer(const QString &questionTitle,
                               const QString &testName,
                               const QString &subjectName,
                               const User &currentUser, QWidget *parent) :
    QWidget(parent),
    questionTitle(questionTitle),
    testName(testName),
    subjectName(subjectName),
    currentUser(currentUser)
{
    setupUI();
    loadQuestionData();
    viewersByQuestionId[questionTitle].append(this);
}

QuestionViewer::~QuestionViewer()
{
    auto& list = viewersByQuestionId[questionTitle];
    list.removeAll(this);
    if (list.isEmpty())
        viewersByQuestionId.remove(questionTitle);
}

void QuestionViewer::closeAllForQuestion(const QString &questionTitle)
{
    auto list = viewersByQuestionId.value(questionTitle);
    for (QuestionViewer* viewer : list) {
        viewer->deleteLater();
    }
    viewersByQuestionId.remove(questionTitle);
}

void QuestionViewer::setupUI()
{
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);

    QWidget *scrollContent = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(scrollContent);

    titleLabel = new QLabel();
    mainLayout->addWidget(titleLabel);

    descriptionLabel = new QLabel();
    descriptionLabel->setWordWrap(true);
    mainLayout->addWidget(descriptionLabel);

    imageLabel = new QLabel();
    imageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    imageLabel->setMaximumHeight(400);
    imageLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(imageLabel);

    QLabel *answerPrompt = new QLabel("Ваш SQL-запрос:");
    mainLayout->addWidget(answerPrompt);

    answerEdit = new QTextEdit();
    mainLayout->addWidget(answerEdit);

    previewTable = new QTableWidget();
    previewTable->setMaximumHeight(150);
    previewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(previewTable);

    resultLabel = new QLabel("Результат: 0");
    mainLayout->addWidget(resultLabel);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    checkButton = new QPushButton("Проверить");
    buttonLayout->addWidget(checkButton);

    if (currentUser.role == UserRole::Admin || currentUser.role == UserRole::Teacher) {
        editButton = new QPushButton("Редактировать");
        buttonLayout->addWidget(editButton);
        connect(editButton, &QPushButton::clicked, this, &QuestionViewer::onEditClicked);
    }

    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    connect(checkButton, &QPushButton::clicked, this, &QuestionViewer::onCheckAnswer);

    scrollArea->setWidget(scrollContent);
    outerLayout->addWidget(scrollArea);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void QuestionViewer::loadQuestionData()
{
    auto question = DatabaseManager::instance().getQuestion(questionTitle);
    titleLabel->setText(question.title);
    descriptionLabel->setText(question.description);

    QString imagePath = question.imagePath;
    if (imagePath.isEmpty()) {
        imageLabel->hide();
        return;
    }

    QUrl url(imagePath);
    if (url.isLocalFile() || QFile::exists(imagePath)) {
        loadImageFromFile(imagePath);
    } else if (url.isValid() && (url.scheme() == "http" || url.scheme() == "https")) {
        imageLabel->setText("Загрузка изображения...");
        imageLabel->show();

        QNetworkAccessManager *manager = new QNetworkAccessManager(this);
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        request.setRawHeader("User-Agent", "Mozilla/5.0 (Qt App)");

        QNetworkReply *reply = manager->get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, manager]() {
            if (reply->error() == QNetworkReply::NoError) {
                QPixmap pixmap;
                pixmap.loadFromData(reply->readAll());
                if (!pixmap.isNull()) {
                    if (pixmap.width() > 600 || pixmap.height() > 400) {
                        pixmap = pixmap.scaled(600, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    }
                    imageLabel->setPixmap(pixmap);
                } else {
                    imageLabel->setText("Недопустимый формат изображения");
                }
            } else {
                imageLabel->setText("Ошибка загрузки изображения");
            }
            reply->deleteLater();
        });
    } else {
        imageLabel->hide();
    }
}

void QuestionViewer::loadImage(const QPixmap &pixmap)
{
    QPixmap scaled = pixmap;
    if (scaled.width() > 600 || scaled.height() > 400)
        scaled = pixmap.scaled(600, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    imageLabel->setPixmap(scaled);
    imageLabel->show();
}

void QuestionViewer::loadImageFromFile(const QString &filePath)
{
    QPixmap pixmap(filePath);
    if (!pixmap.isNull()) {
        if (pixmap.width() > 600 || pixmap.height() > 400) {
            pixmap = pixmap.scaled(600, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        imageLabel->setPixmap(pixmap);
        imageLabel->show();
    } else {
        imageLabel->hide();
    }
}

int QuestionViewer::executeStudentAnswer(const QString &studentSql)
{
    QString cleanSql = studentSql.trimmed();
    if (!QRegularExpression(R"(^\s*SELECT\b)", QRegularExpression::CaseInsensitiveOption)
             .match(cleanSql).hasMatch()) {
        QMessageBox::warning(this, "Ошибка", "Разрешены только SELECT-запросы.");
        return 0;
    }

    QSqlDatabase tempDb = QSqlDatabase::addDatabase("QSQLITE", "temp_connection");
    tempDb.setDatabaseName(":memory:");
    if (!tempDb.open()) {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать временную БД.");
        QSqlDatabase::removeDatabase("temp_connection");
        return 0;
    }

    auto question = DatabaseManager::instance().getQuestion(questionTitle);

    QSqlQuery preQuery(tempDb);
    for (const QString &cmd : question.preprocessSql.split(';', Qt::SkipEmptyParts)) {
        QString trimmed = cmd.trimmed();
        if (!trimmed.isEmpty()) {
            if (!preQuery.exec(trimmed)) {
                QMessageBox::warning(this, "Ошибка препроцесса", preQuery.lastError().text());
                tempDb.close();
                QSqlDatabase::removeDatabase("temp_connection");
                return 0;
            }
        }
    }

    QSqlQuery expectedQuery(tempDb);
    if (!expectedQuery.exec(question.expectedSql)) {
        QMessageBox::warning(this, "Ошибка эталонного запроса", expectedQuery.lastError().text());
        tempDb.close();
        QSqlDatabase::removeDatabase("temp_connection");
        return 0;
    }
    auto expectedResult = fetchQueryResult(expectedQuery);

    QSqlQuery studentQuery(tempDb);
    if (!studentQuery.exec(studentSql)) {
        QMessageBox::warning(this, "Ошибка SQL студента", studentQuery.lastError().text());
        tempDb.close();
        QSqlDatabase::removeDatabase("temp_connection");
        return 0;
    }
    auto studentResult = fetchQueryResult(studentQuery);

    previewTable->clear();
    previewTable->setRowCount(0);
    previewTable->setColumnCount(0);

    const auto& rows = studentResult.rows;
    const auto& columns = studentResult.columns;

    size_t previewRowCount = std::min(size_t(5), rows.size());

    if (!columns.empty()) {
        previewTable->setColumnCount(static_cast<int>(columns.size()));
        for (size_t c = 0; c < columns.size(); ++c) {
            previewTable->setHorizontalHeaderItem(static_cast<int>(c), new QTableWidgetItem(columns[c]));
        }
    }

    if (previewRowCount > 0) {
        previewTable->setRowCount(static_cast<int>(previewRowCount));
        for (size_t r = 0; r < previewRowCount; ++r) {
            for (size_t c = 0; c < rows[r].size(); ++c) {
                previewTable->setItem(static_cast<int>(r), static_cast<int>(c),
                                      new QTableWidgetItem(rows[r][c]));
            }
        }
    } else if (!rows.empty()) {
        previewTable->setRowCount(1);
        previewTable->setColumnCount(1);
        previewTable->setItem(0, 0, new QTableWidgetItem(rows[0].empty() ? "" : rows[0][0]));
    } else {
        previewTable->setRowCount(0);
    }
    previewTable->show();

    bool columnsMatch = (expectedResult.columns == studentResult.columns);
    bool rowsMatch = (expectedResult.rows == studentResult.rows);

    int score = (columnsMatch && rowsMatch) ? 1 : 0;

    tempDb.close();
    QSqlDatabase::removeDatabase("temp_connection");
    return score;
}

QueryResult QuestionViewer::fetchQueryResult(QSqlQuery &q)
{
    QueryResult res;
    QSqlRecord rec = q.record();
    int colCount = rec.count();
    res.columns.resize(colCount);
    for (int i = 0; i < colCount; ++i)
        res.columns[i] = rec.fieldName(i);

    while (q.next()) {
        std::vector<QString> row;
        for (int i = 0; i < colCount; ++i) {
            row.push_back(q.value(i).toString());
        }
        res.rows.push_back(row);
    }
    return res;
}

void QuestionViewer::onCheckAnswer()
{
    QString studentSql = answerEdit->toPlainText().trimmed();
    if (studentSql.isEmpty()) {
        QMessageBox::warning(this, "Предупреждение", "Введите SQL-запрос");
        return;
    }
    int score = executeStudentAnswer(studentSql);
    if (currentUser.role == UserRole::Student) {
        DatabaseManager::instance().saveStudentAnswer(currentUser.username,
                                                      testName, subjectName,
                                                      questionTitle, studentSql, score);
        emit answerSubmitted();
    }
    resultLabel->setText("Результат: " + QString::number(score));
    QMessageBox::information(this, "Проверка", "Результат: " + QString::number(score));
}

void QuestionViewer::onEditClicked()
{
    emit editRequested(questionTitle);
}
