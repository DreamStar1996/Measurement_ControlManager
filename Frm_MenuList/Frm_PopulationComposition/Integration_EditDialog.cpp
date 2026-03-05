#include "Integration_EditDialog.h"
#include "ui_Integration_EditDialog.h"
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

Integration_EditDialog::Integration_EditDialog(const QString &productId, const QString &productName,
                                             QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Integration_EditDialog),
    productId(productId),
    productName(productName),
    mainModel(mainModel),
    currentRow(row),
    isNewProduct(productId.isEmpty()),
    compositionModel(nullptr),
    projectModel(nullptr)
{
    ui->setupUi(this);

    if (isNewProduct) {
        setWindowTitle("新增便携一体机");
        this->productId = generateNewProductId();
        this->productName = "新产品";
    } else {
        setWindowTitle(QString("编辑产品信息 - %1 (%2)").arg(productName).arg(productId));
    }

    setAttribute(Qt::WA_DeleteOnClose);

    initDatabase();
    initForm();
    initData();

    if (!isNewProduct) {
        loadProductData();
    } else {
        ui->productIdEdit->setText(this->productId);
        ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    }
}

Integration_EditDialog::~Integration_EditDialog()
{
    clearAllModels();
    delete ui;
}

void Integration_EditDialog::clearAllModels()
{
    if (compositionModel) {
        compositionModel->clear();
        delete compositionModel;
        compositionModel = nullptr;
    }
    if (projectModel) {
        projectModel->clear();
        delete projectModel;
        projectModel = nullptr;
    }
}

void Integration_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Composition_Integration");
    if (!db.open()) {
        showErrorMessage("数据库错误", "无法连接数据库: " + db.lastError().text());
    }
}

void Integration_EditDialog::initForm()
{
    resize(1200, 800);

    ui->tabWidget->setTabText(0, "基本信息");
    ui->tabWidget->setTabText(1, "产品组成");
    ui->tabWidget->setTabText(2, "应用项目");
    ui->tabWidget->setTabText(3, "产品详情");

    ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!isNewProduct) {
        ui->productIdEdit->setReadOnly(true);
    }

    // 连接信号槽
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &Integration_EditDialog::onSaveButtonClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &Integration_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &Integration_EditDialog::onTabChanged);
    connect(ui->browseImageButton, &QPushButton::clicked, this, &Integration_EditDialog::onBrowseImageClicked);

    // 产品组成按钮
    connect(ui->addComponentBtn, &QPushButton::clicked, this, &Integration_EditDialog::onAddComponentClicked);
    connect(ui->editComponentBtn, &QPushButton::clicked, this, &Integration_EditDialog::onEditComponentClicked);
    connect(ui->deleteComponentBtn, &QPushButton::clicked, this, &Integration_EditDialog::onDeleteComponentClicked);
    connect(ui->compositionTableView, &QTableView::doubleClicked, this, &Integration_EditDialog::onComponentDoubleClicked);
    connect(ui->saveCompositionBtn, &QPushButton::clicked, this, &Integration_EditDialog::onSaveCompositionClicked);

    // 应用项目按钮
    connect(ui->addProjectBtn, &QPushButton::clicked, this, &Integration_EditDialog::onAddProjectClicked);
    connect(ui->editProjectBtn, &QPushButton::clicked, this, &Integration_EditDialog::onEditProjectClicked);
    connect(ui->deleteProjectBtn, &QPushButton::clicked, this, &Integration_EditDialog::onDeleteProjectClicked);
    connect(ui->projectTableView, &QTableView::doubleClicked, this, &Integration_EditDialog::onProjectDoubleClicked);
    connect(ui->saveProjectBtn, &QPushButton::clicked, this, &Integration_EditDialog::onSaveProjectClicked);

    // 产品详情按钮
    connect(ui->saveDetailBtn, &QPushButton::clicked, this, &Integration_EditDialog::onSaveDetailClicked);
}

