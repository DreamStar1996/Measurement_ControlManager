#include "Software_StatusMonitoring.h"
#include "ui_Software_StatusMonitoring.h"

Software_StatusMonitoring::Software_StatusMonitoring(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_StatusMonitoring)
{
    ui->setupUi(this);
}

Software_StatusMonitoring::~Software_StatusMonitoring()
{
    delete ui;
}
