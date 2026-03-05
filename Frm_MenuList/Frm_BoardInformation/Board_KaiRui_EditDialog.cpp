#include "Board_KaiRui_EditDialog.h"
#include "ui_Board_KaiRui_EditDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDir>
#include <QApplication>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QInputDialog>
#include <QRegularExpression>
#include <QFile>

Board_KaiRui_EditDialog::Board_KaiRui_EditDialog(const QString &boardId, const QString &channelType,
                                                   QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Board_KaiRui_EditDialog),
    boardId(boardId),
    channelType(channelType),
    mainModel(mainModel),
    currentRow(row),
    isNewBoard(boardId.isEmpty()),
    projectModel(nullptr)
{
    ui->setupUi(this);

    if (isNewBoard) {
        setWindowTitle("新增凯瑞板卡");
        this->boardId = generateNewBoardId();
        this->channelType = "AI";
    } else {
        setWindowTitle(QString("编辑板卡信息 - %1 (%2)").arg(channelType).arg(boardId));
    }

    setAttribute(Qt::WA_DeleteOnClose);

    initDatabase();
    initForm();
    initData();

    if (!isNewBoard) {
        loadBoardData();
    } else {
        ui->boardIdEdit->setText(this->boardId);
        ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    }
}

Board_KaiRui_EditDialog::~Board_KaiRui_EditDialog()
{
    clearAllModels();
    delete ui;
}

void Board_KaiRui_EditDialog::clearAllModels()
{
    if (projectModel) {
        projectModel->clear();
        delete projectModel;
        projectModel = nullptr;
    }
}

void Board_KaiRui_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Board_KaiRui");
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "无法连接数据库: " + db.lastError().text());
        }
    }
}

bool Board_KaiRui_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Board_KaiRui_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Board_KaiRui_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

void Board_KaiRui_EditDialog::initForm()
{
    resize(1200, 800);

    ui->tabWidget->setTabText(0, "基本信息");
    ui->tabWidget->setTabText(1, "应用项目");
    ui->tabWidget->setTabText(2, "设备详情");

    ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!isNewBoard) {
        ui->boardIdEdit->setReadOnly(true);
    }

    // 初始化下拉框选项
    ui->channelTypeCombo->addItems({"AI", "AO", "DI", "DO", "混合", "其他"});
    ui->busTypeCombo->addItems({"PCI", "PCIe", "USB", "以太网", "串口", "CAN", "其他"});
    ui->boardTypeCombo->addItems({"数据采集卡", "控制输出卡", "通信卡", "信号调理卡", "多功能卡", "其他"});
    ui->connectorTypeCombo->addItems({"DB37", "DB25", "DB15", "DB9", "RJ45", "BNC", "端子台", "其他"});

    // 连接信号槽
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &Board_KaiRui_EditDialog::onSaveButtonClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &Board_KaiRui_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &Board_KaiRui_EditDialog::onTabChanged);

    // 图片浏览按钮
    connect(ui->browseImage1Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseImage1Clicked);
    connect(ui->browseImage2Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseImage2Clicked);
    connect(ui->browseImage3Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseImage3Clicked);
    connect(ui->browseImage4Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseImage4Clicked);

    // 应用项目按钮
    connect(ui->addProjectBtn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onAddProjectClicked);
    connect(ui->editProjectBtn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onEditProjectClicked);
    connect(ui->deleteProjectBtn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onDeleteProjectClicked);
    connect(ui->projectTableView, &QTableView::doubleClicked, this, &Board_KaiRui_EditDialog::onProjectDoubleClicked);
    connect(ui->saveProjectBtn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onSaveProjectClicked);

    // 设备详情按钮
    connect(ui->saveDetailBtn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onSaveDetailClicked);
    connect(ui->browseDetailImage1Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseDetailImage1Clicked);
    connect(ui->browseDetailImage2Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseDetailImage2Clicked);
    connect(ui->browseDetailImage3Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseDetailImage3Clicked);
    connect(ui->browseDetailImage4Btn, &QPushButton::clicked, this, &Board_KaiRui_EditDialog::onBrowseDetailImage4Clicked);
}

void Board_KaiRui_EditDialog::initData()
{
    setupTableViews();
}