void Integration_EditDialog::initData()
{
    setupTableViews();
}

void Integration_EditDialog::setupTableViews()
{
    // 初始化产品组成表格
    compositionModel = new QStandardItemModel(this);
    QStringList compHeaders = {"序号", "组件ID", "组件名称", "型号规格", "数量", "单位", "描述", "供应商", "价格", "组件类型"};
    compositionModel->setHorizontalHeaderLabels(compHeaders);
    ui->compositionTableView->setModel(compositionModel);
    ui->compositionTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->compositionTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->compositionTableView->horizontalHeader()->setStretchLastSection(true);

    // 初始化应用项目表格
    projectModel = new QStandardItemModel(this);
    QStringList projHeaders = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    projectModel->setHorizontalHeaderLabels(projHeaders);
    ui->projectTableView->setModel(projectModel);
    ui->projectTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->projectTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->projectTableView->horizontalHeader()->setStretchLastSection(true);
}

void Integration_EditDialog::loadProductData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 列定义：0-选择, 1-序号, 2-产品ID, 3-一体机名称, 4-产品图片, 5-定制公司,
    // 6-创建时间, 7-一体机型号, 8-产品组成, 9-应用项目, 10-产品详情, 11-产品描述, 12-操作
    if (mainModel && currentRow >= 0 && currentRow < mainModel->rowCount()) {
        ui->productIdEdit->setText(mainModel->item(currentRow, 2)->text());
        ui->productNameEdit->setText(mainModel->item(currentRow, 3)->text());

        QString imagePath = getImagePathFromBin();
        if (!imagePath.isEmpty()) {
            ui->imagePathEdit->setText(imagePath);
        } else {
            QString modelImagePath = mainModel->item(currentRow, 4)->text();
            ui->imagePathEdit->setText(modelImagePath);
        }

        ui->companyEdit->setText(mainModel->item(currentRow, 5)->text());
        ui->createTimeEdit->setText(mainModel->item(currentRow, 6)->text());
        ui->integrationModelEdit->setText(mainModel->item(currentRow, 7)->text());

        QString description = mainModel->item(currentRow, 11)->text();
        ui->descriptionEdit->setPlainText(description);
    }

    loadCompositionData();
    loadProjectData();
    loadProductDetailData();
}

void Integration_EditDialog::loadCompositionData()
{
    if (!checkDatabaseConnection()) return;

    compositionModel->removeRows(0, compositionModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT component_id, component_name, model_spec, quantity, unit, description, supplier, price, component_type "
                          "FROM integration_composition_table WHERE product_id = ? AND status = 1 "
                          "ORDER BY component_id");

    query.prepare(sql);
    query.addBindValue(productId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (compositionModel->rowCount() <= row) {
                compositionModel->insertRow(row);
            }

            compositionModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
            compositionModel->setItem(row, 1, new QStandardItem(query.value("component_id").toString()));
            compositionModel->setItem(row, 2, new QStandardItem(query.value("component_name").toString()));
            compositionModel->setItem(row, 3, new QStandardItem(query.value("model_spec").toString()));
            compositionModel->setItem(row, 4, new QStandardItem(QString::number(query.value("quantity").toInt())));
            compositionModel->setItem(row, 5, new QStandardItem(query.value("unit").toString()));
            compositionModel->setItem(row, 6, new QStandardItem(query.value("description").toString()));
            compositionModel->setItem(row, 7, new QStandardItem(query.value("supplier").toString()));
            compositionModel->setItem(row, 8, new QStandardItem(QString::number(query.value("price").toDouble(), 'f', 2)));
            compositionModel->setItem(row, 9, new QStandardItem(query.value("component_type").toString()));

            row++;
        }
    } else {
        qDebug() << "加载产品组成数据失败:" << query.lastError().text();
    }
}

