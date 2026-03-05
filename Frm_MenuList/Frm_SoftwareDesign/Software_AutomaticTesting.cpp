#include "Software_AutomaticTesting.h"
#include "ui_Software_AutomaticTesting.h"

Software_AutomaticTesting::Software_AutomaticTesting(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_AutomaticTesting)
{
    ui->setupUi(this);
}

Software_AutomaticTesting::~Software_AutomaticTesting()
{
    delete ui;
}
