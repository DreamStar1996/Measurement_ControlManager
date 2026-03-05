#include "Software_UserManager.h"
#include "ui_Software_UserManager.h"

Software_UserManager::Software_UserManager(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_UserManager)
{
    ui->setupUi(this);
}

Software_UserManager::~Software_UserManager()
{
    delete ui;
}
