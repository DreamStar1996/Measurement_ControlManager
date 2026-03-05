#ifndef SOFTWARE_OVERALLDESIGN_H
#define SOFTWARE_OVERALLDESIGN_H

#include <QWidget>

namespace Ui {
class Software_OverallDesign;
}

class Software_OverallDesign : public QWidget
{
    Q_OBJECT

public:
    explicit Software_OverallDesign(QWidget *parent = nullptr);
    ~Software_OverallDesign();

private:
    Ui::Software_OverallDesign *ui;
};

#endif // SOFTWARE_OVERALLDESIGN_H
