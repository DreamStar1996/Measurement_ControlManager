#include "Software_ProjectApplication.h"
#include "ui_Software_ProjectApplication.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMessageBox>

Software_ProjectApplication::Software_ProjectApplication(const QString &softwareId, const QString &softwareName, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Software_ProjectApplication),
    model(nullptr),
    m_softwareId(softwareId),
    m_softwareName(softwareName)
{
    ui->setupUi(this);

    setWindowTitle(QString::fromUtf8("应用项目 - %1 (%2)").arg(softwareName).arg(softwareId));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(Qt::Window);

    initDatabase();
    initForm();
    initData();
    loadDataFromDatabase();

    connect(ui->btnAdd, &QPushButton::clicked, this, &Software_ProjectApplication::onAddClicked);
    connect(ui->btnEdit, &QPushButton::clicked, this, &Software_ProjectApplication::onEditClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &Software_ProjectApplication::onDeleteClicked);
    connect(ui->btnSave, &QPushButton::clicked, this, &Software_ProjectApplication::onSaveClicked);
    connect(ui->btnClose, &QPushButton::clicked, this, &Software_ProjectApplication::onCloseClicked);
}

Software_ProjectApplication::~Software_ProjectApplication()
{
    delete model;
    delete ui;
}

void Software_ProjectApplication::initDatabase()
{
    db = App_DBBase::getDatabase("Software_ProjectApplication");
    if (!db.open()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接失败"));
    }
}

void Software_ProjectApplication::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);
    ui->tableView->setEditTriggers(QAbstractItemView::DoubleClicked);
    resize(900, 500);
}

void Software_ProjectApplication::initData()
{
    model = new QStandardItemModel(this);
    
    // 表头：序号、项目名称、项目编号、项目描述、备注
    QStringList headers;
    headers << QString::fromUtf8("序号")
            << QString::fromUtf8("项目名称")
            << QString::fromUtf8("项目编号")
            << QString::fromUtf8("项目描述")
            << QString::fromUtf8("备注");
    
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    // 设置列宽
    QList<int> widths = {50, 150, 120, 300, 150};
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Software_ProjectApplication::loadDataFromDatabase()
{
    if (!checkDatabaseConnection()) return;

    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, remarks "
                          "FROM software_project_table WHERE software_id = '%1' "
                          "ORDER BY start_date DESC").arg(m_softwareId);

    if (!query.exec(sql)) {
        showErrorMessage(QString::fromUtf8("查询错误"), QString::fromUtf8("查询应用项目失败: ") + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        QStandardItem *item0 = new QStandardItem(QString::number(row + 1));
        item0->setData(query.value("project_id").toString(), Qt::UserRole); // 存储project_id
        model->setItem(row, 0, item0);
        
        model->setItem(row, 1, new QStandardItem(query.value("project_name").toString()));
        model->setItem(row, 2, new QStandardItem(query.value("project_code").toString()));

        QString description = query.value("project_description").toString();
        if (!query.value("customer_name").toString().isEmpty()) {
            description += QString::fromUtf8("\n客户: ") + query.value("customer_name").toString();
        }
        model->setItem(row, 3, new QStandardItem(description));
        model->setItem(row, 4, new QStandardItem(query.value("remarks").toString()));

        for (int col = 0; col < model->columnCount(); ++col) {
            QStandardItem *item = model->item(row, col);
            if (item) {
                if (col == 0 || col == 2) {
                    item->setTextAlignment(Qt::AlignCenter);
                } else {
                    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                }
            }
        }
        row++;
    }

    ui->labInfo->setText(QString::fromUtf8("共 %1 个应用项目").arg(row));
}

void Software_ProjectApplication::onAddClicked()
{
    QString newProjectId = generateNewProjectId();
    int row = model->rowCount();
    
    QStandardItem *item0 = new QStandardItem(QString::number(row + 1));
    item0->setData(newProjectId, Qt::UserRole);
    model->setItem(row, 0, item0);
    model->setItem(row, 1, new QStandardItem(QString::fromUtf8("新项目")));
    model->setItem(row, 2, new QStandardItem(QString::fromUtf8("PROJ-NEW")));
    model->setItem(row, 3, new QStandardItem(QString::fromUtf8("")));
    model->setItem(row, 4, new QStandardItem(QString::fromUtf8("")));

    ui->tableView->selectRow(row);
    ui->tableView->edit(model->index(row, 1));
}

void Software_ProjectApplication::onEditClicked()
{
    QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要编辑的项目"));
        return;
    }
    ui->tableView->edit(model->index(index.row(), 1));
}