void Board_KaiRui_EditDialog::setupTableViews()
{
    // 初始化应用项目表格
    projectModel = new QStandardItemModel(this);
    QStringList projHeaders = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", 
                               "项目地点", "开始日期", "结束日期", "状态", "备注"};
    projectModel->setHorizontalHeaderLabels(projHeaders);
    ui->projectTableView->setModel(projectModel);
    ui->projectTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->projectTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->projectTableView->horizontalHeader()->setStretchLastSection(true);
    ui->projectTableView->setAlternatingRowColors(true);

    // 设置列宽
    ui->projectTableView->setColumnWidth(0, 50);
    ui->projectTableView->setColumnWidth(1, 100);
    ui->projectTableView->setColumnWidth(2, 150);
    ui->projectTableView->setColumnWidth(3, 100);
    ui->projectTableView->setColumnWidth(4, 200);
    ui->projectTableView->setColumnWidth(5, 100);
    ui->projectTableView->setColumnWidth(6, 80);
    ui->projectTableView->setColumnWidth(7, 90);
    ui->projectTableView->setColumnWidth(8, 90);
    ui->projectTableView->setColumnWidth(9, 70);
}

void Board_KaiRui_EditDialog::loadBoardData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT * FROM board_kairui_main_table WHERE board_id = '%1'").arg(boardId);

    if (!query.exec(sql) || !query.next()) {
        showErrorMessage("加载错误", "无法加载板卡数据");
        return;
    }

    // 填充基本信息
    ui->boardIdEdit->setText(query.value("board_id").toString());
    ui->channelTypeCombo->setCurrentText(query.value("channel_type").toString());
    ui->channelCountSpin->setValue(query.value("channel_count").toInt());
    ui->busTypeCombo->setCurrentText(query.value("bus_type").toString());
    ui->boardTypeCombo->setCurrentText(query.value("board_type").toString());
    ui->connectorTypeCombo->setCurrentText(query.value("connector_type").toString());
    ui->costSpin->setValue(query.value("cost").toDouble());
    ui->descriptionEdit->setPlainText(query.value("description").toString());
    ui->createTimeEdit->setText(query.value("create_time").toString());
    
    ui->imagePath1Edit->setText(query.value("image_path1").toString());
    ui->imagePath2Edit->setText(query.value("image_path2").toString());
    ui->imagePath3Edit->setText(query.value("image_path3").toString());
    ui->imagePath4Edit->setText(query.value("image_path4").toString());

    // 加载子表数据
    loadProjectData();
    loadDeviceDetailData();
}

void Board_KaiRui_EditDialog::loadProjectData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT * FROM board_kairui_project_table WHERE board_id = '%1' ORDER BY project_id").arg(boardId);

    if (!query.exec(sql)) {
        qDebug() << "加载应用项目失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        projectModel->setItem(row, 1, new QStandardItem(query.value("project_id").toString()));
        projectModel->setItem(row, 2, new QStandardItem(query.value("project_name").toString()));
        projectModel->setItem(row, 3, new QStandardItem(query.value("project_code").toString()));
        projectModel->setItem(row, 4, new QStandardItem(query.value("project_description").toString()));
        projectModel->setItem(row, 5, new QStandardItem(query.value("customer_name").toString()));
        projectModel->setItem(row, 6, new QStandardItem(query.value("project_location").toString()));
        projectModel->setItem(row, 7, new QStandardItem(query.value("start_date").toString()));
        projectModel->setItem(row, 8, new QStandardItem(query.value("end_date").toString()));
        projectModel->setItem(row, 9, new QStandardItem(query.value("status").toString()));
        projectModel->setItem(row, 10, new QStandardItem(query.value("remarks").toString()));
        row++;
    }
}

