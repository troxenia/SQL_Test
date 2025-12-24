#include "DatabaseManager.h"
#include <QCryptographicHash>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QFileInfo>

#include <QDebug>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) {
        db.close();
    }
}

bool DatabaseManager::connectToServer(const QString &host, int port,
                                      const QString &database,
                                      const QString &username,
                                      const QString &password)
{
    db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(host);
    db.setPort(port);
    db.setDatabaseName(database);
    db.setUserName(username);
    db.setPassword(password);
    return db.open();
}

QString DatabaseManager::hashPassword(const QString &password)
{
    QByteArray hash = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256);
    return QString(hash.toHex());
}

User DatabaseManager::getUserFromQuery(const QSqlQuery &query)
{
    User user;
    user.username = query.value(0).toString();
    user.firstName = query.value(1).toString();
    user.lastName = query.value(2).toString();
    user.role = User::stringToRole(query.value(3).toString());
    return user;
}

User DatabaseManager::authenticate(const QString &username, const QString &password)
{
    User user;
    QSqlQuery query(db);
    query.prepare("SELECT username, first_name, last_name, role FROM sql_test_users "
                  "WHERE username = ? AND password_hash = ?");
    query.addBindValue(username);
    query.addBindValue(hashPassword(password));
    if (query.exec() && query.next()) {
        user = getUserFromQuery(query);
    }
    return user;
}

bool DatabaseManager::registerUser(const QString &username,
                                   const QString &firstName,
                                   const QString &lastName,
                                   const QString &password)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_users (username, first_name, last_name, role, password_hash) "
                  "VALUES (?, ?, ?, 'disabled', ?)");
    query.addBindValue(username);
    query.addBindValue(firstName);
    query.addBindValue(lastName);
    query.addBindValue(hashPassword(password));
    return query.exec();
}

bool DatabaseManager::usernameExists(const QString &username)
{
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM sql_test_users WHERE username = ?");
    query.addBindValue(username);
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    return false;
}

QVector<User> DatabaseManager::getAllUsers()
{
    QVector<User> users;
    QSqlQuery query(db);
    query.prepare("SELECT username, first_name, last_name, role FROM sql_test_users ORDER BY username");
    if (query.exec()) {
        while (query.next()) {
            users.append(getUserFromQuery(query));
        }
    }
    return users;
}

bool DatabaseManager::updateUserRole(const QString &username, UserRole newRole)
{
    QSqlQuery query(db);
    User tempUser;
    tempUser.role = newRole;
    QString roleStr = tempUser.roleToString();
    query.prepare("UPDATE sql_test_users SET role = ? WHERE username = ?");
    query.addBindValue(roleStr);
    query.addBindValue(username);
    return query.exec();
}

bool DatabaseManager::deleteUser(const QString &username)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_users WHERE username = ?");
    query.addBindValue(username);
    return query.exec();
}

QVector<GroupInfo> DatabaseManager::getGroupsForUser(const User &user)
{
    QVector<GroupInfo> groups;
    QSqlQuery query(db);
    if (user.role == UserRole::Student) {
        query.prepare("SELECT DISTINCT g.group_name, g.teacher_username, "
                      "u.first_name, u.last_name "
                      "FROM sql_test_groups g "
                      "JOIN sql_test_users u ON g.teacher_username = u.username "
                      "JOIN sql_test_student_groups sg ON g.group_name = sg.group_name "
                      "WHERE sg.student_username = ? "
                      "ORDER BY g.group_name");
        query.addBindValue(user.username);
    } else if (user.role == UserRole::Teacher) {
        query.prepare("SELECT g.group_name, g.teacher_username, "
                      "u.first_name, u.last_name "
                      "FROM sql_test_groups g "
                      "JOIN sql_test_users u ON g.teacher_username = u.username "
                      "WHERE g.teacher_username = ? "
                      "ORDER BY g.group_name");
        query.addBindValue(user.username);
    } else {
        query.prepare("SELECT g.group_name, g.teacher_username, "
                      "u.first_name, u.last_name "
                      "FROM sql_test_groups g "
                      "JOIN sql_test_users u ON g.teacher_username = u.username "
                      "ORDER BY g.group_name");
    }
    if (query.exec()) {
        while (query.next()) {
            GroupInfo group;
            group.name = query.value(0).toString();
            group.teacherUsername = query.value(1).toString();
            group.teacherName = QString("%1 %2").arg(query.value(2).toString(), query.value(3).toString());
            groups.append(group);
        }
    }
    return groups;
}

