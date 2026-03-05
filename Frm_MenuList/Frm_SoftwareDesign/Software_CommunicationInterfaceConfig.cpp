#include "Software_CommunicationInterfaceConfig.h"
#include "ui_Software_CommunicationInterfaceConfig.h"

Software_CommunicationInterfaceConfig::Software_CommunicationInterfaceConfig(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_CommunicationInterfaceConfig)
{
    ui->setupUi(this);
}

Software_CommunicationInterfaceConfig::~Software_CommunicationInterfaceConfig()
{
    delete ui;
}
