#include "Board_JiGuang_EditDialog.h"
#include "ui_Board_JiGuang_EditDialog.h"
#include "App_DBTableList.h"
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

Board_JiGuang_EditDialog::Board_JiGuang_EditDialog(const QString &boardId, const QString &channelType,
                                                   QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Board_JiGuang_EditDialog),
    boardId(boardId),
    channelType(channelType),
    mainModel(mainModel),
    currentRow(row),
    isNewBoard(boardId.isEmpty()),
    projectModel(nullptr)
{
    ui->setupUi(this);

    if (isNewBoard) {
        setWindowTitle("新增极光板卡");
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

Board_JiGuang_EditDialog::~Board_JiGuang_EditDialog()
{
    clearAllModels();
    delete ui;
}

void Board_JiGuang_EditDialog::clearAllModels()
{
    if (projectModel) {
        projectModel->clear();
        delete projectModel;
        projectModel = nullptr;
    }
}

void Board_JiGuang_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Board_JiGuang");
    if (!db.open()) {
        showErrorMessage("数据库错误", "无法连接数据库: " + db.lastError().text());
    }
}

void Board_JiGuang_EditDialog::initForm()
{
    resize(1200, 900);

    ui->tabWidget->setTabText(0, "基本信息");
    ui->tabWidget->setTabText(1, "应用项目");
    ui->tabWidget->setTabText(2, "设备详情");

    ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!isNewBoard) {
        ui->boardIdEdit->setReadOnly(true);
    }

    // 设置通道类型下拉框
    ui->channelTypeCombo->addItem("AI");
    ui->channelTypeCombo->addItem("AO");
    ui->channelTypeCombo->addItem("DI");
    ui->channelTypeCombo->addItem("DO");
    ui->channelTypeCombo->addItem("DI/DO");
    ui->channelTypeCombo->addItem("混合");
    
    // 设置总线类型下拉框
    ui->busTypeCombo->addItem("PCI");
    ui->busTypeCombo->addItem("PCIe");
    ui->busTypeCombo->addItem("USB");
    ui->busTypeCombo->addItem("以太网");
    ui->busTypeCombo->addItem("串口");
    
    // 设置板卡类型下拉框
    ui->boardTypeCombo->addItem("数据采集卡");
    ui->boardTypeCombo->addItem("控制输出卡");
    ui->boardTypeCombo->addItem("数字IO卡");
    ui->boardTypeCombo->addItem("多功能采集卡");
    ui->boardTypeCombo->addItem("通信卡");
    
    // 设置连接器类型下拉框
    ui->connectorTypeCombo->addItem("DB37");
    ui->connectorTypeCombo->addItem("DB25");
    ui->connectorTypeCombo->addItem("DB15");
    ui->connectorTypeCombo->addItem("DB9");
    ui->connectorTypeCombo->addItem("端子排");
    ui->connectorTypeCombo->addItem("RJ45");

    // 连接信号槽
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &Board_JiGuang_EditDialog::onSaveButtonClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &Board_JiGuang_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &Board_JiGuang_EditDialog::onTabChanged);
    
    // 图片浏览按钮
    connect(ui->browseImage1Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseImage1Clicked);
    connect(ui->browseImage2Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseImage2Clicked);
    connect(ui->browseImage3Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseImage3Clicked);
    connect(ui->browseImage4Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseImage4Clicked);

    // 应用项目按钮
    connect(ui->addProjectBtn, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onAddProjectClicked);
    connect(ui->editProjectBtn, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onEditProjectClicked);
    connect(ui->deleteProjectBtn, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onDeleteProjectClicked);
    connect(ui->projectTableView, &QTableView::doubleClicked, this, &Board_JiGuang_EditDialog::onProjectDoubleClicked);
    connect(ui->saveProjectBtn, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onSaveProjectClicked);

    // 设备详情按钮
    connect(ui->saveDetailBtn, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onSaveDetailClicked);
    
    // 详情图片浏览
    connect(ui->browseDetailImage1Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseDetailImage1Clicked);
    connect(ui->browseDetailImage2Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseDetailImage2Clicked);
    connect(ui->browseDetailImage3Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseDetailImage3Clicked);
    connect(ui->browseDetailImage4Button, &QPushButton::clicked, this, &Board_JiGuang_EditDialog::onBrowseDetailImage4Clicked);
}

