#include "Software_SelfTest.h"
#include "ui_Software_SelfTest.h"

Software_SelfTest::Software_SelfTest(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_SelfTest)
{
    ui->setupUi(this);
}

Software_SelfTest::~Software_SelfTest()
{
    delete ui;
}
