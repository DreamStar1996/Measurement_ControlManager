#include "Software_CurvePlotting.h"
#include "ui_Software_CurvePlotting.h"

Software_CurvePlotting::Software_CurvePlotting(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_CurvePlotting)
{
    ui->setupUi(this);
}

Software_CurvePlotting::~Software_CurvePlotting()
{
    delete ui;
}
