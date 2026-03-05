#ifndef SOFTWARE_AUTOMATICTESTING_H
#define SOFTWARE_AUTOMATICTESTING_H

#include <QWidget>

namespace Ui {
class Software_AutomaticTesting;
}

class Software_AutomaticTesting : public QWidget
{
    Q_OBJECT

public:
    explicit Software_AutomaticTesting(QWidget *parent = nullptr);
    ~Software_AutomaticTesting();

private:
    Ui::Software_AutomaticTesting *ui;
};

#endif // SOFTWARE_AUTOMATICTESTING_H
