#ifndef GROUPSVIEWER_H
#define GROUPSVIEWER_H

#include <QWidget>
#include "models/User.h"

class QListView;
class QPushButton;
class QStandardItemModel;

class GroupsViewer : public QWidget
{
    Q_OBJECT

public:
    explicit GroupsViewer(const User &currentUser, QWidget *parent = nullptr);

    void loadGroups();

signals:
    void groupSelected(const QString &groupName);

private slots:
    void onGroupDoubleClicked(const QModelIndex &index);
    void addGroupRequested();

private:
    void setupUI();

    User currentUser;
    QListView *groupsList;
    QPushButton *addButton = nullptr;
    QStandardItemModel *groupsModel;
};

#endif // GROUPSVIEWER_H
