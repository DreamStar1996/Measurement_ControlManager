#include "UpperLower_ProjectDialog.h"
#include "ui_UpperLower_ProjectDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

UpperLower_ProjectDialog::UpperLower_ProjectDialog(const QString &principleId, const QString &principleName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UpperLower_ProjectDialog),
    principleId(principleId),
    principleName(principleName)
{
    ui->setupUi(this);
    setWindowTitle(QString("应用项目 - %1 (%2)").arg(principleName).arg(principleId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    loadData();
}

UpperLower_ProjectDialog::~UpperLower_ProjectDialog()
{
    delete model;
    delete ui;
}

void UpperLower_ProjectDialog::initForm()
{
    model = new QStandardItemModel(this);

    QStringList headers = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "状态", "备注"};
    model->setHorizontalHeaderLabels(headers);

    ui->tableView->setModel(model);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(35);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->tableView->setColumnWidth(0, 50);
    ui->tableView->setColumnWidth(1, 80);
    ui->tableView->setColumnWidth(2, 150);
    ui->tableView->setColumnWidth(3, 120);
    ui->tableView->setColumnWidth(4, 200);
    ui->tableView->setColumnWidth(5, 100);
    ui->tableView->setColumnWidth(6, 80);
    ui->tableView->setColumnWidth(7, 80);
    ui->tableView->setColumnWidth(8, 150);

    resize(1100, 500);
}

void UpperLower_ProjectDialog::loadData()
{
    model->removeRows(0, model->rowCount());

    // 使用与主界面相同的数据库连接名
    QSqlDatabase db = App_DBBase::getDatabase("Principe_UpperLower");

    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return;
        }
    }

    QSqlQuery query(db);

    // upperlower_project_table 没有 status 字段，使用字符串拼接
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, project_status, remarks "
                          "FROM upperlower_project_table WHERE principle_id = '%1' "
                          "ORDER BY project_id").arg(principleId);

    if (!query.exec(sql)) {
        qDebug() << "查询应用项目失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("project_id").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("project_name").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("project_code").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("project_description").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("customer_name").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("project_location").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("project_status").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 6 || col == 7) {
                    item->setTextAlignment(Qt::AlignCenter);
                } else {
                    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                }
            }
        }
        row++;
    }

    ui->titleLabel->setText(QString("📋 应用项目列表 (共 %1 个项目)").arg(row));
}
