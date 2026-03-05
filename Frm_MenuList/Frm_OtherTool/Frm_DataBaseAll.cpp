#include "Frm_DataBaseAll.h"
#include "ui_Frm_DataBaseAll.h"

Frm_DataBaseAll::Frm_DataBaseAll(QWidget *parent) : QWidget(parent), ui(new Ui::Frm_DataBaseAll)
{
    ui->setupUi(this);

    this->initForm();
    this->initConfig();
}

Frm_DataBaseAll::~Frm_DataBaseAll()
{
    delete ui;
}

void Frm_DataBaseAll::initForm()
{
    ui->frame->setFixedWidth(App_DBBase::RightWidth);
    QUIHelper::initTableView(ui->tableView);

    //实例化数据库通信类
    dbConn = new DbConnThread(this);
    dbConn->setDbFlag("数据库查询");

    //实例化翻页类
    dbPage = new DbPage(this);
    //关联查询记录总数
    connect(dbConn, SIGNAL(receiveCount(QString, int, int)), dbPage, SLOT(receiveCount(QString, int, int)));

    dbPage->setAllCenter(true);
    dbPage->setRecordsPerpage(30);
    dbPage->setWhereSql("where 1=1");

    //分页导航控件
    connect(ui->navPage, SIGNAL(selectPage(int)), dbPage, SLOT(selectPage(int)));
    connect(dbPage, SIGNAL(receivePage(quint32, quint32, quint32, quint32)),
            ui->navPage, SLOT(receivePage(quint32, quint32, quint32, quint32)));
    QLabel *labInfo = ui->navPage->getLabInfo();
    QList<QPushButton *> btns = ui->navPage->getBtnAll();
    dbPage->setControl(ui->tableView, ui->labPageTotal, 0, ui->labRecordsTotal, 0, ui->labSelectTime,
                       labInfo, btns.at(0), btns.at(1), btns.at(2), btns.at(3));

    //采用系统默认的样式并设置按钮固定尺寸
    ui->navPage->setShowStyle(false);
    ui->navPage->setShowGoPage(true);
    foreach (QPushButton *btn, btns) {
        btn->setFixedWidth(50);
    }
}

void Frm_DataBaseAll::initConfig()
{
    // 只显示SQLite，禁用选择
    ui->cboxDbType->addItem("SQLite");
    ui->cboxDbType->setCurrentText("SQLite");
    ui->cboxDbType->setEnabled(false);

    ui->txtDbName->setText(App_DBBase::LocalDbName);
    connect(ui->txtDbName, SIGNAL(textChanged(QString)), this, SLOT(saveConfig()));

    ui->txtCountName->setText("ID");
    ui->txtOrderSql->setText("ID asc");
}

void Frm_DataBaseAll::saveConfig()
{
    // 只保存数据库名称
    App_DBBase::LocalDbName = ui->txtDbName->text();
    App_DBBase::writeConfig();
}

void Frm_DataBaseAll::on_btnConnect_clicked()
{
    if (ui->btnConnect->text() == "连接数据库") {
        DbInfo dbInfo;
        // 连接名称使用窗体对象名，确保唯一性
        dbInfo.connName = this->objectName();
        // SQLite数据库文件路径
        dbInfo.dbName = DbHelper::getDbDefaultFile(App_DBBase::LocalDbName);
        // SQLite不需要主机、端口、用户名、密码
        dbInfo.hostName = "";
        dbInfo.hostPort = 0;
        dbInfo.userName = "";
        dbInfo.userPwd = "";

        // 固定使用SQLite
        dbConn->setConnInfo(DbType_Sqlite, dbInfo);
        if (dbConn->openDb()) {
            dbConn->start();
            ui->btnConnect->setText("断开数据库");
        } else {
            QUIHelper::showMessageBoxError("数据库连接失败!", 5);
        }
    } else {
        dbConn->stop();
        dbConn->closeDb();
        ui->btnConnect->setText("连接数据库");
        dbPage->clear();
    }

    QTimer::singleShot(100, this, SLOT(getTables()));
    QTimer::singleShot(1000, this, SLOT(on_btnDo_clicked()));
}

void Frm_DataBaseAll::on_btnCopy_clicked()
{
    // 只复制数据库名称
    ui->txtDbName->setText(App_DBBase::LocalDbName);
}

void Frm_DataBaseAll::getTables()
{
    if (!dbConn->getOk()) {
        return;
    }

    //取出数据库对应的表集合
    QStringList tables = dbConn->getDatabase().tables();
    ui->cboxTables->clear();
    ui->cboxTables->addItems(tables);
    if (tables.contains("sys_menu")) {
        ui->cboxTables->setCurrentIndex(ui->cboxTables->findText("sys_menu"));
    }
}

void Frm_DataBaseAll::on_btnDo_clicked()
{
    if (!dbConn->getOk()) {
        return;
    }

    // 动态从数据库表结构获取列信息
    QList<QString> columnNames;
    QList<int> columnWidths;
    QString currentTable = ui->cboxTables->currentText();
    if (!currentTable.isEmpty()) {
        QSqlRecord record = dbConn->getDatabase().record(currentTable);
        // 动态生成列名和计算列宽
        for (int i = 0; i < record.count(); ++i) {
            columnNames.append(record.fieldName(i));

            // 根据字段名称长度自动计算列宽
            int baseWidth = 100;
            int charWidth = record.fieldName(i).length() * 8;
            int width = qMax(baseWidth, charWidth);
            columnWidths.append(width);
        }
    }

    dbPage->setColumnNames(columnNames);
    dbPage->setColumnWidths(columnWidths);

    // 固定使用SQLite
    dbPage->setDbType(DbType_Sqlite);
    dbPage->setConnName(dbConn->getDatabase().connectionName());

    QString tableName = ui->cboxTables->currentText();
    QString countName = ui->txtCountName->text();
    QString orderSql = ui->txtOrderSql->text();
    dbPage->setTableName(tableName);
    dbPage->setOrderSql(orderSql);

    dbPage->select();
    dbConn->selectCount(tableName, countName, "where 1=1");
}

void Frm_DataBaseAll::on_cboxTables_currentIndexChanged(int)
{
    QString table = ui->cboxTables->currentText();
    QSqlRecord records = dbConn->getDatabase().record(table);
    ui->cboxRecords->clear();
    for (int i = 0; i < records.count(); ++i) {
        ui->cboxRecords->addItem(records.fieldName(i));
    }
}

void Frm_DataBaseAll::on_cboxRecords_currentIndexChanged(int)
{
    QString record = ui->cboxRecords->currentText();
    ui->txtCountName->setText(record);
    ui->txtOrderSql->setText(record + " asc");
}
