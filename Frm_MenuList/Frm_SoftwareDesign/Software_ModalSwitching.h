#ifndef SOFTWARE_MODALSWITCHING_H
#define SOFTWARE_MODALSWITCHING_H

#include <QWidget>

namespace Ui {
class Software_ModalSwitching;
}

class Software_ModalSwitching : public QWidget
{
    Q_OBJECT

public:
    explicit Software_ModalSwitching(QWidget *parent = nullptr);
    ~Software_ModalSwitching();

private:
    Ui::Software_ModalSwitching *ui;
};

#endif // SOFTWARE_MODALSWITCHING_H
