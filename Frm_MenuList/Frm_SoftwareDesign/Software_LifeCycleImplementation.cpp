#include "Software_LifeCycleImplementation.h"
#include "ui_Software_LifeCycleImplementation.h"

Software_LifeCycleImplementation::Software_LifeCycleImplementation(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_LifeCycleImplementation)
{
    ui->setupUi(this);
}

Software_LifeCycleImplementation::~Software_LifeCycleImplementation()
{
    delete ui;
}