void Board_KaiRui_EditDialog::loadDeviceDetailData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT * FROM board_kairui_detail_table WHERE board_id = '%1'").arg(boardId);

    if (!query.exec(sql) || !query.next()) {
        return;
    }

    ui->technicalParamsEdit->setPlainText(query.value("technical_params").toString());
    ui->designFeaturesEdit->setPlainText(query.value("design_features").toString());
    ui->applicationFieldEdit->setPlainText(query.value("application_field").toString());
    ui->interfaceDescEdit->setPlainText(query.value("interface_description").toString());
    ui->electricalCharEdit->setPlainText(query.value("electrical_characteristics").toString());
    ui->environmentalParamsEdit->setPlainText(query.value("environmental_params").toString());
    ui->currentVersionEdit->setText(query.value("current_version").toString());
    
    ui->detailImage1Edit->setText(query.value("detail_image1").toString());
    ui->detailImage2Edit->setText(query.value("detail_image2").toString());
    ui->detailImage3Edit->setText(query.value("detail_image3").toString());
    ui->detailImage4Edit->setText(query.value("detail_image4").toString());
}

void Board_KaiRui_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index);
    // 切换标签页时的处理
}

void Board_KaiRui_EditDialog::onSaveButtonClicked()
{
    saveBoardData();
}

void Board_KaiRui_EditDialog::onCancelButtonClicked()
{
    reject();
}

void Board_KaiRui_EditDialog::saveBoardData()
{
    if (!validateMainData()) {
        return;
    }

    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return;
    }

    bool success = true;

    // 保存主表数据
    if (!saveMainTableData()) {
        success = false;
    }

    // 保存应用项目数据
    if (success && !saveProjectDataWithoutTransaction()) {
        success = false;
    }

    // 保存设备详情数据
    if (success && !saveDeviceDetailDataWithoutTransaction()) {
        success = false;
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("保存成功", "板卡数据已保存");
            refreshMainModel();
            accept();
        } else {
            showErrorMessage("保存错误", "提交事务失败: " + db.lastError().text());
            db.rollback();
        }
    } else {
        db.rollback();
    }
}

bool Board_KaiRui_EditDialog::validateMainData()
{
    QString boardIdText = ui->boardIdEdit->text().trimmed();
    if (boardIdText.isEmpty()) {
        showErrorMessage("验证错误", "板卡型号ID不能为空！");
        ui->tabWidget->setCurrentIndex(0);
        ui->boardIdEdit->setFocus();
        return false;
    }

    // 检查ID是否重复（仅新增时）
    if (isNewBoard && checkDatabaseConnection()) {
        QSqlQuery query(db);
        QString sql = QString("SELECT COUNT(*) FROM board_kairui_main_table WHERE board_id = '%1'").arg(boardIdText);
        if (query.exec(sql) && query.next() && query.value(0).toInt() > 0) {
            showErrorMessage("验证错误", "该板卡型号ID已存在！");
            ui->boardIdEdit->setFocus();
            return false;
        }
    }

    return true;
}

bool Board_KaiRui_EditDialog::saveMainTableData()
{
    QSqlQuery query(db);
    QString sql;

    if (isNewBoard) {
        sql = "INSERT INTO board_kairui_main_table "
              "(board_id, channel_type, channel_count, bus_type, board_type, connector_type, "
              "cost, description, image_path1, image_path2, image_path3, image_path4, status, create_time) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1, datetime('now'))";
    } else {
        sql = "UPDATE board_kairui_main_table SET "
              "channel_type = ?, channel_count = ?, bus_type = ?, board_type = ?, connector_type = ?, "
              "cost = ?, description = ?, image_path1 = ?, image_path2 = ?, image_path3 = ?, image_path4 = ?, "
              "update_time = datetime('now') WHERE board_id = ?";
    }

    query.prepare(sql);

    if (isNewBoard) {
        query.addBindValue(ui->boardIdEdit->text().trimmed());
    }
    
    query.addBindValue(ui->channelTypeCombo->currentText());
    query.addBindValue(ui->channelCountSpin->value());
    query.addBindValue(ui->busTypeCombo->currentText());
    query.addBindValue(ui->boardTypeCombo->currentText());
    query.addBindValue(ui->connectorTypeCombo->currentText());
    query.addBindValue(ui->costSpin->value());
    query.addBindValue(ui->descriptionEdit->toPlainText());
    query.addBindValue(ui->imagePath1Edit->text());
    query.addBindValue(ui->imagePath2Edit->text());
    query.addBindValue(ui->imagePath3Edit->text());
    query.addBindValue(ui->imagePath4Edit->text());

    if (!isNewBoard) {
        query.addBindValue(boardId);
    }

    if (!query.exec()) {
        showErrorMessage("保存错误", "保存主表数据失败: " + query.lastError().text());
        return false;
    }

    // 更新boardId（新增时）
    if (isNewBoard) {
        boardId = ui->boardIdEdit->text().trimmed();
    }

    return true;
}

