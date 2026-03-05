#include "Software_DataReadback.h"
#include "ui_Software_DataReadback.h"

Software_DataReadback::Software_DataReadback(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_DataReadback)
{
    ui->setupUi(this);
}

Software_DataReadback::~Software_DataReadback()
{
    delete ui;
}