void Integration_EditDialog::loadProjectData()
{
    if (!checkDatabaseConnection()) return;

    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, customer_name, "
                          "project_location, start_date, end_date, budget, status, remarks "
                          "FROM integration_project_table WHERE product_id = ? "
                          "ORDER BY start_date DESC");

    query.prepare(sql);
    query.addBindValue(productId);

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

void Integration_EditDialog::loadProductDetailData()
{
    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = QString("SELECT hardware_config, software_config, interface_types, protection_level, "
                          "operating_temperature, operating_humidity, power_requirements, weight_dimensions, "
                          "display_spec, touch_type, battery_info, technical_parameters, design_features, "
                          "application_scenarios, maintenance_info, installation_guide, operation_manual "
                          "FROM integration_detail_table WHERE product_id = ?");

    query.prepare(sql);
    query.addBindValue(productId);

    if (query.exec() && query.next()) {
        ui->hardwareConfigEdit->setPlainText(query.value("hardware_config").toString());
        ui->softwareConfigEdit->setPlainText(query.value("software_config").toString());
        ui->interfaceTypesEdit->setText(query.value("interface_types").toString());
        ui->protectionLevelEdit->setText(query.value("protection_level").toString());
        ui->operatingTemperatureEdit->setText(query.value("operating_temperature").toString());
        ui->operatingHumidityEdit->setText(query.value("operating_humidity").toString());
        ui->powerRequirementsEdit->setPlainText(query.value("power_requirements").toString());
        ui->weightDimensionsEdit->setPlainText(query.value("weight_dimensions").toString());
        ui->displaySpecEdit->setPlainText(query.value("display_spec").toString());
        ui->touchTypeEdit->setText(query.value("touch_type").toString());
        ui->batteryInfoEdit->setPlainText(query.value("battery_info").toString());
        ui->technicalParamsEdit->setPlainText(query.value("technical_parameters").toString());
        ui->designFeaturesEdit->setPlainText(query.value("design_features").toString());
        ui->applicationScenariosEdit->setPlainText(query.value("application_scenarios").toString());
        ui->maintenanceInfoEdit->setPlainText(query.value("maintenance_info").toString());
        ui->installationGuideEdit->setPlainText(query.value("installation_guide").toString());
        ui->operationManualEdit->setPlainText(query.value("operation_manual").toString());
    }
}

QString Integration_EditDialog::getImagePathFromBin()
{
    QSqlQuery query(db);
    QString sql = QString("SELECT image_path FROM integration_main_table WHERE product_id = '%1'").arg(productId);

    if (query.exec(sql) && query.next()) {
        QString dbPath = query.value("image_path").toString();
        if (!dbPath.isEmpty()) {
            return dbPath;
        }
    }
    return "";
}

