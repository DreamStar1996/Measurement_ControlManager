#include "Integration_ProductComposition.h"
#include "ui_Integration_ProductComposition.h"
#include "App_DBTableList.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Integration_ProductComposition::Integration_ProductComposition(const QString &productId, const QString &productName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Integration_ProductComposition),
    productId(productId),
    productName(productName)
{
    ui->setupUi(this);

    setWindowTitle(QString("产品组成 - %1 (%2)").arg(productName).arg(productId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();
    loadDataFromDatabase();
}

Integration_ProductComposition::~Integration_ProductComposition()
{
    delete model;
    delete ui;
}

void Integration_ProductComposition::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    resize(900, 500);
}

void Integration_ProductComposition::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getIntegrationChanZColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getIntegrationChanZColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Integration_ProductComposition::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Integration_ProductComposition");
    if (!db.open()) {
        qDebug() << "数据库连接失败";
        return;
    }

    QSqlQuery query(db);
    // 列定义：序号,硬件组件,生产厂家,组件编号,组件类型,规格型号,数量,单位,备注
    QString sql = QString("SELECT component_id, component_name, supplier, component_type, model_spec, quantity, unit, description "
                          "FROM integration_composition_table WHERE product_id = '%1' AND status = 1 "
                          "ORDER BY component_id").arg(productId);

    if (!query.exec(sql)) {
        qDebug() << "查询产品组成失败:" << query.lastError().text();
        db.close();
        return;
    }

    int row = 0;
    while (query.next()) {
        // 序号,硬件组件,生产厂家,组件编号,组件类型,规格型号,数量,单位,备注
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("component_name").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("supplier").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("component_id").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("component_type").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("model_spec").toString()));
        model->setItem(row, 6, new QStandardItem(QString::number(query.value("quantity").toInt())));
        model->setItem(row, 7, new QStandardItem(query.value("unit").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("description").toString()));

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

    if (row == 0) {
        qDebug() << "数据库中无产品组成数据";
    }

    db.close();
}