void Board_JiGuang_EditDialog::initData()
{
    setupTableViews();
}

void Board_JiGuang_EditDialog::setupTableViews()
{
    // 初始化应用项目表格
    projectModel = new QStandardItemModel(this);
    QStringList projHeaders = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    projectModel->setHorizontalHeaderLabels(projHeaders);
    ui->projectTableView->setModel(projectModel);
    ui->projectTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->projectTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->projectTableView->horizontalHeader()->setStretchLastSection(true);
}

void Board_JiGuang_EditDialog::loadBoardData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 从数据库加载基本信息
    QSqlQuery query(db);
    QString sql = "SELECT board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, "
                  "image_path1, image_path2, image_path3, image_path4, description, create_time "
                  "FROM board_jiguang_main_table WHERE board_id = ?";
    
    query.prepare(sql);
    query.addBindValue(boardId);
    
    if (query.exec() && query.next()) {
        ui->boardIdEdit->setText(query.value("board_id").toString());
        ui->channelTypeCombo->setCurrentText(query.value("channel_type").toString());
        ui->channelCountSpinBox->setValue(query.value("channel_count").toInt());
        ui->busTypeCombo->setCurrentText(query.value("bus_type").toString());
        ui->boardTypeCombo->setCurrentText(query.value("board_type").toString());
        ui->connectorTypeCombo->setCurrentText(query.value("connector_type").toString());
        ui->costSpinBox->setValue(query.value("cost").toDouble());
        
        ui->imagePath1Edit->setText(query.value("image_path1").toString());
        ui->imagePath2Edit->setText(query.value("image_path2").toString());
        ui->imagePath3Edit->setText(query.value("image_path3").toString());
        ui->imagePath4Edit->setText(query.value("image_path4").toString());
        
        // 更新图片预览
        updateImagePreview(query.value("image_path1").toString(), 1);
        updateImagePreview(query.value("image_path2").toString(), 2);
        updateImagePreview(query.value("image_path3").toString(), 3);
        updateImagePreview(query.value("image_path4").toString(), 4);
        
        ui->descriptionEdit->setPlainText(query.value("description").toString());
        ui->createTimeEdit->setText(query.value("create_time").toDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    }

    loadProjectData();
    loadDeviceDetailData();
}

void Board_JiGuang_EditDialog::updateImagePreview(const QString &imagePath, int imageIndex)
{
    QLabel *previewLabel = nullptr;
    switch (imageIndex) {
    case 1: previewLabel = ui->imagePreview1; break;
    case 2: previewLabel = ui->imagePreview2; break;
    case 3: previewLabel = ui->imagePreview3; break;
    case 4: previewLabel = ui->imagePreview4; break;
    default: return;
    }
    
    if (!previewLabel) return;
    
    QString fullPath = imagePath;
    if (!imagePath.isEmpty() && !QFile::exists(imagePath)) {
        fullPath = QApplication::applicationDirPath() + imagePath;
    }
    
    if (!fullPath.isEmpty() && QFile::exists(fullPath)) {
        QPixmap pixmap(fullPath);
        if (!pixmap.isNull()) {
            previewLabel->setPixmap(pixmap.scaled(100, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            return;
        }
    }
    
    previewLabel->setText("无图片");
}

void Board_JiGuang_EditDialog::loadProjectData()
{
    if (!checkDatabaseConnection()) return;

    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, customer_name, "
                          "project_location, start_date, end_date, budget, status, remarks "
                          "FROM board_jiguang_project_table WHERE board_id = ? "
                          "ORDER BY start_date DESC");

    query.prepare(sql);
    query.addBindValue(boardId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (projectModel->rowCount() <= row) {
                projectModel->insertRow(row);
            }

            projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
            projectModel->setItem(row, 1, new QStandardItem(query.value("project_id").toString()));
            projectModel->setItem(row, 2, new QStandardItem(query.value("project_name").toString()));
            projectModel->setItem(row, 3, new QStandardItem(query.value("project_code").toString()));
            projectModel->setItem(row, 4, new QStandardItem(query.value("project_description").toString()));
            projectModel->setItem(row, 5, new QStandardItem(query.value("customer_name").toString()));
            projectModel->setItem(row, 6, new QStandardItem(query.value("project_location").toString()));
            projectModel->setItem(row, 7, new QStandardItem(query.value("start_date").toDate().toString("yyyy-MM-dd")));
            projectModel->setItem(row, 8, new QStandardItem(query.value("end_date").toDate().toString("yyyy-MM-dd")));
            projectModel->setItem(row, 9, new QStandardItem(QString::number(query.value("budget").toDouble(), 'f', 2)));
            projectModel->setItem(row, 10, new QStandardItem(query.value("status").toString()));
            projectModel->setItem(row, 11, new QStandardItem(query.value("remarks").toString()));

            row++;
        }
    } else {
        qDebug() << "加载应用项目数据失败:" << query.lastError().text();
    }
}

