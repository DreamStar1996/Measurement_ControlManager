#include "Software_DocumentationManagement.h"
#include "ui_Software_DocumentationManagement.h"

Software_DocumentationManagement::Software_DocumentationManagement(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Software_DocumentationManagement)
{
    ui->setupUi(this);
}

Software_DocumentationManagement::~Software_DocumentationManagement()
{
    delete ui;
}
