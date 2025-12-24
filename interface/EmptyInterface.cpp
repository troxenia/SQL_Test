#include "EmptyInterface.h"
#include <QLabel>
#include <QVBoxLayout>

EmptyInterface::EmptyInterface(const User &currentUser, QWidget *parent)
    : BaseInterface(currentUser, parent)
{
    leftPanel->hide();

    QLabel *errorLabel = new QLabel("Неизвестная роль пользователя", rightPanel);
    errorLabel->setAlignment(Qt::AlignCenter);

    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(rightPanel->layout());
    if (layout) {
        QLayoutItem *item;
        while ((item = layout->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }

        layout->addWidget(errorLabel);
    }
}

void EmptyInterface::setupMenu()
{
}

void EmptyInterface::onMenuItemClicked(const QModelIndex &index)
{
    Q_UNUSED(index);
}
