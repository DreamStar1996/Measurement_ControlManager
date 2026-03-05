#ifndef SOFTWARE_CLOSEDLOOPCONTROL_H
#define SOFTWARE_CLOSEDLOOPCONTROL_H

#include <QWidget>

namespace Ui {
class Software_ClosedLoopControl;
}

class Software_ClosedLoopControl : public QWidget
{
    Q_OBJECT

public:
    explicit Software_ClosedLoopControl(QWidget *parent = nullptr);
    ~Software_ClosedLoopControl();

private:
    Ui::Software_ClosedLoopControl *ui;
};

#endif // SOFTWARE_CLOSEDLOOPCONTROL_H
