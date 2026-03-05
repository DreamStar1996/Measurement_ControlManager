#include "Software_DataStorage.h"
#include "ui_Software_DataStorage.h"

Software_DataStorage::Software_DataStorage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_DataStorage)
{
    ui->setupUi(this);
}

Software_DataStorage::~Software_DataStorage()
{
    delete ui;
}
