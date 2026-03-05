#ifndef SOFTWARE_POWERSUPPLYCONTROL_H
#define SOFTWARE_POWERSUPPLYCONTROL_H

#include <QWidget>

namespace Ui {
class Software_PowerSupplyControl;
}

class Software_PowerSupplyControl : public QWidget
{
    Q_OBJECT

public:
    explicit Software_PowerSupplyControl(QWidget *parent = nullptr);
    ~Software_PowerSupplyControl();

private:
    Ui::Software_PowerSupplyControl *ui;
};

#endif // SOFTWARE_POWERSUPPLYCONTROL_H
