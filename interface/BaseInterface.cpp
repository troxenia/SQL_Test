#include "BaseInterface.h"
#include <QSplitter>
#include <QListView>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QStandardItemModel>

BaseInterface::BaseInterface(const User &currentUser, QWidget *parent)
    : QWidget(parent), currentUser(currentUser)
{
    setupBaseUI();
}

BaseInterface::~BaseInterface()
{
    navigationStack.clear();
}

void BaseInterface::setupBaseUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    mainSplitter = new QSplitter(Qt::Horizontal, this);

    setupLeftPanel();
    setupRightPanel();

    mainSplitter->addWidget(leftPanel);
    mainSplitter->addWidget(rightPanel);

    mainSplitter->setStretchFactor(0, 1);
    mainSplitter->setStretchFactor(1, 3);

    mainLayout->addWidget(mainSplitter);
}

void BaseInterface::setupLeftPanel()
{
    leftPanel = new QWidget();
    leftPanel->setMaximumWidth(200);
    leftPanel->setMinimumWidth(150);

    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);

    menuModel = new QStandardItemModel(this);
    menuList = new QListView();
    menuList->setModel(menuModel);
    menuList->setEditTriggers(QAbstractItemView::NoEditTriggers);

    leftLayout->addWidget(menuList);

    QPushButton *logoutButton = new QPushButton("Выйти");
    connect(logoutButton, &QPushButton::clicked, this, &BaseInterface::logoutRequested);
    leftLayout->addWidget(logoutButton);

    connect(menuList, &QListView::clicked, this, &BaseInterface::onMenuItemClicked);
}

void BaseInterface::setupRightPanel()
{
    rightPanel = new QWidget();

    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    QWidget *titlePanel = new QWidget();
    QHBoxLayout *titleLayout = new QHBoxLayout(titlePanel);

    backButton = new QPushButton("Назад");
    backButton->setVisible(false);
    connect(backButton, &QPushButton::clicked, this, &BaseInterface::onBackClicked);

    titleLabel = new QLabel("SQL Тесты");

    titleLayout->addWidget(backButton);
    titleLayout->addWidget(titleLabel, 1);
    titleLayout->addStretch();

    rightLayout->addWidget(titlePanel);

    contentStack = new QStackedWidget();
    rightLayout->addWidget(contentStack);

    homeWidget = new QWidget();
    contentStack->addWidget(homeWidget);

    contentStack->setCurrentWidget(homeWidget);
}

void BaseInterface::addMenuItem(const QString &text, const QString &data)
{
    QStandardItem *item = new QStandardItem(text);
    item->setData(data, Qt::UserRole);
    menuModel->appendRow(item);
}

void BaseInterface::showViewer(QWidget *viewer, const QString &title)
{
    if (!viewer) return;

    if (contentStack->indexOf(viewer) == -1) {
        contentStack->addWidget(viewer);
    }

    if (contentStack->currentWidget() != viewer) {
        NavigationItem currentItem;
        currentItem.widget = contentStack->currentWidget();
        currentItem.title = titleLabel->text();
        navigationStack.append(currentItem);
    }

    contentStack->setCurrentWidget(viewer);
    titleLabel->setText(title.isEmpty() ? viewer->windowTitle() : title);
    backButton->setVisible(!navigationStack.isEmpty());
}

void BaseInterface::goBack()
{
    if (!navigationStack.isEmpty()) {
        NavigationItem previousItem = navigationStack.takeLast();
        if (contentStack->indexOf(previousItem.widget) != -1) {
            contentStack->setCurrentWidget(previousItem.widget);
            titleLabel->setText(previousItem.title);
        } else {
            contentStack->setCurrentWidget(homeWidget);
            titleLabel->setText("SQL Тесты");
        }
    } else {
        contentStack->setCurrentWidget(homeWidget);
        titleLabel->setText("SQL Тесты");
    }
    backButton->setVisible(!navigationStack.isEmpty());
}

void BaseInterface::onBackClicked()
{
    goBack();
}
