#ifndef SOFTWARE_LIFECYCLEIMPLEMENTATION_H
#define SOFTWARE_LIFECYCLEIMPLEMENTATION_H

#include <QWidget>

namespace Ui {
class Software_LifeCycleImplementation;
}

class Software_LifeCycleImplementation : public QWidget
{
    Q_OBJECT

public:
    explicit Software_LifeCycleImplementation(QWidget *parent = nullptr);
    ~Software_LifeCycleImplementation();

private:
    Ui::Software_LifeCycleImplementation *ui;
};

#endif // SOFTWARE_LIFECYCLEIMPLEMENTATION_H
