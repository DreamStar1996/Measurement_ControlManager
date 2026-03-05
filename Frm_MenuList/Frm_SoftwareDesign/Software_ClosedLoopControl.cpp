#include "Software_ClosedLoopControl.h"
#include "ui_Software_ClosedLoopControl.h"

Software_ClosedLoopControl::Software_ClosedLoopControl(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_ClosedLoopControl)
{
    ui->setupUi(this);
}

Software_ClosedLoopControl::~Software_ClosedLoopControl()
{
    delete ui;
}