QVector<QString> DatabaseManager::getGroupSubjects(const QString &groupName)
{
    QVector<QString> subjects;
    QSqlQuery query(db);
    query.prepare("SELECT s.subject_name "
                  "FROM sql_test_group_subjects gs "
                  "JOIN sql_test_subjects s ON gs.subject_name = s.subject_name "
                  "WHERE gs.group_name = ? ORDER BY s.subject_name");
    query.addBindValue(groupName);
    if (query.exec()) {
        while (query.next()) {
            subjects.append(query.value(0).toString());
        }
    }
    return subjects;
}

QVector<QString> DatabaseManager::getGroupStudents(const QString &groupName)
{
    QVector<QString> students;
    QSqlQuery query(db);
    query.prepare("SELECT student_username FROM sql_test_student_groups WHERE group_name = ? ORDER BY student_username");
    query.addBindValue(groupName);
    if (query.exec()) {
        while (query.next()) {
            students.append(query.value(0).toString());
        }
    }
    return students;
}

QVector<SubjectInfo> DatabaseManager::getSubjectsForUser(const User &user)
{
    QVector<SubjectInfo> subjects;
    QSqlQuery query(db);
    if (user.role == UserRole::Student) {
        query.prepare("SELECT DISTINCT s.subject_name "
                      "FROM sql_test_subjects s "
                      "JOIN sql_test_group_subjects gs ON s.subject_name = gs.subject_name "
                      "JOIN sql_test_student_groups sg ON gs.group_name = sg.group_name "
                      "WHERE sg.student_username = ? "
                      "ORDER BY s.subject_name");
        query.addBindValue(user.username);
    } else if (user.role == UserRole::Teacher) {
        query.prepare("SELECT DISTINCT s.subject_name "
                      "FROM sql_test_subjects s "
                      "JOIN sql_test_group_subjects gs ON s.subject_name = gs.subject_name "
                      "JOIN sql_test_groups g ON gs.group_name = g.group_name "
                      "WHERE g.teacher_username = ? "
                      "ORDER BY s.subject_name");
        query.addBindValue(user.username);
    } else {
        query.prepare("SELECT subject_name FROM sql_test_subjects ORDER BY subject_name");
    }
    if (query.exec()) {
        while (query.next()) {
            SubjectInfo subject;
            subject.name = query.value(0).toString();
            subjects.append(subject);
        }
    }
    return subjects;
}

QVector<QuestionInfo> DatabaseManager::getQuestionsForUser()
{
    QVector<QuestionInfo> questions;
    QSqlQuery query(db);
    query.prepare("SELECT q.question_title, q.description, q.image_path, "
                  "q.preprocess_sql, q.expected_sql "
                  "FROM sql_test_questions q "
                  "ORDER BY q.question_title");
    if (query.exec()) {
        while (query.next()) {
            QuestionInfo question;
            question.title = query.value(0).toString();
            question.description = query.value(1).toString();
            question.imagePath = query.value(2).toString();
            question.preprocessSql = query.value(3).toString();
            question.expectedSql = query.value(4).toString();
            questions.append(question);
        }
    }
    return questions;
}

bool DatabaseManager::createGroup(const QString &groupName, const QString &teacherUsername)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_groups (group_name, teacher_username) VALUES ($1, $2)");
    query.addBindValue(groupName);
    query.addBindValue(teacherUsername);
    return query.exec();
}

bool DatabaseManager::updateGroup(const QString &oldGroupName, const QString &newGroupName, const QString &teacherUsername)
{
    QSqlQuery query(db);
    query.prepare("UPDATE sql_test_groups SET group_name = ?, teacher_username = ? WHERE group_name = ?");
    query.addBindValue(newGroupName);
    query.addBindValue(teacherUsername);
    query.addBindValue(oldGroupName);
    return query.exec();
}

bool DatabaseManager::deleteGroup(const QString &groupName)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_groups WHERE group_name = ?");
    query.addBindValue(groupName);
    return query.exec();
}

bool DatabaseManager::groupExists(const QString &groupName)
{
    QSqlQuery query(db);
    query.prepare("SELECT 1 FROM sql_test_groups WHERE group_name = ?");
    query.addBindValue(groupName);
    return query.exec() && query.next();
}

bool DatabaseManager::addSubjectToGroup(const QString &groupName, const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_group_subjects (group_name, subject_name) VALUES (?, ?)");
    query.addBindValue(groupName);
    query.addBindValue(subjectName);
    return query.exec();
}

bool DatabaseManager::removeSubjectFromGroup(const QString &groupName, const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_group_subjects WHERE group_name = ? AND subject_name = ?");
    query.addBindValue(groupName);
    query.addBindValue(subjectName);
    return query.exec();
}

