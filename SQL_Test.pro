QT       += core gui sql network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    interface/EmptyInterface.cpp \
    interface/LoginDialog.cpp \
    database/DatabaseManager.cpp \
    interface/AdminInterface.cpp \
    interface/StudentInterface.cpp \
    interface/BaseInterface.cpp \
    windows/GroupEditor.cpp \
    windows/GroupViewer.cpp \
    windows/GroupsViewer.cpp \
    interface/MainWindow.cpp \
    windows/QuestionEditor.cpp \
    windows/QuestionViewer.cpp \
    main.cpp \
    windows/QuestionsViewer.cpp \
    windows/SubjectEditor.cpp \
    windows/SubjectViewer.cpp \
    windows/SubjectsViewer.cpp \
    interface/TeacherInterface.cpp \
    windows/TestEditor.cpp \
    windows/TestViewer.cpp \
    windows/UsersViewer.cpp

HEADERS += \
    interface/EmptyInterface.h \
    interface/LoginDialog.h \
    interface/StudentInterface.h \
    models/User.h \
    database/DatabaseManager.h \
    interface/AdminInterface.h \
    interface/BaseInterface.h \
    windows/GroupEditor.h \
    windows/GroupViewer.h \
    windows/GroupsViewer.h \
    interface/MainWindow.h \
    windows/QuestionEditor.h \
    windows/QuestionViewer.h \
    windows/QuestionsViewer.h \
    windows/SubjectEditor.h \
    windows/SubjectViewer.h \
    windows/SubjectsViewer.h \
    interface/TeacherInterface.h \
    windows/TestEditor.h \
    windows/TestViewer.h \
    windows/UsersViewer.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
