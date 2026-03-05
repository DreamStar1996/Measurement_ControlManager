#ifndef SOFTWARE_DATAREADBACK_H
#define SOFTWARE_DATAREADBACK_H

#include <QWidget>

namespace Ui {
class Software_DataReadback;
}

class Software_DataReadback : public QWidget
{
    Q_OBJECT

public:
    explicit Software_DataReadback(QWidget *parent = nullptr);
    ~Software_DataReadback();

private:
    Ui::Software_DataReadback *ui;
};

#endif // SOFTWARE_DATAREADBACK_H
