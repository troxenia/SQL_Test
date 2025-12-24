#ifndef BASEINTERFACE_H
#define BASEINTERFACE_H

#include <QWidget>
#include "models/User.h"

class QListView;
class QStackedWidget;
class QSplitter;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;
class QStandardItemModel;
class QLabel;

class BaseInterface : public QWidget
{
    Q_OBJECT

public:
    explicit BaseInterface(const User &currentUser, QWidget *parent = nullptr);
    virtual ~BaseInterface();

signals:
    void logoutRequested();

protected:
    void setupBaseUI();
    void addMenuItem(const QString &text, const QString &data);
    void showViewer(QWidget *viewer, const QString &title = QString());
    void goBack();

    struct NavigationItem {
        QWidget *widget;
        QString title;
    };
    QList<NavigationItem> navigationStack;

    QSplitter *mainSplitter;
    QWidget *leftPanel;
    QWidget *rightPanel;
    QListView *menuList;
    QStackedWidget *contentStack;
    QPushButton *backButton;
    QLabel *titleLabel;

    QStandardItemModel *menuModel;
    User currentUser;

protected slots:
    virtual void onMenuItemClicked(const QModelIndex &index) = 0;
    void onBackClicked();

private:
    void setupLeftPanel();
    void setupRightPanel();

    QWidget* homeWidget = nullptr;
};

#endif // BASEINTERFACE_H
