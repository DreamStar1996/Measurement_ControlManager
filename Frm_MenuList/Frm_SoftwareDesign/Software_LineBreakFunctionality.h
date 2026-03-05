#ifndef SOFTWARE_LINEBREAKFUNCTIONALITY_H
#define SOFTWARE_LINEBREAKFUNCTIONALITY_H

#include <QWidget>

namespace Ui {
class Software_LineBreakFunctionality;
}

class Software_LineBreakFunctionality : public QWidget
{
    Q_OBJECT

public:
    explicit Software_LineBreakFunctionality(QWidget *parent = nullptr);
    ~Software_LineBreakFunctionality();

private:
    Ui::Software_LineBreakFunctionality *ui;
};

#endif // SOFTWARE_LINEBREAKFUNCTIONALITY_H