bool DatabaseManager::addStudentToGroup(const QString &groupName, const QString &studentUsername)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_student_groups (student_username, group_name) VALUES (?, ?)");
    query.addBindValue(studentUsername);
    query.addBindValue(groupName);
    return query.exec();
}

bool DatabaseManager::removeStudentFromGroup(const QString &groupName, const QString &studentUsername)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_student_groups WHERE group_name = ? AND student_username = ?");
    query.addBindValue(groupName);
    query.addBindValue(studentUsername);
    return query.exec();
}

bool DatabaseManager::createSubject(const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_subjects (subject_name) VALUES (?)");
    query.addBindValue(subjectName);
    return query.exec();
}

bool DatabaseManager::updateSubject(const QString &oldSubjectName, const QString &newSubjectName)
{
    QSqlQuery query(db);
    query.prepare("UPDATE sql_test_subjects SET subject_name = ? WHERE subject_name = ?");
    query.addBindValue(newSubjectName);
    query.addBindValue(oldSubjectName);
    return query.exec();
}

bool DatabaseManager::deleteSubject(const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_subjects WHERE subject_name = ?");
    query.addBindValue(subjectName);
    return query.exec();
}

QuestionInfo DatabaseManager::getQuestion(const QString &questionTitle)
{
    QuestionInfo question;
    QSqlQuery query(db);
    query.prepare("SELECT q.question_title, q.description, q.image_path, "
                  "q.preprocess_sql, q.expected_sql "
                  "FROM sql_test_questions q "
                  "WHERE q.question_title = ?");
    query.addBindValue(questionTitle);
    if (query.exec() && query.next()) {
        question.title = query.value(0).toString();
        question.description = query.value(1).toString();
        question.imagePath = query.value(2).toString();
        question.preprocessSql = query.value(3).toString();
        question.expectedSql = query.value(4).toString();
    }
    return question;
}

bool DatabaseManager::createQuestion(const QString &title, const QString &description,
                                     const QString &imagePath, const QString &preprocessSql,
                                     const QString &expectedSql)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_questions "
                  "(question_title, description, image_path, preprocess_sql, expected_sql) "
                  "VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(title);
    query.addBindValue(description);
    query.addBindValue(imagePath);
    query.addBindValue(preprocessSql);
    query.addBindValue(expectedSql);
    return query.exec();
}

bool DatabaseManager::updateQuestion(const QString &oldTitle, const QString &title, const QString &description,
                                     const QString &imagePath, const QString &preprocessSql,
                                     const QString &expectedSql)
{
    QSqlQuery query(db);
    query.prepare("UPDATE sql_test_questions "
                  "SET question_title = ?, description = ?, image_path = ?, "
                  "preprocess_sql = ?, expected_sql = ? "
                  "WHERE question_title = ?");
    query.addBindValue(title);
    query.addBindValue(description);
    query.addBindValue(imagePath);
    query.addBindValue(preprocessSql);
    query.addBindValue(expectedSql);
    query.addBindValue(oldTitle);
    return query.exec();
}

bool DatabaseManager::deleteQuestion(const QString &questionTitle)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_questions WHERE question_title = ?");
    query.addBindValue(questionTitle);
    return query.exec();
}

TestInfo DatabaseManager::getTest(const QString &testName, const QString &subjectName)
{
    TestInfo test;
    QSqlQuery query(db);
    query.prepare("SELECT test_name, subject_name FROM sql_test_tests WHERE test_name = ? AND subject_name = ?");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    if (query.exec() && query.next()) {
        test.name = query.value(0).toString();
        test.subjectName = query.value(1).toString();
    }
    return test;
}

bool DatabaseManager::createTest(const QString &testName, const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_tests (test_name, subject_name) VALUES (?, ?)");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    return query.exec();
}

bool DatabaseManager::updateTest(const QString &oldTestName, const QString &oldSubjectName,
                                 const QString &newTestName, const QString &newSubjectName)
{
    QSqlQuery query(db);
    query.prepare("UPDATE sql_test_tests SET test_name = ?, subject_name = ? WHERE test_name = ? AND subject_name = ?");
    query.addBindValue(newTestName);
    query.addBindValue(newSubjectName);
    query.addBindValue(oldTestName);
    query.addBindValue(oldSubjectName);
    return query.exec();
}

bool DatabaseManager::deleteTest(const QString &testName, const QString &subjectName)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_tests WHERE test_name = ? AND subject_name = ?");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    return query.exec();
}