void Integration_EditDialog::saveProductData()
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
            success = saveCompositionDataWithoutTransaction();
        }

        if (success) {
            success = saveProjectDataWithoutTransaction();
        }

        if (success) {
            success = saveProductDetailDataWithoutTransaction();
        }

    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("保存过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("保存成功", "产品信息已保存！");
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

bool Integration_EditDialog::saveMainTableData()
{
    QSqlQuery query(db);
    QString sql;

    if (isNewProduct) {
        sql = "INSERT INTO integration_main_table (product_id, product_name, image_path, company, "
              "create_time, integration_model, description, current_version, status) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, 'V1.0', 1)";
    } else {
        sql = "UPDATE integration_main_table SET product_name = ?, image_path = ?, company = ?, "
              "create_time = ?, integration_model = ?, description = ? "
              "WHERE product_id = ?";
    }

    query.prepare(sql);

    if (isNewProduct) {
        query.addBindValue(ui->productIdEdit->text());
        query.addBindValue(ui->productNameEdit->text());
        query.addBindValue(ui->imagePathEdit->text());
        query.addBindValue(ui->companyEdit->text());
        query.addBindValue(ui->createTimeEdit->text());
        query.addBindValue(ui->integrationModelEdit->text());
        query.addBindValue(ui->descriptionEdit->toPlainText());
    } else {
        query.addBindValue(ui->productNameEdit->text());
        query.addBindValue(ui->imagePathEdit->text());
        query.addBindValue(ui->companyEdit->text());
        query.addBindValue(ui->createTimeEdit->text());
        query.addBindValue(ui->integrationModelEdit->text());
        query.addBindValue(ui->descriptionEdit->toPlainText());
        query.addBindValue(productId);
    }

    if (!query.exec()) {
        showErrorMessage("保存主表失败", query.lastError().text());
        return false;
    }

    return true;
}

bool Integration_EditDialog::saveCompositionDataWithoutTransaction()
{
    // 先删除现有数据
    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM integration_composition_table WHERE product_id = ?");
    deleteQuery.addBindValue(productId);
    if (!deleteQuery.exec()) {
        showErrorMessage("删除组成数据失败", deleteQuery.lastError().text());
        return false;
    }

    // 插入新数据
    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        QSqlQuery insertQuery(db);
        QString sql = "INSERT INTO integration_composition_table "
                      "(product_id, component_id, component_name, model_spec, quantity, unit, description, supplier, price, component_type, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";

        insertQuery.prepare(sql);
        insertQuery.addBindValue(productId);
        insertQuery.addBindValue(compositionModel->item(row, 1) ? compositionModel->item(row, 1)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 2) ? compositionModel->item(row, 2)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 3) ? compositionModel->item(row, 3)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 4) ? compositionModel->item(row, 4)->text().toInt() : 1);
        insertQuery.addBindValue(compositionModel->item(row, 5) ? compositionModel->item(row, 5)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 6) ? compositionModel->item(row, 6)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 7) ? compositionModel->item(row, 7)->text() : "");
        insertQuery.addBindValue(compositionModel->item(row, 8) ? compositionModel->item(row, 8)->text().toDouble() : 0.0);
        insertQuery.addBindValue(compositionModel->item(row, 9) ? compositionModel->item(row, 9)->text() : "");

        if (!insertQuery.exec()) {
            qDebug() << "插入组成数据失败:" << insertQuery.lastError().text();
            return false;
        }
    }

    return true;
}

