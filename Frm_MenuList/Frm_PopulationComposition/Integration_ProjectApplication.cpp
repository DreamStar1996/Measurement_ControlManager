#include "Integration_ProjectApplication.h"
#include "ui_Integration_ProjectApplication.h"
#include "App_DBTableList.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Integration_ProjectApplication::Integration_ProjectApplication(const QString &productId, const QString &productName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Integration_ProjectApplication),
    productId(productId),
    productName(productName)
{
    ui->setupUi(this);

    setWindowTitle(QString("应用项目 - %1 (%2)").arg(productName).arg(productId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();
    loadDataFromDatabase();
}

Integration_ProjectApplication::~Integration_ProjectApplication()
{
    delete model;
    delete ui;
}

void Integration_ProjectApplication::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    resize(1000, 500);
}

void Integration_ProjectApplication::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getIntegrationYingXColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getIntegrationYingXColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Integration_ProjectApplication::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Integration_ProjectApplication");
    if (!db.open()) {
        qDebug() << "数据库连接失败";
        return;
    }

    QSqlQuery query(db);
    // 列定义：序号,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, status, remarks "
                          "FROM integration_project_table WHERE product_id = '%1' "
                          "ORDER BY start_date DESC").arg(productId);

    if (!query.exec(sql)) {
        qDebug() << "查询应用项目失败:" << query.lastError().text();
        db.close();
        return;
    }

    int row = 0;
    while (query.next()) {
        // 序号,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("project_name").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("project_code").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("project_description").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("customer_name").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("project_location").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("status").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 2 || col == 6) {
                    item->setTextAlignment(Qt::AlignCenter);
                } else {
                    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                }
            }
        }
        row++;
    }

    if (row == 0) {
        qDebug() << "数据库中无应用项目数据";
    }

    db.close();
}
