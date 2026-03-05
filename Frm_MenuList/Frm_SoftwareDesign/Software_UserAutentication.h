#ifndef SOFTWARE_USERAUTENTICATION_H
#define SOFTWARE_USERAUTENTICATION_H

#include <QWidget>

namespace Ui {
class Software_UserAutentication;
}

class Software_UserAutentication : public QWidget
{
    Q_OBJECT

public:
    explicit Software_UserAutentication(QWidget *parent = nullptr);
    ~Software_UserAutentication();

private:
    Ui::Software_UserAutentication *ui;
};

#endif // SOFTWARE_USERAUTENTICATION_H