void Board_JiGuang_EditDialog::loadDeviceDetailData()
{
    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = QString("SELECT input_range, output_range, resolution, sampling_rate, accuracy, "
                          "input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption, "
                          "dimensions, weight, operating_temperature, storage_temperature, humidity, "
                          "driver_support, sdk_support, protocol_support, certifications, standards, "
                          "technical_parameters, features, application_scenarios, notes, "
                          "detail_image1, detail_image2, detail_image3, detail_image4 "
                          "FROM board_jiguang_detail_table WHERE board_id = ?");

    query.prepare(sql);
    query.addBindValue(boardId);

    if (query.exec() && query.next()) {
        ui->inputRangeEdit->setText(query.value("input_range").toString());
        ui->outputRangeEdit->setText(query.value("output_range").toString());
        ui->resolutionEdit->setText(query.value("resolution").toString());
        ui->samplingRateEdit->setText(query.value("sampling_rate").toString());
        ui->accuracyEdit->setText(query.value("accuracy").toString());
        ui->inputImpedanceEdit->setText(query.value("input_impedance").toString());
        ui->outputImpedanceEdit->setText(query.value("output_impedance").toString());
        ui->isolationVoltageEdit->setText(query.value("isolation_voltage").toString());
        ui->powerSupplyEdit->setText(query.value("power_supply").toString());
        ui->powerConsumptionEdit->setText(query.value("power_consumption").toString());
        ui->dimensionsEdit->setText(query.value("dimensions").toString());
        ui->weightEdit->setText(query.value("weight").toString());
        ui->operatingTemperatureEdit->setText(query.value("operating_temperature").toString());
        ui->storageTemperatureEdit->setText(query.value("storage_temperature").toString());
        ui->humidityEdit->setText(query.value("humidity").toString());
        ui->driverSupportEdit->setPlainText(query.value("driver_support").toString());
        ui->sdkSupportEdit->setPlainText(query.value("sdk_support").toString());
        ui->protocolSupportEdit->setPlainText(query.value("protocol_support").toString());
        ui->certificationsEdit->setText(query.value("certifications").toString());
        ui->standardsEdit->setText(query.value("standards").toString());
        ui->technicalParametersEdit->setPlainText(query.value("technical_parameters").toString());
        ui->featuresEdit->setPlainText(query.value("features").toString());
        ui->applicationScenariosEdit->setPlainText(query.value("application_scenarios").toString());
        ui->notesEdit->setPlainText(query.value("notes").toString());
        
        ui->detailImage1Edit->setText(query.value("detail_image1").toString());
        ui->detailImage2Edit->setText(query.value("detail_image2").toString());
        ui->detailImage3Edit->setText(query.value("detail_image3").toString());
        ui->detailImage4Edit->setText(query.value("detail_image4").toString());
    }
}

void Board_JiGuang_EditDialog::saveBoardData()
{
    if (!validateMainData()) {
        return;
    }

    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    bool success = true;
    QString errorMsg;

    try {
        success = saveMainTableData();

        if (success) {
            success = saveProjectDataWithoutTransaction();
        }

        if (success) {
            success = saveDeviceDetailDataWithoutTransaction();
        }

    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("保存过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("保存成功", "板卡信息已保存！");
            refreshMainModel();
            accept();
        } else {
            db.rollback();
            showErrorMessage("保存失败", "提交事务失败: " + db.lastError().text());
        }
    } else {
        db.rollback();
        if (!errorMsg.isEmpty()) {
            showErrorMessage("保存失败", errorMsg);
        }
    }
}

