#ifndef EMPTYINTERFACE_H
#define EMPTYINTERFACE_H

#include "BaseInterface.h"

class EmptyInterface : public BaseInterface
{
    Q_OBJECT

public:
    explicit EmptyInterface(const User &currentUser, QWidget *parent = nullptr);

protected slots:
    void onMenuItemClicked(const QModelIndex &index) override;

private:
    void setupMenu();
};

#endif // EMPTYINTERFACE_H