bool DatabaseManager::addQuestionToTest(const QString &testName, const QString &subjectName, const QString &questionTitle)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_test_questions (test_name, subject_name, question_title) VALUES (?, ?, ?)");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    query.addBindValue(questionTitle);
    return query.exec();
}

bool DatabaseManager::removeQuestionFromTest(const QString &testName, const QString &subjectName, const QString &questionTitle)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM sql_test_test_questions WHERE test_name = ? AND subject_name = ? AND question_title = ?");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    query.addBindValue(questionTitle);
    return query.exec();
}

QVector<QString> DatabaseManager::getTestQuestions(const QString &testName, const QString &subjectName)
{
    QVector<QString> questions;
    QSqlQuery query(db);
    query.prepare("SELECT question_title FROM sql_test_test_questions WHERE test_name = ? AND subject_name = ? ORDER BY question_title");
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    if (query.exec()) {
        while (query.next()) {
            questions.append(query.value(0).toString());
        }
    }
    return questions;
}

QVector<TestInfo> DatabaseManager::getTestsForSubject(const QString &subjectName, const User &user)
{
    QVector<TestInfo> tests;
    QSqlQuery query(db);
    if (user.role == UserRole::Student) {
        query.prepare("SELECT DISTINCT t.test_name, t.subject_name "
                      "FROM sql_test_tests t "
                      "JOIN sql_test_group_subjects gs ON t.subject_name = gs.subject_name "
                      "JOIN sql_test_student_groups sg ON gs.group_name = sg.group_name "
                      "WHERE t.subject_name = ? AND sg.student_username = ? "
                      "ORDER BY t.test_name");
        query.addBindValue(subjectName);
        query.addBindValue(user.username);
    } else if (user.role == UserRole::Teacher) {
        query.prepare("SELECT DISTINCT t.test_name, t.subject_name "
                      "FROM sql_test_tests t "
                      "JOIN sql_test_group_subjects gs ON t.subject_name = gs.subject_name "
                      "JOIN sql_test_groups g ON gs.group_name = g.group_name "
                      "WHERE t.subject_name = ? AND g.teacher_username = ? "
                      "ORDER BY t.test_name");
        query.addBindValue(subjectName);
        query.addBindValue(user.username);
    } else {
        query.prepare("SELECT test_name, subject_name FROM sql_test_tests "
                      "WHERE subject_name = ? ORDER BY test_name");
        query.addBindValue(subjectName);
    }
    if (query.exec()) {
        while (query.next()) {
            TestInfo test;
            test.name = query.value(0).toString();
            test.subjectName = query.value(1).toString();
            tests.append(test);
        }
    }
    return tests;
}

bool DatabaseManager::saveStudentAnswer(const QString &studentUsername,
                                        const QString &testName,
                                        const QString &subjectName,
                                        const QString &questionTitle,
                                        const QString &studentSql,
                                        int score)
{
    QSqlQuery query(db);
    query.prepare("INSERT INTO sql_test_student_answers "
                  "(student_username, test_name, subject_name, question_title, student_sql, score) "
                  "VALUES (?, ?, ?, ?, ?, ?) "
                  "ON CONFLICT (student_username, test_name, subject_name, question_title) "
                  "DO UPDATE SET student_sql = EXCLUDED.student_sql, score = EXCLUDED.score");
    query.addBindValue(studentUsername);
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    query.addBindValue(questionTitle);
    query.addBindValue(studentSql);
    query.addBindValue(score);
    return query.exec();
}

int DatabaseManager::getStudentScoreForQuestion(const QString &studentUsername,
                                                const QString &testName,
                                                const QString &subjectName,
                                                const QString &questionTitle)
{
    QSqlQuery query(db);
    query.prepare("SELECT COALESCE(score, 0) "
                  "FROM sql_test_student_answers "
                  "WHERE student_username = ? AND test_name = ? AND subject_name = ? AND question_title = ?");
    query.addBindValue(studentUsername);
    query.addBindValue(testName);
    query.addBindValue(subjectName);
    query.addBindValue(questionTitle);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

QMap<QString, int> DatabaseManager::getStudentSubjectTotalScores(const QString &studentUsername)
{
    QMap<QString, int> ratings;
    QSqlQuery query(db);
    query.prepare(
        "SELECT sa.subject_name, COALESCE(SUM(sa.score), 0) AS total_score "
        "FROM sql_test_student_answers sa "
        "WHERE sa.student_username = ? "
        "GROUP BY sa.subject_name"
        );
    query.addBindValue(studentUsername);

    if (query.exec()) {
        while (query.next()) {
            QString subject = query.value(0).toString();
            int total = query.value(1).toInt();
            ratings[subject] = total;
        }
    }
    return ratings;
}