bool Board_JiGuang_EditDialog::saveMainTableData()
{
    QSqlQuery query(db);
    QString sql;

    if (isNewBoard) {
        sql = "INSERT INTO board_jiguang_main_table (board_id, channel_type, channel_count, bus_type, board_type, "
              "connector_type, cost, image_path1, image_path2, image_path3, image_path4, description, status) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";
    } else {
        sql = "UPDATE board_jiguang_main_table SET channel_type = ?, channel_count = ?, bus_type = ?, board_type = ?, "
              "connector_type = ?, cost = ?, image_path1 = ?, image_path2 = ?, image_path3 = ?, image_path4 = ?, description = ? "
              "WHERE board_id = ?";
    }

    query.prepare(sql);

    if (isNewBoard) {
        query.addBindValue(ui->boardIdEdit->text());
        query.addBindValue(ui->channelTypeCombo->currentText());
        query.addBindValue(ui->channelCountSpinBox->value());
        query.addBindValue(ui->busTypeCombo->currentText());
        query.addBindValue(ui->boardTypeCombo->currentText());
        query.addBindValue(ui->connectorTypeCombo->currentText());
        query.addBindValue(ui->costSpinBox->value());
        query.addBindValue(ui->imagePath1Edit->text());
        query.addBindValue(ui->imagePath2Edit->text());
        query.addBindValue(ui->imagePath3Edit->text());
        query.addBindValue(ui->imagePath4Edit->text());
        query.addBindValue(ui->descriptionEdit->toPlainText());
    } else {
        query.addBindValue(ui->channelTypeCombo->currentText());
        query.addBindValue(ui->channelCountSpinBox->value());
        query.addBindValue(ui->busTypeCombo->currentText());
        query.addBindValue(ui->boardTypeCombo->currentText());
        query.addBindValue(ui->connectorTypeCombo->currentText());
        query.addBindValue(ui->costSpinBox->value());
        query.addBindValue(ui->imagePath1Edit->text());
        query.addBindValue(ui->imagePath2Edit->text());
        query.addBindValue(ui->imagePath3Edit->text());
        query.addBindValue(ui->imagePath4Edit->text());
        query.addBindValue(ui->descriptionEdit->toPlainText());
        query.addBindValue(boardId);
    }

    if (!query.exec()) {
        showErrorMessage("保存主表失败", query.lastError().text());
        return false;
    }

    return true;
}

bool Board_JiGuang_EditDialog::saveProjectDataWithoutTransaction()
{
    // 先删除现有数据
    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM board_jiguang_project_table WHERE board_id = ?");
    deleteQuery.addBindValue(boardId);
    if (!deleteQuery.exec()) {
        showErrorMessage("删除项目数据失败", deleteQuery.lastError().text());
        return false;
    }

    // 插入新数据
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QSqlQuery insertQuery(db);
        QString sql = "INSERT INTO board_jiguang_project_table "
                      "(board_id, project_id, project_name, project_code, project_description, customer_name, "
                      "project_location, start_date, end_date, budget, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        insertQuery.prepare(sql);
        insertQuery.addBindValue(boardId);
        insertQuery.addBindValue(projectModel->item(row, 1) ? projectModel->item(row, 1)->text() : "");
        insertQuery.addBindValue(projectModel->item(row, 2) ? projectModel->item(row, 2)->text() : "");
        insertQuery.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text() : "");
        insertQuery.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text() : "");
        insertQuery.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text() : "");
        insertQuery.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text() : "");

        QString startDate = projectModel->item(row, 7) ? projectModel->item(row, 7)->text() : "";
        QString endDate = projectModel->item(row, 8) ? projectModel->item(row, 8)->text() : "";
        insertQuery.addBindValue(startDate.isEmpty() ? QVariant() : startDate);
        insertQuery.addBindValue(endDate.isEmpty() ? QVariant() : endDate);

        insertQuery.addBindValue(projectModel->item(row, 9) ? projectModel->item(row, 9)->text().toDouble() : 0.0);
        insertQuery.addBindValue(projectModel->item(row, 10) ? projectModel->item(row, 10)->text() : "进行中");
        insertQuery.addBindValue(projectModel->item(row, 11) ? projectModel->item(row, 11)->text() : "");

        if (!insertQuery.exec()) {
            qDebug() << "插入项目数据失败:" << insertQuery.lastError().text();
            return false;
        }
    }

    return true;
}

