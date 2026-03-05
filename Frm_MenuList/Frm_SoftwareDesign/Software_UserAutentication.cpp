#include "Software_UserAutentication.h"
#include "ui_Software_UserAutentication.h"

Software_UserAutentication::Software_UserAutentication(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_UserAutentication)
{
    ui->setupUi(this);
}

Software_UserAutentication::~Software_UserAutentication()
{
    delete ui;
}
