#include "Software_ModalSwitching.h"
#include "ui_Software_ModalSwitching.h"

Software_ModalSwitching::Software_ModalSwitching(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_ModalSwitching)
{
    ui->setupUi(this);
}

Software_ModalSwitching::~Software_ModalSwitching()
{
    delete ui;
}