bool Board_JiGuang_EditDialog::saveDeviceDetailDataWithoutTransaction()
{
    QSqlQuery query(db);

    // 先检查是否存在记录
    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT COUNT(*) FROM board_jiguang_detail_table WHERE board_id = ?");
    checkQuery.addBindValue(boardId);

    bool exists = false;
    if (checkQuery.exec() && checkQuery.next()) {
        exists = (checkQuery.value(0).toInt() > 0);
    }

    QString sql;
    if (exists) {
        sql = "UPDATE board_jiguang_detail_table SET "
              "input_range = ?, output_range = ?, resolution = ?, sampling_rate = ?, accuracy = ?, "
              "input_impedance = ?, output_impedance = ?, isolation_voltage = ?, power_supply = ?, power_consumption = ?, "
              "dimensions = ?, weight = ?, operating_temperature = ?, storage_temperature = ?, humidity = ?, "
              "driver_support = ?, sdk_support = ?, protocol_support = ?, certifications = ?, standards = ?, "
              "technical_parameters = ?, features = ?, application_scenarios = ?, notes = ?, "
              "detail_image1 = ?, detail_image2 = ?, detail_image3 = ?, detail_image4 = ? "
              "WHERE board_id = ?";
    } else {
        sql = "INSERT INTO board_jiguang_detail_table "
              "(input_range, output_range, resolution, sampling_rate, accuracy, "
              "input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption, "
              "dimensions, weight, operating_temperature, storage_temperature, humidity, "
              "driver_support, sdk_support, protocol_support, certifications, standards, "
              "technical_parameters, features, application_scenarios, notes, "
              "detail_image1, detail_image2, detail_image3, detail_image4, board_id) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    }

    query.prepare(sql);
    query.addBindValue(ui->inputRangeEdit->text());
    query.addBindValue(ui->outputRangeEdit->text());
    query.addBindValue(ui->resolutionEdit->text());
    query.addBindValue(ui->samplingRateEdit->text());
    query.addBindValue(ui->accuracyEdit->text());
    query.addBindValue(ui->inputImpedanceEdit->text());
    query.addBindValue(ui->outputImpedanceEdit->text());
    query.addBindValue(ui->isolationVoltageEdit->text());
    query.addBindValue(ui->powerSupplyEdit->text());
    query.addBindValue(ui->powerConsumptionEdit->text());
    query.addBindValue(ui->dimensionsEdit->text());
    query.addBindValue(ui->weightEdit->text());
    query.addBindValue(ui->operatingTemperatureEdit->text());
    query.addBindValue(ui->storageTemperatureEdit->text());
    query.addBindValue(ui->humidityEdit->text());
    query.addBindValue(ui->driverSupportEdit->toPlainText());
    query.addBindValue(ui->sdkSupportEdit->toPlainText());
    query.addBindValue(ui->protocolSupportEdit->toPlainText());
    query.addBindValue(ui->certificationsEdit->text());
    query.addBindValue(ui->standardsEdit->text());
    query.addBindValue(ui->technicalParametersEdit->toPlainText());
    query.addBindValue(ui->featuresEdit->toPlainText());
    query.addBindValue(ui->applicationScenariosEdit->toPlainText());
    query.addBindValue(ui->notesEdit->toPlainText());
    query.addBindValue(ui->detailImage1Edit->text());
    query.addBindValue(ui->detailImage2Edit->text());
    query.addBindValue(ui->detailImage3Edit->text());
    query.addBindValue(ui->detailImage4Edit->text());
    query.addBindValue(boardId);

    if (!query.exec()) {
        showErrorMessage("保存设备详情失败", query.lastError().text());
        return false;
    }

    return true;
}

bool Board_JiGuang_EditDialog::validateMainData()
{
    if (ui->boardIdEdit->text().trimmed().isEmpty()) {
        showErrorMessage("验证失败", "型号ID不能为空！");
        ui->tabWidget->setCurrentIndex(0);
        ui->boardIdEdit->setFocus();
        return false;
    }

    return true;
}

void Board_JiGuang_EditDialog::refreshMainModel()
{
    if (!mainModel || currentRow < 0) return;

    // 更新主模型中的数据
    if (currentRow < mainModel->rowCount()) {
        mainModel->item(currentRow, 2)->setText(ui->boardIdEdit->text());
        mainModel->item(currentRow, 3)->setText(ui->channelTypeCombo->currentText());
        mainModel->item(currentRow, 4)->setText(QString::number(ui->channelCountSpinBox->value()));
        mainModel->item(currentRow, 5)->setText(ui->busTypeCombo->currentText());
        mainModel->item(currentRow, 6)->setText(ui->boardTypeCombo->currentText());
        mainModel->item(currentRow, 7)->setText(ui->connectorTypeCombo->currentText());
        mainModel->item(currentRow, 8)->setText(QString::number(ui->costSpinBox->value(), 'f', 2));
        mainModel->item(currentRow, 12)->setText(ui->descriptionEdit->toPlainText());
    }
}

// ========== 图片浏览槽函数 ==========
void Board_JiGuang_EditDialog::browseImage(int imageIndex)
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择板卡图片",
                                                    QApplication::applicationDirPath(),
                                                    "图片文件 (*.jpg *.jpeg *.png *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        QString relativePath = convertToRelativeImagePath(fileName);
        
        switch (imageIndex) {
        case 1: ui->imagePath1Edit->setText(relativePath); break;
        case 2: ui->imagePath2Edit->setText(relativePath); break;
        case 3: ui->imagePath3Edit->setText(relativePath); break;
        case 4: ui->imagePath4Edit->setText(relativePath); break;
        }
        
        updateImagePreview(relativePath, imageIndex);
    }
}

