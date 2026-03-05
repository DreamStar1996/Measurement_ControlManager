#include "Software_LineBreakFunctionality.h"
#include "ui_Software_LineBreakFunctionality.h"

Software_LineBreakFunctionality::Software_LineBreakFunctionality(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_LineBreakFunctionality)
{
    ui->setupUi(this);
}

Software_LineBreakFunctionality::~Software_LineBreakFunctionality()
{
    delete ui;
}
