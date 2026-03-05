#include "Software_ChangeRecord.h"
#include "ui_Software_ChangeRecord.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMessageBox>
#include <QDate>

Software_ChangeRecord::Software_ChangeRecord(const QString &softwareId, const QString &softwareName, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Software_ChangeRecord),
    model(nullptr),
    m_softwareId(softwareId),
    m_softwareName(softwareName)
{
    ui->setupUi(this);

    setWindowTitle(QString::fromUtf8("更改记录 - %1 (%2)").arg(softwareName).arg(softwareId));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(Qt::Window);

    initDatabase();
    initForm();
    initData();
    loadDataFromDatabase();

    connect(ui->btnAdd, &QPushButton::clicked, this, &Software_ChangeRecord::onAddClicked);
    connect(ui->btnEdit, &QPushButton::clicked, this, &Software_ChangeRecord::onEditClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &Software_ChangeRecord::onDeleteClicked);
    connect(ui->btnSave, &QPushButton::clicked, this, &Software_ChangeRecord::onSaveClicked);
    connect(ui->btnClose, &QPushButton::clicked, this, &Software_ChangeRecord::onCloseClicked);
}

Software_ChangeRecord::~Software_ChangeRecord()
{
    delete model;
    delete ui;
}

void Software_ChangeRecord::initDatabase()
{
    db = App_DBBase::getDatabase("Software_ChangeRecord");
    if (!db.open()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接失败"));
    }
}

void Software_ChangeRecord::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    ui->tableView->setEditTriggers(QAbstractItemView::DoubleClicked);
    resize(900, 500);
}

void Software_ChangeRecord::initData()
{
    model = new QStandardItemModel(this);
    
    // 表头：序号、版本号、更改日期、更改内容、更改人、更改类型、备注
    QStringList headers;
    headers << QString::fromUtf8("序号")
            << QString::fromUtf8("版本号")
            << QString::fromUtf8("更改日期")
            << QString::fromUtf8("更改内容")
            << QString::fromUtf8("更改人")
            << QString::fromUtf8("更改类型")
            << QString::fromUtf8("备注");
    
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    // 设置列宽
    QList<int> widths = {50, 80, 100, 250, 80, 100, 150};
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Software_ChangeRecord::loadDataFromDatabase()
{
    if (!checkDatabaseConnection()) return;

    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT version, change_date, change_content, change_author, change_type, remarks "
                          "FROM software_change_record_table WHERE software_id = '%1' "
                          "ORDER BY change_date DESC").arg(m_softwareId);

    if (!query.exec(sql)) {
        showErrorMessage(QString::fromUtf8("查询错误"), QString::fromUtf8("查询更改记录失败: ") + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        QStandardItem *item0 = new QStandardItem(QString::number(row + 1));
        item0->setData(query.value("version").toString(), Qt::UserRole); // 存储version作为主键
        model->setItem(row, 0, item0);
        
        model->setItem(row, 1, new QStandardItem(query.value("version").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("change_date").toString()));
        model->setItem(row, 3, new QStandardItem(query.value("change_content").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("change_author").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("change_type").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 1 || col == 2) {
                    item->setTextAlignment(Qt::AlignCenter);
                } else {
                    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                }
            }
        }
        row++;
    }

    ui->labInfo->setText(QString::fromUtf8("共 %1 条更改记录").arg(row));
}

void Software_ChangeRecord::onAddClicked()
{
    QString newVersion = getNextVersion();
    int row = model->rowCount();
    
    QStandardItem *item0 = new QStandardItem(QString::number(row + 1));
    item0->setData(newVersion, Qt::UserRole);
    model->setItem(row, 0, item0);
    model->setItem(row, 1, new QStandardItem(newVersion));
    model->setItem(row, 2, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    model->setItem(row, 3, new QStandardItem(QString::fromUtf8("")));
    model->setItem(row, 4, new QStandardItem(QString::fromUtf8("")));
    model->setItem(row, 5, new QStandardItem(QString::fromUtf8("功能新增")));
    model->setItem(row, 6, new QStandardItem(QString::fromUtf8("")));

    ui->tableView->selectRow(row);
    ui->tableView->edit(model->index(row, 3)); // 直接编辑更改内容
}

void Software_ChangeRecord::onEditClicked()
{
    QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要编辑的记录"));
        return;
    }
    ui->tableView->edit(model->index(index.row(), 3));
}

