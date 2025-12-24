#ifndef USER_H
#define USER_H

#include <QString>

enum class UserRole
{
    Admin,
    Teacher,
    Student,
    Disabled
};

struct User
{
    QString username;
    QString firstName;
    QString lastName;
    UserRole role;

    User() : role(UserRole::Disabled) {}

    QString fullName() const
    {
        return firstName + " " + lastName;
    }

    QString roleToString() const
    {
        switch(role)
        {
        case UserRole::Admin: return "admin";
        case UserRole::Teacher: return "teacher";
        case UserRole::Student: return "student";
        default: return "disabled";
        }
    }

    static UserRole stringToRole(const QString &roleStr)
    {
        if (roleStr == "admin") return UserRole::Admin;
        if (roleStr == "teacher") return UserRole::Teacher;
        if (roleStr == "student") return UserRole::Student;
        return UserRole::Disabled;
    }
};

#endif // USER_H
