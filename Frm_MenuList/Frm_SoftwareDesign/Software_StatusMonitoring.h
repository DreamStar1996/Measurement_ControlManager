#ifndef SOFTWARE_STATUSMONITORING_H
#define SOFTWARE_STATUSMONITORING_H

#include <QWidget>

namespace Ui {
class Software_StatusMonitoring;
}

class Software_StatusMonitoring : public QWidget
{
    Q_OBJECT

public:
    explicit Software_StatusMonitoring(QWidget *parent = nullptr);
    ~Software_StatusMonitoring();

private:
    Ui::Software_StatusMonitoring *ui;
};

#endif // SOFTWARE_STATUSMONITORING_H