bool Board_KaiRui_EditDialog::saveProjectDataWithoutTransaction()
{
    QSqlQuery query(db);

    // 先删除旧数据
    QString deleteSql = QString("DELETE FROM board_kairui_project_table WHERE board_id = '%1'").arg(boardId);
    if (!query.exec(deleteSql)) {
        showErrorMessage("保存错误", "删除旧项目数据失败: " + query.lastError().text());
        return false;
    }

    // 插入新数据
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QString insertSql = "INSERT INTO board_kairui_project_table "
                            "(board_id, project_id, project_name, project_code, project_description, "
                            "customer_name, project_location, start_date, end_date, status, remarks) "
                            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
        
        query.prepare(insertSql);
        query.addBindValue(boardId);
        query.addBindValue(projectModel->item(row, 1) ? projectModel->item(row, 1)->text() : "");
        query.addBindValue(projectModel->item(row, 2) ? projectModel->item(row, 2)->text() : "");
        query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text() : "");
        query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text() : "");
        query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text() : "");
        query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text() : "");
        query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text() : "");
        query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text() : "");
        query.addBindValue(projectModel->item(row, 9) ? projectModel->item(row, 9)->text() : "");
        query.addBindValue(projectModel->item(row, 10) ? projectModel->item(row, 10)->text() : "");

        if (!query.exec()) {
            showErrorMessage("保存错误", QString("保存项目第%1行失败: %2").arg(row + 1).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

bool Board_KaiRui_EditDialog::saveDeviceDetailDataWithoutTransaction()
{
    QSqlQuery query(db);

    // 先检查是否存在记录
    QString checkSql = QString("SELECT COUNT(*) FROM board_kairui_detail_table WHERE board_id = '%1'").arg(boardId);
    bool recordExists = false;
    if (query.exec(checkSql) && query.next()) {
        recordExists = query.value(0).toInt() > 0;
    }

    QString sql;
    if (recordExists) {
        sql = "UPDATE board_kairui_detail_table SET "
              "technical_params = ?, design_features = ?, application_field = ?, "
              "interface_description = ?, electrical_characteristics = ?, environmental_params = ?, "
              "current_version = ?, detail_image1 = ?, detail_image2 = ?, detail_image3 = ?, detail_image4 = ?, "
              "update_time = datetime('now') WHERE board_id = ?";
    } else {
        sql = "INSERT INTO board_kairui_detail_table "
              "(technical_params, design_features, application_field, "
              "interface_description, electrical_characteristics, environmental_params, "
              "current_version, detail_image1, detail_image2, detail_image3, detail_image4, board_id) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    }

    query.prepare(sql);
    query.addBindValue(ui->technicalParamsEdit->toPlainText());
    query.addBindValue(ui->designFeaturesEdit->toPlainText());
    query.addBindValue(ui->applicationFieldEdit->toPlainText());
    query.addBindValue(ui->interfaceDescEdit->toPlainText());
    query.addBindValue(ui->electricalCharEdit->toPlainText());
    query.addBindValue(ui->environmentalParamsEdit->toPlainText());
    query.addBindValue(ui->currentVersionEdit->text());
    query.addBindValue(ui->detailImage1Edit->text());
    query.addBindValue(ui->detailImage2Edit->text());
    query.addBindValue(ui->detailImage3Edit->text());
    query.addBindValue(ui->detailImage4Edit->text());
    query.addBindValue(boardId);

    if (!query.exec()) {
        showErrorMessage("保存错误", "保存设备详情失败: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Board_KaiRui_EditDialog::saveProjectData()
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return false;
    }

    bool success = saveProjectDataWithoutTransaction();

    if (success) {
        if (!db.commit()) {
            showErrorMessage("保存错误", "提交事务失败");
            db.rollback();
            return false;
        }
    } else {
        db.rollback();
    }

    return success;
}

bool Board_KaiRui_EditDialog::saveDeviceDetailData()
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return false;
    }

    bool success = saveDeviceDetailDataWithoutTransaction();

    if (success) {
        if (!db.commit()) {
            showErrorMessage("保存错误", "提交事务失败");
            db.rollback();
            return false;
        }
    } else {
        db.rollback();
    }

    return success;
}

void Board_KaiRui_EditDialog::refreshMainModel()
{
    if (!mainModel || currentRow < 0 || isNewBoard) {
        return;
    }

    // 更新主界面表格中的数据
    mainModel->item(currentRow, 3)->setText(ui->channelTypeCombo->currentText());
    mainModel->item(currentRow, 4)->setText(QString::number(ui->channelCountSpin->value()));
    mainModel->item(currentRow, 5)->setText(ui->busTypeCombo->currentText());
    mainModel->item(currentRow, 6)->setText(ui->boardTypeCombo->currentText());
    mainModel->item(currentRow, 7)->setText(ui->connectorTypeCombo->currentText());
    mainModel->item(currentRow, 8)->setText(QString::number(ui->costSpin->value(), 'f', 2));
    mainModel->item(currentRow, 12)->setText(ui->descriptionEdit->toPlainText());
}

QString Board_KaiRui_EditDialog::generateNewBoardId()
{
    if (!checkDatabaseConnection()) {
        return "KR001";
    }

    QSqlQuery query(db);
    QString sql = "SELECT board_id FROM board_kairui_main_table WHERE board_id LIKE 'KR%' ORDER BY board_id DESC LIMIT 1";

    if (query.exec(sql) && query.next()) {
        QString lastId = query.value(0).toString();
        // 提取数字部分并加1
        QString numStr = lastId.mid(2);
        int num = numStr.toInt() + 1;
        return QString("KR%1").arg(num, 3, 10, QChar('0'));
    }

    return "KR001";
}

// ==================== 应用项目相关槽函数 ====================

void Board_KaiRui_EditDialog::onAddProjectClicked()
{
    int newRow = projectModel->rowCount();
    
    // 生成新项目ID
    QString newProjectId = QString("%1_P%2").arg(boardId).arg(newRow + 1, 3, 10, QChar('0'));
    
    projectModel->insertRow(newRow);
    projectModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    projectModel->setItem(newRow, 1, new QStandardItem(newProjectId));
    projectModel->setItem(newRow, 2, new QStandardItem(""));
    projectModel->setItem(newRow, 3, new QStandardItem(""));
    projectModel->setItem(newRow, 4, new QStandardItem(""));
    projectModel->setItem(newRow, 5, new QStandardItem(""));
    projectModel->setItem(newRow, 6, new QStandardItem(""));
    projectModel->setItem(newRow, 7, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    projectModel->setItem(newRow, 8, new QStandardItem(""));
    projectModel->setItem(newRow, 9, new QStandardItem("进行中"));
    projectModel->setItem(newRow, 10, new QStandardItem(""));

    // 选中新行并开始编辑
    QModelIndex index = projectModel->index(newRow, 2);
    ui->projectTableView->setCurrentIndex(index);
    ui->projectTableView->edit(index);
}

void Board_KaiRui_EditDialog::onEditProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage("编辑项目", "请先选择要编辑的项目！");
        return;
    }

    // 进入编辑模式
    ui->projectTableView->edit(index);
}

void Board_KaiRui_EditDialog::onDeleteProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (!index.isValid()) {
        showInfoMessage("删除项目", "请先选择要删除的项目！");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                               "确定要删除选中的项目吗？",
                                                               QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes) {
        projectModel->removeRow(index.row());
        
        // 重新编号
        for (int i = 0; i < projectModel->rowCount(); ++i) {
            projectModel->item(i, 0)->setText(QString::number(i + 1));
        }
    }
}