void Board_JiGuang_EditDialog::onBrowseImage1Clicked() { browseImage(1); }
void Board_JiGuang_EditDialog::onBrowseImage2Clicked() { browseImage(2); }
void Board_JiGuang_EditDialog::onBrowseImage3Clicked() { browseImage(3); }
void Board_JiGuang_EditDialog::onBrowseImage4Clicked() { browseImage(4); }

void Board_JiGuang_EditDialog::browseDetailImage(int imageIndex)
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择详情图片",
                                                    QApplication::applicationDirPath(),
                                                    "图片文件 (*.jpg *.jpeg *.png *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        QString relativePath = convertToRelativeImagePath(fileName);
        
        switch (imageIndex) {
        case 1: ui->detailImage1Edit->setText(relativePath); break;
        case 2: ui->detailImage2Edit->setText(relativePath); break;
        case 3: ui->detailImage3Edit->setText(relativePath); break;
        case 4: ui->detailImage4Edit->setText(relativePath); break;
        }
    }
}

void Board_JiGuang_EditDialog::onBrowseDetailImage1Clicked() { browseDetailImage(1); }
void Board_JiGuang_EditDialog::onBrowseDetailImage2Clicked() { browseDetailImage(2); }
void Board_JiGuang_EditDialog::onBrowseDetailImage3Clicked() { browseDetailImage(3); }
void Board_JiGuang_EditDialog::onBrowseDetailImage4Clicked() { browseDetailImage(4); }

QString Board_JiGuang_EditDialog::convertToRelativeImagePath(const QString &fullPath)
{
    QString appDir = QApplication::applicationDirPath();

    if (fullPath.startsWith(appDir)) {
        QString relativePath = fullPath.mid(appDir.length());
        relativePath = relativePath.replace('\\', '/');
        return relativePath;
    } else {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "图片位置",
            "选择的图片不在应用程序目录下，是否复制到 images 目录？",
            QMessageBox::Yes | QMessageBox::No
        );

        if (reply == QMessageBox::Yes) {
            QString newPath = copyImageToAppDirectory(fullPath);
            if (!newPath.isEmpty()) {
                return newPath;
            }
        }

        return fullPath;
    }
}

QString Board_JiGuang_EditDialog::copyImageToAppDirectory(const QString &sourcePath)
{
    QFileInfo fileInfo(sourcePath);
    QString fileName = fileInfo.fileName();

    QString imagesDir = QApplication::applicationDirPath() + "/images/Board_JiGuang";
    QDir dir;

    if (!dir.exists(imagesDir)) {
        if (!dir.mkpath(imagesDir)) {
            showErrorMessage("创建目录失败", "无法创建图片目录: " + imagesDir);
            return "";
        }
    }

    QString destinationPath = imagesDir + "/" + fileName;

    if (QFile::exists(destinationPath)) {
        QString baseName = fileInfo.completeBaseName();
        QString suffix = fileInfo.suffix();

        int counter = 1;
        do {
            destinationPath = imagesDir + "/" + baseName + "_" + QString::number(counter) + "." + suffix;
            counter++;
        } while (QFile::exists(destinationPath) && counter < 100);
    }

    if (QFile::copy(sourcePath, destinationPath)) {
        QString relativePath = "/images/Board_JiGuang/" + QFileInfo(destinationPath).fileName();
        return relativePath;
    } else {
        showErrorMessage("复制失败", "无法复制图片到目标目录: " + destinationPath);
        return "";
    }
}

