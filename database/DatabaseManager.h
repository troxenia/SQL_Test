#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QVector>
#include <QString>
#include "models/User.h"

struct GroupInfo {
    QString name;
    QString teacherUsername;
    QString teacherName;
};

struct SubjectInfo {
    QString name;
};

struct QuestionInfo {
    QString title;
    QString description;
    QString imagePath;
    QString preprocessSql;
    QString expectedSql;
};

struct TestInfo {
    QString name;
    QString subjectName;
};

struct StudentAnswer
{
    int attemptId = -1;
    int questionId = -1;
    QString studentSql;
    int score = 0;
};

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager& instance();
    ~DatabaseManager();

    bool connectToServer(const QString &host, int port,
                         const QString &database,
                         const QString &username,
                         const QString &password);

    User authenticate(const QString &username, const QString &password);
    bool registerUser(const QString &username,
                      const QString &firstName,
                      const QString &lastName,
                      const QString &password);
    bool usernameExists(const QString &username);
    QVector<User> getAllUsers();
    bool updateUserRole(const QString &username, UserRole newRole);
    bool deleteUser(const QString &username);

    QVector<GroupInfo> getGroupsForUser(const User &user);
    QVector<QString> getGroupSubjects(const QString &groupName);
    QVector<QString> getGroupStudents(const QString &groupName);
    bool createGroup(const QString &groupName, const QString &teacherUsername);
    bool updateGroup(const QString &oldGroupName, const QString &newGroupName, const QString &teacherUsername);
    bool deleteGroup(const QString &groupName);
    bool groupExists(const QString &groupName);

    bool addSubjectToGroup(const QString &groupName, const QString &subjectName);
    bool removeSubjectFromGroup(const QString &groupName, const QString &subjectName);
    bool addStudentToGroup(const QString &groupName, const QString &studentUsername);
    bool removeStudentFromGroup(const QString &groupName, const QString &studentUsername);

    QVector<SubjectInfo> getSubjectsForUser(const User &user);
    bool createSubject(const QString &subjectName);
    bool updateSubject(const QString &oldSubjectName, const QString &newSubjectName);
    bool deleteSubject(const QString &subjectName);

    QVector<QuestionInfo> getQuestionsForUser();
    QuestionInfo getQuestion(const QString &questionTitle);
    bool createQuestion(const QString &title,
                       const QString &description,
                       const QString &imagePath,
                       const QString &preprocessSql,
                       const QString &expectedSql);
    bool updateQuestion(const QString &oldTitle,
                        const QString &title,
                        const QString &description,
                        const QString &imagePath,
                        const QString &preprocessSql,
                        const QString &expectedSql);
    bool deleteQuestion(const QString &questionTitle);

    TestInfo getTest(const QString &testName, const QString &subjectName);
    bool createTest(const QString &testName, const QString &subjectName);
    bool updateTest(const QString &oldTestName,
                    const QString &oldSubjectName,
                    const QString &newTestName,
                    const QString &newSubjectName);
    bool deleteTest(const QString &testName, const QString &subjectName);
    bool addQuestionToTest(const QString &testName,
                           const QString &subjectName,
                           const QString &questionTitle);
    bool removeQuestionFromTest(const QString &testName, const QString &subjectName, const QString &questionTitle);
    QVector<QString> getTestQuestions(const QString &testName, const QString &subjectName);
    QVector<TestInfo> getTestsForSubject(const QString &subjectName, const User &user);

    bool saveStudentAnswer(const QString &studentUsername,
                                            const QString &testName,
                                            const QString &subjectName,
                                            const QString &questionTitle,
                                            const QString &studentSql,
                                            int score);
    int getStudentScoreForQuestion(const QString &studentUsername,
                                   const QString &testName,
                                   const QString &subjectName,
                                   const QString &questionTitle);
    QMap<QString, int> getStudentSubjectTotalScores(const QString &studentUsername);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    QString hashPassword(const QString &password);
    User getUserFromQuery(const QSqlQuery &query);

    QSqlDatabase db;
};

#endif // DATABASEMANAGER_H
