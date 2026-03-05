#include "Cabinet_ProductComposition.h"
#include "ui_Cabinet_ProductComposition.h"
#include "App_DBTableList.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Cabinet_ProductComposition::Cabinet_ProductComposition(const QString &productId, const QString &productName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Cabinet_ProductComposition),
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

Cabinet_ProductComposition::~Cabinet_ProductComposition()
{
    delete model;
    delete ui;
}

void Cabinet_ProductComposition::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    resize(800, 500);
}

void Cabinet_ProductComposition::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getChanZColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getChanZColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Cabinet_ProductComposition::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("ProductComposition");
    if (!db.open()) {
        qDebug() << "数据库连接失败";
        return;
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT component_id, component_name, model_spec, quantity, unit, description, supplier "
                          "FROM cabinet_composition_table WHERE product_id = '%1' AND status = 1 "
                          "ORDER BY component_id").arg(productId);

    if (!query.exec(sql)) {
        qDebug() << "查询产品组成失败:" << query.lastError().text();
        db.close();
        return;
    }

    int row = 0;
    while (query.next()) {
        model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        model->setItem(row, 1, new QStandardItem(query.value("component_name").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("supplier").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("component_id").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("description").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 3) {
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
