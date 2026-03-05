#include "Board_KaiRui_ProjectApplication.h"
#include "ui_Board_KaiRui_ProjectApplication.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Board_KaiRui_ProjectApplication::Board_KaiRui_ProjectApplication(const QString &boardId, const QString &channelType, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Board_KaiRui_ProjectApplication),
    boardId(boardId),
    channelType(channelType)
{
    ui->setupUi(this);
    setWindowTitle(QString("应用项目 - %1 (%2)").arg(channelType).arg(boardId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    loadData();
}

Board_KaiRui_ProjectApplication::~Board_KaiRui_ProjectApplication()
{
    delete model;
    delete ui;
}

void Board_KaiRui_ProjectApplication::initForm()
{
    model = new QStandardItemModel(this);

    QStringList headers = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", 
                           "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"};
    model->setHorizontalHeaderLabels(headers);

    ui->tableView->setModel(model);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(35);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 设置列宽
    ui->tableView->setColumnWidth(0, 50);
    ui->tableView->setColumnWidth(1, 100);
    ui->tableView->setColumnWidth(2, 150);
    ui->tableView->setColumnWidth(3, 120);
    ui->tableView->setColumnWidth(4, 200);
    ui->tableView->setColumnWidth(5, 100);
    ui->tableView->setColumnWidth(6, 80);
    ui->tableView->setColumnWidth(7, 100);
    ui->tableView->setColumnWidth(8, 100);
    ui->tableView->setColumnWidth(9, 80);
    ui->tableView->setColumnWidth(10, 150);

    resize(1200, 500);
}

void Board_KaiRui_ProjectApplication::loadData()
{
    model->removeRows(0, model->rowCount());

    QSqlDatabase db = App_DBBase::getDatabase("Board_KaiRui");

    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return;
        }
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, start_date, end_date, status, remarks "
                          "FROM board_kairui_project_table WHERE board_id = '%1' "
                          "ORDER BY start_date DESC").arg(boardId);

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
        model->setItem(row, 7, new QStandardItem(query.value("start_date").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("end_date").toString()));
        model->setItem(row, 9, new QStandardItem(query.value("status").toString()));
        model->setItem(row, 10, new QStandardItem(query.value("remarks").toString()));

        // 设置对齐方式
        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 7 || col == 8 || col == 9) {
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
