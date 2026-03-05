#include "Software_ParameterConfig.h"
#include "ui_Software_ParameterConfig.h"

Software_ParameterConfig::Software_ParameterConfig(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_ParameterConfig)
{
    ui->setupUi(this);
}

Software_ParameterConfig::~Software_ParameterConfig()
{
    delete ui;
}
