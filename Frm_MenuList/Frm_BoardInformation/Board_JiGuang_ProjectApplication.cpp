#include "Board_JiGuang_ProjectApplication.h"
#include "ui_Board_JiGuang_ProjectApplication.h"
#include "App_DBTableList.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Board_JiGuang_ProjectApplication::Board_JiGuang_ProjectApplication(const QString &boardId, const QString &channelType, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Board_JiGuang_ProjectApplication),
    boardId(boardId),
    channelType(channelType)
{
    ui->setupUi(this);

    setWindowTitle(QString("应用项目 - %1 (%2)").arg(channelType).arg(boardId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();
    loadDataFromDatabase();
}

Board_JiGuang_ProjectApplication::~Board_JiGuang_ProjectApplication()
{
    delete model;
    delete ui;
}

void Board_JiGuang_ProjectApplication::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    resize(1000, 500);
}

void Board_JiGuang_ProjectApplication::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getBoardJiGuangProjectColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getBoardJiGuangProjectColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Board_JiGuang_ProjectApplication::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_ProjectApplication");
    if (!db.open()) {
        qDebug() << "数据库连接失败";
        return;
    }

    QSqlQuery query(db);
    // 列定义：序号,项目ID,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, status, remarks "
                          "FROM board_jiguang_project_table WHERE board_id = '%1' "
                          "ORDER BY start_date DESC").arg(boardId);

    if (!query.exec(sql)) {
        qDebug() << "查询应用项目失败:" << query.lastError().text();
        db.close();
        return;
    }

    int row = 0;
    while (query.next()) {
        // 序号,项目ID,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("project_id").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("project_name").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("project_code").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("project_description").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("customer_name").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("project_location").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("status").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 1 || col == 7) {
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
