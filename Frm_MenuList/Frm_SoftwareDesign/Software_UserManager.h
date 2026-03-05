#ifndef SOFTWARE_USERMANAGER_H
#define SOFTWARE_USERMANAGER_H

#include <QWidget>

namespace Ui {
class Software_UserManager;
}

class Software_UserManager : public QWidget
{
    Q_OBJECT

public:
    explicit Software_UserManager(QWidget *parent = nullptr);
    ~Software_UserManager();

private:
    Ui::Software_UserManager *ui;
};

#endif // SOFTWARE_USERMANAGER_H