void Board_KaiRui_EditDialog::onProjectDoubleClicked(const QModelIndex &index)
{
    if (index.isValid()) {
        ui->projectTableView->edit(index);
    }
}

void Board_KaiRui_EditDialog::onSaveProjectClicked()
{
    if (isNewBoard) {
        showInfoMessage("保存项目", "请先保存板卡基本信息！");
        return;
    }

    if (saveProjectData()) {
        showInfoMessage("保存成功", "应用项目数据已保存！");
    }
}

// ==================== 设备详情相关槽函数 ====================

void Board_KaiRui_EditDialog::onSaveDetailClicked()
{
    if (isNewBoard) {
        showInfoMessage("保存详情", "请先保存板卡基本信息！");
        return;
    }

    if (saveDeviceDetailData()) {
        showInfoMessage("保存成功", "设备详情数据已保存！");
    }
}

// ==================== 图片浏览相关槽函数 ====================

void Board_KaiRui_EditDialog::browseImage(int imageIndex)
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片",
                                                    QApplication::applicationDirPath() + "/images",
                                                    "Image Files (*.jpg *.jpeg *.png *.bmp *.gif);;All Files (*)");
    if (fileName.isEmpty()) {
        return;
    }

    QString relativePath = convertToRelativeImagePath(fileName);
    
    switch (imageIndex) {
    case 1: ui->imagePath1Edit->setText(relativePath); break;
    case 2: ui->imagePath2Edit->setText(relativePath); break;
    case 3: ui->imagePath3Edit->setText(relativePath); break;
    case 4: ui->imagePath4Edit->setText(relativePath); break;
    }
}

