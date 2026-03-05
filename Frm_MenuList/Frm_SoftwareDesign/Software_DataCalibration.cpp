#include "Software_DataCalibration.h"
#include "ui_Software_DataCalibration.h"

Software_DataCalibration::Software_DataCalibration(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_DataCalibration)
{
    ui->setupUi(this);
}

Software_DataCalibration::~Software_DataCalibration()
{
    delete ui;
}
