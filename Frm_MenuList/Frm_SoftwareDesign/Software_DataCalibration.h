#ifndef SOFTWARE_DATACALIBRATION_H
#define SOFTWARE_DATACALIBRATION_H

#include <QWidget>

namespace Ui {
class Software_DataCalibration;
}

class Software_DataCalibration : public QWidget
{
    Q_OBJECT

public:
    explicit Software_DataCalibration(QWidget *parent = nullptr);
    ~Software_DataCalibration();

private:
    Ui::Software_DataCalibration *ui;
};

#endif // SOFTWARE_DATACALIBRATION_H
