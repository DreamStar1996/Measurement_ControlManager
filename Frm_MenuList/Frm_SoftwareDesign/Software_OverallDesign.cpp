#include "Software_OverallDesign.h"
#include "ui_Software_OverallDesign.h"

Software_OverallDesign::Software_OverallDesign(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_OverallDesign)
{
    ui->setupUi(this);
}

Software_OverallDesign::~Software_OverallDesign()
{
    delete ui;
}
