#include "GroupsViewer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListView>
#include <QPushButton>
#include <QStandardItemModel>
#include "database/DatabaseManager.h"
#include "GroupEditor.h"

GroupsViewer::GroupsViewer(const User &currentUser, QWidget *parent)
    : QWidget(parent), currentUser(currentUser)
{
    setupUI();
    loadGroups();
}

void GroupsViewer::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    groupsModel = new QStandardItemModel(this);
    groupsList = new QListView();
    groupsList->setModel(groupsModel);
    mainLayout->addWidget(groupsList);

    if (currentUser.role == UserRole::Admin) {
        QHBoxLayout *buttonLayout = new QHBoxLayout();
        addButton = new QPushButton("Добавить");
        buttonLayout->addStretch();
        buttonLayout->addWidget(addButton);
        mainLayout->addLayout(buttonLayout);

        connect(addButton, &QPushButton::clicked, this, &GroupsViewer::addGroupRequested);
    }

    connect(groupsList, &QListView::doubleClicked, this, &GroupsViewer::onGroupDoubleClicked);
}

void GroupsViewer::loadGroups()
{
    auto groups = DatabaseManager::instance().getGroupsForUser(currentUser);
    groupsModel->clear();
    for (const auto &group : groups) {
        QStandardItem *item = new QStandardItem(group.name);
        item->setData(group.name, Qt::UserRole);
        groupsModel->appendRow(item);
    }
    if (groupsModel->rowCount() == 0) {
        QStandardItem *item = new QStandardItem("Нет групп");
        item->setEnabled(false);
        groupsModel->appendRow(item);
    }
}

void GroupsViewer::onGroupDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        QString groupName = index.data(Qt::UserRole).toString();
        if (!groupName.isEmpty()) {
            emit groupSelected(groupName);
        }
    }
}

void GroupsViewer::addGroupRequested()
{
    GroupEditor editor(QString(), currentUser, this);
    if (editor.exec() == QDialog::Accepted) {
        loadGroups();
    }
}