void Board_KaiRui_EditDialog::browseDetailImage(int imageIndex)
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片",
                                                    QApplication::applicationDirPath() + "/images",
                                                    "Image Files (*.jpg *.jpeg *.png *.bmp *.gif);;All Files (*)");
    if (fileName.isEmpty()) {
        return;
    }

    QString relativePath = convertToRelativeImagePath(fileName);
    
    switch (imageIndex) {
    case 1: ui->detailImage1Edit->setText(relativePath); break;
    case 2: ui->detailImage2Edit->setText(relativePath); break;
    case 3: ui->detailImage3Edit->setText(relativePath); break;
    case 4: ui->detailImage4Edit->setText(relativePath); break;
    }
}

void Board_KaiRui_EditDialog::onBrowseImage1Clicked() { browseImage(1); }
void Board_KaiRui_EditDialog::onBrowseImage2Clicked() { browseImage(2); }
void Board_KaiRui_EditDialog::onBrowseImage3Clicked() { browseImage(3); }
void Board_KaiRui_EditDialog::onBrowseImage4Clicked() { browseImage(4); }

void Board_KaiRui_EditDialog::onBrowseDetailImage1Clicked() { browseDetailImage(1); }
void Board_KaiRui_EditDialog::onBrowseDetailImage2Clicked() { browseDetailImage(2); }
void Board_KaiRui_EditDialog::onBrowseDetailImage3Clicked() { browseDetailImage(3); }
void Board_KaiRui_EditDialog::onBrowseDetailImage4Clicked() { browseDetailImage(4); }

QString Board_KaiRui_EditDialog::convertToRelativeImagePath(const QString &fullPath)
{
    QString appDir = QApplication::applicationDirPath();
    
    if (fullPath.startsWith(appDir)) {
        return fullPath.mid(appDir.length());
    }
    
    // 如果不在应用目录下，复制到images目录
    return copyImageToAppDirectory(fullPath);
}

QString Board_KaiRui_EditDialog::copyImageToAppDirectory(const QString &sourcePath)
{
    QString imagesDir = QApplication::applicationDirPath() + "/images";
    QDir dir(imagesDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QFileInfo fileInfo(sourcePath);
    QString destFileName = QString("%1_%2.%3").arg(boardId)
                                               .arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"))
                                               .arg(fileInfo.suffix());
    QString destPath = imagesDir + "/" + destFileName;

    if (QFile::copy(sourcePath, destPath)) {
        return "/images/" + destFileName;
    }

    return sourcePath;
}

void Board_KaiRui_EditDialog::updateImagePreview(const QString &imagePath, int imageIndex)
{
    Q_UNUSED(imagePath);
    Q_UNUSED(imageIndex);
    // 图片预览功能（可选实现）
}

bool Board_KaiRui_EditDialog::validateProjectData()
{
    // 项目数据验证
    return true;
}
