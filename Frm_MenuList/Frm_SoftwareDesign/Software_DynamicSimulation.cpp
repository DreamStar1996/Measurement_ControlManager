#include "Software_DynamicSimulation.h"
#include "ui_Software_DynamicSimulation.h"

Software_DynamicSimulation::Software_DynamicSimulation(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_DynamicSimulation)
{
    ui->setupUi(this);
}

Software_DynamicSimulation::~Software_DynamicSimulation()
{
    delete ui;
}
