#include "Software_HelpModule.h"
#include "ui_Software_HelpModule.h"

Software_HelpModule::Software_HelpModule(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_HelpModule)
{
    ui->setupUi(this);
}

Software_HelpModule::~Software_HelpModule()
{
    delete ui;
}