// ========== 应用项目相关槽函数 ==========
void Board_JiGuang_EditDialog::onAddProjectClicked()
{
    int row = projectModel->rowCount();
    projectModel->insertRow(row);

    QString newProjectId = QString("PROJ%1").arg(row + 1, 3, 10, QChar('0'));

    projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
    projectModel->setItem(row, 1, new QStandardItem(newProjectId));
    projectModel->setItem(row, 2, new QStandardItem("新项目"));
    projectModel->setItem(row, 3, new QStandardItem(""));
    projectModel->setItem(row, 4, new QStandardItem(""));
    projectModel->setItem(row, 5, new QStandardItem(""));
    projectModel->setItem(row, 6, new QStandardItem(""));
    projectModel->setItem(row, 7, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    projectModel->setItem(row, 8, new QStandardItem(""));
    projectModel->setItem(row, 9, new QStandardItem("0.00"));
    projectModel->setItem(row, 10, new QStandardItem("进行中"));
    projectModel->setItem(row, 11, new QStandardItem(""));

    ui->projectTableView->selectRow(row);
    ui->projectTableView->edit(projectModel->index(row, 2));
}

void Board_JiGuang_EditDialog::onEditProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        ui->projectTableView->edit(index);
    } else {
        showInfoMessage("编辑项目", "请先选择一个项目！");
    }
}

void Board_JiGuang_EditDialog::onDeleteProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        int row = index.row();
        QString projectName = projectModel->item(row, 2) ? projectModel->item(row, 2)->text() : "";

        QMessageBox::StandardButton reply;
        reply = QMessageBox::question(this, "确认删除",
                                      QString("确定要删除项目 \"%1\" 吗？").arg(projectName),
                                      QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            projectModel->removeRow(row);

            // 更新序号
            for (int i = 0; i < projectModel->rowCount(); ++i) {
                if (projectModel->item(i, 0)) {
                    projectModel->item(i, 0)->setText(QString::number(i + 1));
                }
            }
        }
    } else {
        showInfoMessage("删除项目", "请先选择一个项目！");
    }
}

void Board_JiGuang_EditDialog::onProjectDoubleClicked(const QModelIndex &index)
{
    ui->projectTableView->edit(index);
}

void Board_JiGuang_EditDialog::onSaveProjectClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return;
    }

    if (saveProjectDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "应用项目数据已保存！");
        } else {
            db.rollback();
            showErrorMessage("保存失败", "提交事务失败");
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存应用项目数据失败");
    }
}

// ========== 设备详情相关槽函数 ==========
void Board_JiGuang_EditDialog::onSaveDetailClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return;
    }

    if (saveDeviceDetailDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "设备详情数据已保存！");
        } else {
            db.rollback();
            showErrorMessage("保存失败", "提交事务失败");
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存设备详情数据失败");
    }
}

void Board_JiGuang_EditDialog::onSaveButtonClicked()
{
    saveBoardData();
}

void Board_JiGuang_EditDialog::onCancelButtonClicked()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认取消",
                                  "确定要取消编辑吗？所有未保存的更改将丢失。",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        reject();
    }
}

void Board_JiGuang_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index);
}

bool Board_JiGuang_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        db = App_DBBase::getDatabase("Board_JiGuang");
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Board_JiGuang_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Board_JiGuang_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

QString Board_JiGuang_EditDialog::generateNewBoardId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("BJG%1").arg(timestamp);
}

bool Board_JiGuang_EditDialog::validateProjectData()
{
    return true;
}

bool Board_JiGuang_EditDialog::saveProjectData()
{
    return saveProjectDataWithoutTransaction();
}

bool Board_JiGuang_EditDialog::saveDeviceDetailData()
{
    return saveDeviceDetailDataWithoutTransaction();
}