void Software_ProjectApplication::onDeleteClicked()
{
    QModelIndex index = ui->tableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要删除的项目"));
        return;
    }

    if (QMessageBox::question(this, QString::fromUtf8("确认删除"),
        QString::fromUtf8("确定要删除选中的项目吗？"),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    QString projectId = model->item(index.row(), 0)->data(Qt::UserRole).toString();
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM software_project_table WHERE software_id = ? AND project_id = ?");
    query.addBindValue(m_softwareId);
    query.addBindValue(projectId);
    
    if (query.exec()) {
        model->removeRow(index.row());
        // 更新序号
        for (int i = 0; i < model->rowCount(); ++i) {
            model->item(i, 0)->setText(QString::number(i + 1));
        }
        showInfoMessage(QString::fromUtf8("删除成功"), QString::fromUtf8("项目已删除"));
    } else {
        showErrorMessage(QString::fromUtf8("删除失败"), query.lastError().text());
    }
}

void Software_ProjectApplication::onSaveClicked()
{
    if (!checkDatabaseConnection()) return;

    db.transaction();
    QSqlQuery query(db);

    // 先删除所有旧记录
    query.prepare("DELETE FROM software_project_table WHERE software_id = ?");
    query.addBindValue(m_softwareId);
    if (!query.exec()) {
        db.rollback();
        showErrorMessage(QString::fromUtf8("保存失败"), query.lastError().text());
        return;
    }

    // 插入所有记录
    for (int row = 0; row < model->rowCount(); ++row) {
        QString projectId = model->item(row, 0)->data(Qt::UserRole).toString();
        QString projectName = model->item(row, 1)->text();
        QString projectCode = model->item(row, 2)->text();
        QString description = model->item(row, 3)->text();
        QString remarks = model->item(row, 4)->text();

        query.prepare("INSERT INTO software_project_table "
                      "(software_id, project_id, project_name, project_code, project_description, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(m_softwareId);
        query.addBindValue(projectId);
        query.addBindValue(projectName);
        query.addBindValue(projectCode);
        query.addBindValue(description);
        query.addBindValue(remarks);

        if (!query.exec()) {
            db.rollback();
            showErrorMessage(QString::fromUtf8("保存失败"), query.lastError().text());
            return;
        }
    }

    db.commit();
    showInfoMessage(QString::fromUtf8("保存成功"), QString::fromUtf8("应用项目数据已保存"));
}

void Software_ProjectApplication::onCloseClicked()
{
    close();
}

QString Software_ProjectApplication::generateNewProjectId()
{
    QSqlQuery query(db);
    query.prepare("SELECT project_id FROM software_project_table WHERE software_id = ? ORDER BY project_id DESC LIMIT 1");
    query.addBindValue(m_softwareId);
    
    if (query.exec() && query.next()) {
        QString lastId = query.value(0).toString();
        int num = lastId.mid(4).toInt() + 1;
        return QString("PROJ%1").arg(num, 3, 10, QChar('0'));
    }
    return "PROJ001";
}

bool Software_ProjectApplication::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接已断开"));
            return false;
        }
    }
    return true;
}

void Software_ProjectApplication::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Software_ProjectApplication::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}
