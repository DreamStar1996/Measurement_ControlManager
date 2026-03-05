#include "Software_PowerSupplyControl.h"
#include "ui_Software_PowerSupplyControl.h"

Software_PowerSupplyControl::Software_PowerSupplyControl(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_PowerSupplyControl)
{
    ui->setupUi(this);
}

Software_PowerSupplyControl::~Software_PowerSupplyControl()
{
    delete ui;
}