bool Integration_EditDialog::saveProjectDataWithoutTransaction()
{
    // 先删除现有数据
    QSqlQuery deleteQuery(db);
    deleteQuery.prepare("DELETE FROM integration_project_table WHERE product_id = ?");
    deleteQuery.addBindValue(productId);
    if (!deleteQuery.exec()) {
        showErrorMessage("删除项目数据失败", deleteQuery.lastError().text());
        return false;
    }

    // 插入新数据
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QSqlQuery insertQuery(db);
        QString sql = "INSERT INTO integration_project_table "
                      "(product_id, project_id, project_name, project_code, project_description, customer_name, "
                      "project_location, start_date, end_date, budget, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        insertQuery.prepare(sql);
        insertQuery.addBindValue(productId);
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

bool Integration_EditDialog::saveProductDetailDataWithoutTransaction()
{
    QSqlQuery query(db);

    // 先检查是否存在记录
    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT COUNT(*) FROM integration_detail_table WHERE product_id = ?");
    checkQuery.addBindValue(productId);

    bool exists = false;
    if (checkQuery.exec() && checkQuery.next()) {
        exists = checkQuery.value(0).toInt() > 0;
    }

    QString sql;
    if (exists) {
        sql = "UPDATE integration_detail_table SET hardware_config = ?, software_config = ?, interface_types = ?, "
              "protection_level = ?, operating_temperature = ?, operating_humidity = ?, power_requirements = ?, "
              "weight_dimensions = ?, display_spec = ?, touch_type = ?, battery_info = ?, "
              "technical_parameters = ?, design_features = ?, application_scenarios = ?, "
              "maintenance_info = ?, installation_guide = ?, operation_manual = ? WHERE product_id = ?";
    } else {
        sql = "INSERT INTO integration_detail_table (hardware_config, software_config, interface_types, "
              "protection_level, operating_temperature, operating_humidity, power_requirements, "
              "weight_dimensions, display_spec, touch_type, battery_info, "
              "technical_parameters, design_features, application_scenarios, "
              "maintenance_info, installation_guide, operation_manual, product_id) "
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
    }

    query.prepare(sql);
    query.addBindValue(ui->hardwareConfigEdit->toPlainText());
    query.addBindValue(ui->softwareConfigEdit->toPlainText());
    query.addBindValue(ui->interfaceTypesEdit->text());
    query.addBindValue(ui->protectionLevelEdit->text());
    query.addBindValue(ui->operatingTemperatureEdit->text());
    query.addBindValue(ui->operatingHumidityEdit->text());
    query.addBindValue(ui->powerRequirementsEdit->toPlainText());
    query.addBindValue(ui->weightDimensionsEdit->toPlainText());
    query.addBindValue(ui->displaySpecEdit->toPlainText());
    query.addBindValue(ui->touchTypeEdit->text());
    query.addBindValue(ui->batteryInfoEdit->toPlainText());
    query.addBindValue(ui->technicalParamsEdit->toPlainText());
    query.addBindValue(ui->designFeaturesEdit->toPlainText());
    query.addBindValue(ui->applicationScenariosEdit->toPlainText());
    query.addBindValue(ui->maintenanceInfoEdit->toPlainText());
    query.addBindValue(ui->installationGuideEdit->toPlainText());
    query.addBindValue(ui->operationManualEdit->toPlainText());
    query.addBindValue(productId);

    if (!query.exec()) {
        showErrorMessage("保存详情失败", query.lastError().text());
        return false;
    }

    return true;
}

bool Integration_EditDialog::validateMainData()
{
    if (ui->productNameEdit->text().trimmed().isEmpty()) {
        showErrorMessage("验证失败", "产品名称不能为空！");
        ui->tabWidget->setCurrentIndex(0);
        ui->productNameEdit->setFocus();
        return false;
    }

    return true;
}

void Integration_EditDialog::refreshMainModel()
{
    if (!mainModel) return;

    // 列定义：0-选择, 1-序号, 2-产品ID, 3-一体机名称, 4-产品图片, 5-定制公司,
    // 6-创建时间, 7-一体机型号, 8-产品组成, 9-应用项目, 10-产品详情, 11-产品描述, 12-操作

    if (isNewProduct) {
        int newRow = mainModel->rowCount();
        mainModel->insertRow(newRow);
        mainModel->setItem(newRow, 0, new QStandardItem(QString::fromUtf8("未选中")));
        mainModel->setItem(newRow, 1, new QStandardItem(QString::number(newRow + 1)));
        mainModel->setItem(newRow, 2, new QStandardItem(ui->productIdEdit->text()));
        mainModel->setItem(newRow, 3, new QStandardItem(ui->productNameEdit->text()));
        mainModel->setItem(newRow, 4, new QStandardItem(ui->imagePathEdit->text()));
        mainModel->setItem(newRow, 5, new QStandardItem(ui->companyEdit->text()));
        mainModel->setItem(newRow, 6, new QStandardItem(ui->createTimeEdit->text()));
        mainModel->setItem(newRow, 7, new QStandardItem(ui->integrationModelEdit->text()));
        mainModel->setItem(newRow, 8, new QStandardItem("查看"));
        mainModel->setItem(newRow, 9, new QStandardItem("查看"));
        mainModel->setItem(newRow, 10, new QStandardItem("详细内容"));
        mainModel->setItem(newRow, 11, new QStandardItem(ui->descriptionEdit->toPlainText()));
        mainModel->setItem(newRow, 12, new QStandardItem("编辑"));
    } else if (currentRow >= 0 && currentRow < mainModel->rowCount()) {
        mainModel->item(currentRow, 3)->setText(ui->productNameEdit->text());
        mainModel->item(currentRow, 4)->setText(ui->imagePathEdit->text());
        mainModel->item(currentRow, 5)->setText(ui->companyEdit->text());
        mainModel->item(currentRow, 6)->setText(ui->createTimeEdit->text());
        mainModel->item(currentRow, 7)->setText(ui->integrationModelEdit->text());
        mainModel->item(currentRow, 11)->setText(ui->descriptionEdit->toPlainText());
    }
}

// ========== 产品组成相关槽函数 ==========
void Integration_EditDialog::onAddComponentClicked()
{
    int newRow = compositionModel->rowCount();
    compositionModel->insertRow(newRow);

    QString newComponentId = QString("COMP%1").arg(newRow + 1, 3, 10, QChar('0'));

    compositionModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    compositionModel->setItem(newRow, 1, new QStandardItem(newComponentId));
    compositionModel->setItem(newRow, 2, new QStandardItem("新组件"));
    compositionModel->setItem(newRow, 3, new QStandardItem(""));
    compositionModel->setItem(newRow, 4, new QStandardItem("1"));
    compositionModel->setItem(newRow, 5, new QStandardItem("个"));
    compositionModel->setItem(newRow, 6, new QStandardItem(""));
    compositionModel->setItem(newRow, 7, new QStandardItem(""));
    compositionModel->setItem(newRow, 8, new QStandardItem("0.00"));
    compositionModel->setItem(newRow, 9, new QStandardItem(""));

    ui->compositionTableView->selectRow(newRow);
    ui->compositionTableView->edit(compositionModel->index(newRow, 2));
}

void Integration_EditDialog::onEditComponentClicked()
{
    QModelIndex index = ui->compositionTableView->currentIndex();
    if (index.isValid()) {
        ui->compositionTableView->edit(index);
    } else {
        showInfoMessage("编辑组件", "请先选择一个组件！");
    }
}

void Integration_EditDialog::onDeleteComponentClicked()
{
    QModelIndex index = ui->compositionTableView->currentIndex();
    if (index.isValid()) {
        int row = index.row();
        QString componentName = compositionModel->item(row, 2) ? compositionModel->item(row, 2)->text() : "未知组件";

        QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                                  QString("确定要删除组件 '%1' 吗？").arg(componentName),
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            compositionModel->removeRow(row);

            // 更新序号
            for (int i = 0; i < compositionModel->rowCount(); ++i) {
                if (compositionModel->item(i, 0)) {
                    compositionModel->item(i, 0)->setText(QString::number(i + 1));
                }
            }
        }
    } else {
        showInfoMessage("删除组件", "请先选择一个组件！");
    }
}

