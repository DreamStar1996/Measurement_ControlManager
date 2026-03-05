#ifndef SOFTWARE_SELFTEST_H
#define SOFTWARE_SELFTEST_H

#include <QWidget>

namespace Ui {
class Software_SelfTest;
}

class Software_SelfTest : public QWidget
{
    Q_OBJECT

public:
    explicit Software_SelfTest(QWidget *parent = nullptr);
    ~Software_SelfTest();

private:
    Ui::Software_SelfTest *ui;
};

#endif // SOFTWARE_SELFTEST_H
