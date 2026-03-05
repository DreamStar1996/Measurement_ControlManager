#include "UpperLower_ModuleDialog.h"
#include "ui_UpperLower_ModuleDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

UpperLower_ModuleDialog::UpperLower_ModuleDialog(const QString &principleId, const QString &principleName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UpperLower_ModuleDialog),
    principleId(principleId),
    principleName(principleName)
{
    ui->setupUi(this);
    setWindowTitle(QString("涉及模块 - %1 (%2)").arg(principleName).arg(principleId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    loadData();
}

UpperLower_ModuleDialog::~UpperLower_ModuleDialog()
{
    delete model;
    delete ui;
}

void UpperLower_ModuleDialog::initForm()
{
    model = new QStandardItemModel(this);

    QStringList headers = {"序号", "模块ID", "模块名称", "模块类型", "功能描述", "关键信号", "接口类型", "模块状态", "备注"};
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
    ui->tableView->setColumnWidth(2, 120);
    ui->tableView->setColumnWidth(3, 80);
    ui->tableView->setColumnWidth(4, 200);
    ui->tableView->setColumnWidth(5, 150);
    ui->tableView->setColumnWidth(6, 80);
    ui->tableView->setColumnWidth(7, 80);
    ui->tableView->setColumnWidth(8, 150);

    resize(1100, 500);
}

void UpperLower_ModuleDialog::loadData()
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

    // upperlower_module_table 有 status 字段
    QString sql = QString("SELECT module_id, module_name, module_type, function_description, "
                          "key_signals, interface_type, module_status, remarks "
                          "FROM upperlower_module_table WHERE principle_id = '%1' AND status = 1 "
                          "ORDER BY module_id").arg(principleId);

    if (!query.exec(sql)) {
        qDebug() << "查询涉及模块失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("module_id").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("module_name").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("module_type").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("function_description").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("key_signals").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("interface_type").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("module_status").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 3 || col == 6 || col == 7) {
                    item->setTextAlignment(Qt::AlignCenter);
                } else {
                    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                }
            }
        }
        row++;
    }

    ui->titleLabel->setText(QString("📦 涉及模块列表 (共 %1 个模块)").arg(row));
}