void Integration_EditDialog::onComponentDoubleClicked(const QModelIndex &index)
{
    ui->compositionTableView->edit(index);
}

void Integration_EditDialog::onSaveCompositionClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return;
    }

    if (saveCompositionDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "产品组成数据已保存！");
        } else {
            db.rollback();
            showErrorMessage("保存失败", "提交事务失败");
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存产品组成数据失败");
    }
}

// ========== 应用项目相关槽函数 ==========
void Integration_EditDialog::onAddProjectClicked()
{
    int newRow = projectModel->rowCount();
    projectModel->insertRow(newRow);

    QString newProjectId = QString("PROJ%1").arg(newRow + 1, 3, 10, QChar('0'));

    projectModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    projectModel->setItem(newRow, 1, new QStandardItem(newProjectId));
    projectModel->setItem(newRow, 2, new QStandardItem("新项目"));
    projectModel->setItem(newRow, 3, new QStandardItem(""));
    projectModel->setItem(newRow, 4, new QStandardItem(""));
    projectModel->setItem(newRow, 5, new QStandardItem(""));
    projectModel->setItem(newRow, 6, new QStandardItem(""));
    projectModel->setItem(newRow, 7, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    projectModel->setItem(newRow, 8, new QStandardItem(""));
    projectModel->setItem(newRow, 9, new QStandardItem("0.00"));
    projectModel->setItem(newRow, 10, new QStandardItem("进行中"));
    projectModel->setItem(newRow, 11, new QStandardItem(""));

    ui->projectTableView->selectRow(newRow);
    ui->projectTableView->edit(projectModel->index(newRow, 2));
}

void Integration_EditDialog::onEditProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        ui->projectTableView->edit(index);
    } else {
        showInfoMessage("编辑项目", "请先选择一个项目！");
    }
}

