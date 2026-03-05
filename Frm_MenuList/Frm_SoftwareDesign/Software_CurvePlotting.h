#ifndef SOFTWARE_CURVEPLOTTING_H
#define SOFTWARE_CURVEPLOTTING_H

#include <QWidget>

namespace Ui {
class Software_CurvePlotting;
}

class Software_CurvePlotting : public QWidget
{
    Q_OBJECT

public:
    explicit Software_CurvePlotting(QWidget *parent = nullptr);
    ~Software_CurvePlotting();

private:
    Ui::Software_CurvePlotting *ui;
};

#endif // SOFTWARE_CURVEPLOTTING_H
