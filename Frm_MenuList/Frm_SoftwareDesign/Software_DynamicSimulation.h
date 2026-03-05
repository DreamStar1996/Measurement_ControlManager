#ifndef SOFTWARE_DYNAMICSIMULATION_H
#define SOFTWARE_DYNAMICSIMULATION_H

#include <QWidget>

namespace Ui {
class Software_DynamicSimulation;
}

class Software_DynamicSimulation : public QWidget
{
    Q_OBJECT

public:
    explicit Software_DynamicSimulation(QWidget *parent = nullptr);
    ~Software_DynamicSimulation();

private:
    Ui::Software_DynamicSimulation *ui;
};

#endif // SOFTWARE_DYNAMICSIMULATION_H