void Integration_EditDialog::onDeleteProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        int row = index.row();
        QString projectName = projectModel->item(row, 2) ? projectModel->item(row, 2)->text() : "未知项目";

        QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                                  QString("确定要删除项目 '%1' 吗？").arg(projectName),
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

void Integration_EditDialog::onProjectDoubleClicked(const QModelIndex &index)
{
    ui->projectTableView->edit(index);
}

void Integration_EditDialog::onSaveProjectClicked()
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

// ========== 产品详情相关槽函数 ==========
void Integration_EditDialog::onSaveDetailClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务");
        return;
    }

    if (saveProductDetailDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "产品详情数据已保存！");
        } else {
            db.rollback();
            showErrorMessage("保存失败", "提交事务失败");
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存产品详情数据失败");
    }
}

void Integration_EditDialog::onSaveButtonClicked()
{
    saveProductData();
}

void Integration_EditDialog::onCancelButtonClicked()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认取消",
                                  "确定要取消编辑吗？所有未保存的更改将丢失。",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        reject();
    }
}

void Integration_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index);
}

void Integration_EditDialog::onBrowseImageClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择产品图片",
                                                    QApplication::applicationDirPath(),
                                                    "图片文件 (*.jpg *.jpeg *.png *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        QString relativePath = convertToRelativeImagePath(fileName);
        ui->imagePathEdit->setText(relativePath);
    }
}

QString Integration_EditDialog::convertToRelativeImagePath(const QString &fullPath)
{
    QString appDir = QApplication::applicationDirPath();

    if (fullPath.startsWith(appDir)) {
        QString relativePath = fullPath.mid(appDir.length());
        relativePath = relativePath.replace('\\', '/');

        if (!relativePath.startsWith("/images")) {
            int imagesIndex = relativePath.indexOf("/images");
            if (imagesIndex != -1) {
                relativePath = relativePath.mid(imagesIndex);
            } else {
                return fullPath;
            }
        }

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

QString Integration_EditDialog::copyImageToAppDirectory(const QString &sourcePath)
{
    QFileInfo fileInfo(sourcePath);
    QString fileName = fileInfo.fileName();

    QString imagesDir = QApplication::applicationDirPath() + "/images/Composition_Integration";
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
        QString relativePath = "/images/Composition_Integration/" + QFileInfo(destinationPath).fileName();
        return relativePath;
    } else {
        showErrorMessage("复制失败", "无法复制图片到目标目录: " + destinationPath);
        return "";
    }
}

bool Integration_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        db = App_DBBase::getDatabase("Composition_Integration");
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Integration_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Integration_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

QString Integration_EditDialog::generateNewProductId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("ITG%1").arg(timestamp);
}

bool Integration_EditDialog::isComponentIdExists(const QString &componentId)
{
    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        if (compositionModel->item(row, 1) && compositionModel->item(row, 1)->text() == componentId) {
            return true;
        }
    }
    return false;
}

bool Integration_EditDialog::validateCompositionData()
{
    return true;
}

bool Integration_EditDialog::validateProjectData()
{
    return true;
}

bool Integration_EditDialog::saveCompositionData()
{
    return saveCompositionDataWithoutTransaction();
}

bool Integration_EditDialog::saveProjectData()
{
    return saveProjectDataWithoutTransaction();
}

bool Integration_EditDialog::saveProductDetailData()
{
    return saveProductDetailDataWithoutTransaction();
}