void Software_ChangeRecord::onDeleteClicked()
{
    QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要删除的记录"));
        return;
    }

    if (QMessageBox::question(this, QString::fromUtf8("确认删除"),
        QString::fromUtf8("确定要删除选中的更改记录吗？"),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    QString version = model->item(index.row(), 0)->data(Qt::UserRole).toString();
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM software_change_record_table WHERE software_id = ? AND version = ?");
    query.addBindValue(m_softwareId);
    query.addBindValue(version);
    
    if (query.exec()) {
        model->removeRow(index.row());
        // 更新序号
        for (int i = 0; i < model->rowCount(); ++i) {
            model->item(i, 0)->setText(QString::number(i + 1));
        }
        showInfoMessage(QString::fromUtf8("删除成功"), QString::fromUtf8("更改记录已删除"));
    } else {
        showErrorMessage(QString::fromUtf8("删除失败"), query.lastError().text());
    }
}

void Software_ChangeRecord::onSaveClicked()
{
    if (!checkDatabaseConnection()) return;

    db.transaction();
    QSqlQuery query(db);

    // 先删除所有旧记录
    query.prepare("DELETE FROM software_change_record_table WHERE software_id = ?");
    query.addBindValue(m_softwareId);
    if (!query.exec()) {
        db.rollback();
        showErrorMessage(QString::fromUtf8("保存失败"), query.lastError().text());
        return;
    }

    // 插入所有记录
    for (int row = 0; row < model->rowCount(); ++row) {
        QString version = model->item(row, 1)->text();
        QString changeDate = model->item(row, 2)->text();
        QString changeContent = model->item(row, 3)->text();
        QString changeAuthor = model->item(row, 4)->text();
        QString changeType = model->item(row, 5)->text();
        QString remarks = model->item(row, 6)->text();

        query.prepare("INSERT INTO software_change_record_table "
                      "(software_id, version, change_date, change_content, change_author, change_type, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(m_softwareId);
        query.addBindValue(version);
        query.addBindValue(changeDate);
        query.addBindValue(changeContent);
        query.addBindValue(changeAuthor);
        query.addBindValue(changeType);
        query.addBindValue(remarks);

        if (!query.exec()) {
            db.rollback();
            showErrorMessage(QString::fromUtf8("保存失败"), query.lastError().text());
            return;
        }
    }

    // 更新主表的当前版本
    if (model->rowCount() > 0) {
        QString latestVersion = model->item(0, 1)->text(); // 第一行是最新版本
        query.prepare("UPDATE software_main_table SET current_version = ? WHERE software_id = ?");
        query.addBindValue(latestVersion);
        query.addBindValue(m_softwareId);
        query.exec();
    }

    db.commit();
    showInfoMessage(QString::fromUtf8("保存成功"), QString::fromUtf8("更改记录数据已保存"));
}

void Software_ChangeRecord::onCloseClicked()
{
    close();
}

QString Software_ChangeRecord::getNextVersion()
{
    QSqlQuery query(db);
    query.prepare("SELECT version FROM software_change_record_table WHERE software_id = ? ORDER BY change_date DESC LIMIT 1");
    query.addBindValue(m_softwareId);
    
    if (query.exec() && query.next()) {
        QString lastVer = query.value(0).toString();
        if (lastVer.startsWith("V")) {
            QString numPart = lastVer.mid(1);
            QStringList parts = numPart.split(".");
            if (parts.size() >= 2) {
                int minor = parts[1].toInt() + 1;
                if (minor >= 10) {
                    return QString("V%1.0").arg(parts[0].toInt() + 1);
                }
                return QString("V%1.%2").arg(parts[0]).arg(minor);
            }
        }
    }
    return "V1.0";
}

bool Software_ChangeRecord::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接已断开"));
            return false;
        }
    }
    return true;
}

void Software_ChangeRecord::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Software_ChangeRecord::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}
