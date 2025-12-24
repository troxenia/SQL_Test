#include "SubjectsViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QPushButton>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"
#include "SubjectEditor.h"

SubjectsViewer::SubjectsViewer(const User &currentUser, QWidget *parent)
    : QWidget(parent), currentUser(currentUser)
{
    setupUI();
    loadSubjects();
}

void SubjectsViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    subjectsModel = new QStandardItemModel(this);
    subjectsList = new QListView();
    subjectsList->setModel(subjectsModel);
    mainLayout->addWidget(subjectsList);

    if (currentUser.role == UserRole::Admin) {
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        addButton = new QPushButton("Добавить");
        buttonLayout->addStretch();
        buttonLayout->addWidget(addButton);
        mainLayout->addLayout(buttonLayout);

        connect(addButton, &QPushButton::clicked, this, &SubjectsViewer::addSubjectRequested);
    }

    connect(subjectsList, &QListView::doubleClicked, this, &SubjectsViewer::onSubjectDoubleClicked);
}

void SubjectsViewer::loadSubjects()
{
    auto subjects = DatabaseManager::instance().getSubjectsForUser(currentUser);
    subjectsModel->clear();
    for (const auto &subject : subjects) {
        QStandardItem *item = new QStandardItem(subject.name);
        item->setData(subject.name, Qt::UserRole);
        subjectsModel->appendRow(item);
    }
    if (subjectsModel->rowCount() == 0) {
        QStandardItem *item = new QStandardItem("Нет предметов");
        item->setEnabled(false);
        subjectsModel->appendRow(item);
    }
}

void SubjectsViewer::onSubjectDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        QString subjectName = index.data(Qt::UserRole).toString();
        if (!subjectName.isEmpty()) {
            emit subjectSelected(subjectName);
        }
    }
}

void SubjectsViewer::addSubjectRequested()
{
    SubjectEditor editor(QString(), this);
    if (editor.exec() == QDialog::Accepted) {
        loadSubjects();
    }
}
