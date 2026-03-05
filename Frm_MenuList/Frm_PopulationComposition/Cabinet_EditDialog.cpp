#include "Cabinet_EditDialog.h"
#include "ui_Cabinet_EditDialog.h"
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

Cabinet_EditDialog::Cabinet_EditDialog(const QString &productId, const QString &productName,
                                       QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Cabinet_EditDialog),
    productId(productId),
    productName(productName),
    mainModel(mainModel),
    currentRow(row),
    isNewProduct(productId.isEmpty()),
    compositionModel(nullptr),
    projectModel(nullptr),
    changeRecordModel(nullptr)
{
    ui->setupUi(this);

    if (isNewProduct) {
        setWindowTitle("新增产品信息");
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

Cabinet_EditDialog::~Cabinet_EditDialog()
{
    clearAllModels();
    delete ui;
}

void Cabinet_EditDialog::clearAllModels()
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
    if (changeRecordModel) {
        changeRecordModel->clear();
        delete changeRecordModel;
        changeRecordModel = nullptr;
    }
}

void Cabinet_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Composition_Cabinet");
    if (!db.open()) {
        showErrorMessage("数据库错误", "无法连接数据库: " + db.lastError().text());
    }
}

void Cabinet_EditDialog::initForm()
{
    resize(1200, 800);

    ui->tabWidget->setTabText(0, "基本信息");
    ui->tabWidget->setTabText(1, "产品组成");
    ui->tabWidget->setTabText(2, "应用项目");
    ui->tabWidget->setTabText(3, "产品详情");
    ui->tabWidget->setTabText(4, "更改记录");

    ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!isNewProduct) {
        ui->productIdEdit->setReadOnly(true);
    }

    // 连接信号槽
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &Cabinet_EditDialog::onSaveButtonClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &Cabinet_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &Cabinet_EditDialog::onTabChanged);
    connect(ui->browseImageButton, &QPushButton::clicked, this, &Cabinet_EditDialog::onBrowseImageClicked);

    // 产品组成按钮
    connect(ui->addComponentBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onAddComponentClicked);
    connect(ui->editComponentBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onEditComponentClicked);
    connect(ui->deleteComponentBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onDeleteComponentClicked);
    connect(ui->compositionTableView, &QTableView::doubleClicked, this, &Cabinet_EditDialog::onComponentDoubleClicked);
    connect(ui->saveCompositionBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onSaveCompositionClicked);

    // 应用项目按钮
    connect(ui->addProjectBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onAddProjectClicked);
    connect(ui->editProjectBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onEditProjectClicked);
    connect(ui->deleteProjectBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onDeleteProjectClicked);
    connect(ui->projectTableView, &QTableView::doubleClicked, this, &Cabinet_EditDialog::onProjectDoubleClicked);
    connect(ui->saveProjectBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onSaveProjectClicked);

    // 更改记录按钮
    connect(ui->addChangeRecordBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onAddChangeRecordClicked);
    connect(ui->editChangeRecordBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onEditChangeRecordClicked);
    connect(ui->deleteChangeRecordBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onDeleteChangeRecordClicked);
    connect(ui->changeRecordTableView, &QTableView::doubleClicked, this, &Cabinet_EditDialog::onChangeRecordDoubleClicked);
    connect(ui->saveChangeRecordBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onSaveChangeRecordClicked);

    // 产品详情按钮
    connect(ui->saveDetailBtn, &QPushButton::clicked, this, &Cabinet_EditDialog::onSaveDetailClicked);
}

void Cabinet_EditDialog::initData()
{
    setupTableViews();
}

void Cabinet_EditDialog::setupTableViews()
{
    // 初始化产品组成表格
    compositionModel = new QStandardItemModel(this);
    QStringList compHeaders = {"序号", "组件ID", "组件名称", "型号规格", "数量", "单位", "描述", "供应商", "价格"};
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

    // 初始化更改记录表格
    changeRecordModel = new QStandardItemModel(this);
    QStringList changeHeaders = {"序号", "版本号", "更改日期", "更改内容", "更改人", "更改类型", "备注"};
    changeRecordModel->setHorizontalHeaderLabels(changeHeaders);
    ui->changeRecordTableView->setModel(changeRecordModel);
    ui->changeRecordTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->changeRecordTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->changeRecordTableView->horizontalHeader()->setStretchLastSection(true);
}

void Cabinet_EditDialog::loadProductData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (mainModel && currentRow >= 0 && currentRow < mainModel->rowCount()) {
        ui->productIdEdit->setText(mainModel->item(currentRow, 2)->text());
        ui->productNameEdit->setText(mainModel->item(currentRow, 3)->text());
        ui->authorEdit->setText(mainModel->item(currentRow, 4)->text());

        QString imagePath = getImagePathFromBin();
        if (!imagePath.isEmpty()) {
            ui->imagePathEdit->setText(imagePath);
        } else {
            QString modelImagePath = mainModel->item(currentRow, 5)->text();
            ui->imagePathEdit->setText(modelImagePath);
        }

        ui->companyEdit->setText(mainModel->item(currentRow, 6)->text());
        ui->createTimeEdit->setText(mainModel->item(currentRow, 7)->text());
        ui->cabinetTypeEdit->setText(mainModel->item(currentRow, 8)->text());

        QString description = mainModel->item(currentRow, 12)->text();
        ui->descriptionEdit->setPlainText(description);
    }

    loadCompositionData();
    loadProjectData();
    loadChangeRecordData();
    loadProductDetailData();
}

void Cabinet_EditDialog::loadCompositionData()
{
    if (!checkDatabaseConnection()) return;

    compositionModel->removeRows(0, compositionModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT component_id, component_name, model_spec, quantity, unit, description, supplier, price "
                          "FROM cabinet_composition_table WHERE product_id = ? AND status = 1 "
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

            for (int col = 1; col <= 8; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 1: item->setText(query.value("component_id").toString()); break;
                    case 2: item->setText(query.value("component_name").toString()); break;
                    case 3: item->setText(query.value("model_spec").toString()); break;
                    case 4: item->setText(query.value("quantity").toString()); break;
                    case 5: item->setText(query.value("unit").toString()); break;
                    case 6: item->setText(query.value("description").toString()); break;
                    case 7: item->setText(query.value("supplier").toString()); break;
                    case 8: item->setText(query.value("price").toString()); break;
                }
                compositionModel->setItem(row, col, item);
            }
            row++;
        }
    } else {
        showErrorMessage("数据库错误", "加载产品组成数据失败: " + query.lastError().text());
    }

    ui->compositionTableView->resizeColumnsToContents();
}

void Cabinet_EditDialog::loadProjectData()
{
    if (!checkDatabaseConnection()) return;

    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, customer_name, "
                          "project_location, start_date, end_date, budget, status, remarks "
                          "FROM cabinet_project_table WHERE product_id = ? "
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

            for (int col = 1; col <= 11; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 1: item->setText(query.value("project_id").toString()); break;
                    case 2: item->setText(query.value("project_name").toString()); break;
                    case 3: item->setText(query.value("project_code").toString()); break;
                    case 4: item->setText(query.value("project_description").toString()); break;
                    case 5: item->setText(query.value("customer_name").toString()); break;
                    case 6: item->setText(query.value("project_location").toString()); break;
                    case 7: item->setText(query.value("start_date").toString()); break;
                    case 8: item->setText(query.value("end_date").toString()); break;
                    case 9: item->setText(query.value("budget").toString()); break;
                    case 10: item->setText(query.value("status").toString()); break;
                    case 11: item->setText(query.value("remarks").toString()); break;
                }
                projectModel->setItem(row, col, item);
            }
            row++;
        }
    } else {
        showErrorMessage("数据库错误", "加载应用项目数据失败: " + query.lastError().text());
    }

    ui->projectTableView->resizeColumnsToContents();
}

void Cabinet_EditDialog::loadChangeRecordData()
{
    if (!checkDatabaseConnection()) return;

    changeRecordModel->removeRows(0, changeRecordModel->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT version, change_date, change_content, change_author, change_type, remarks "
                          "FROM cabinet_change_record_table WHERE product_id = ? "
                          "ORDER BY change_date DESC");

    query.prepare(sql);
    query.addBindValue(productId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (changeRecordModel->rowCount() <= row) {
                changeRecordModel->insertRow(row);
            }

            changeRecordModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));

            for (int col = 1; col <= 6; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 1: item->setText(query.value("version").toString()); break;
                    case 2: item->setText(query.value("change_date").toString()); break;
                    case 3: item->setText(query.value("change_content").toString()); break;
                    case 4: item->setText(query.value("change_author").toString()); break;
                    case 5: item->setText(query.value("change_type").toString()); break;
                    case 6: item->setText(query.value("remarks").toString()); break;
                }
                changeRecordModel->setItem(row, col, item);
            }
            row++;
        }
    } else {
        showErrorMessage("数据库错误", "加载更改记录数据失败: " + query.lastError().text());
    }

    ui->changeRecordTableView->resizeColumnsToContents();
}

void Cabinet_EditDialog::loadProductDetailData()
{
    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = QString("SELECT technical_parameters, design_features, application_scenarios, "
                          "maintenance_info, safety_requirements, installation_guide, operation_manual "
                          "FROM cabinet_detail_table WHERE product_id = ?");

    query.prepare(sql);
    query.addBindValue(productId);

    if (query.exec() && query.next()) {
        ui->technicalParamsEdit->setPlainText(query.value("technical_parameters").toString());
        ui->designFeaturesEdit->setPlainText(query.value("design_features").toString());
        ui->applicationScenariosEdit->setPlainText(query.value("application_scenarios").toString());
        ui->maintenanceInfoEdit->setPlainText(query.value("maintenance_info").toString());
        ui->safetyRequirementsEdit->setPlainText(query.value("safety_requirements").toString());
        ui->installationGuideEdit->setPlainText(query.value("installation_guide").toString());
        ui->operationManualEdit->setPlainText(query.value("operation_manual").toString());
    }
}

QString Cabinet_EditDialog::getImagePathFromBin()
{
    QString binPath = QApplication::applicationDirPath() + "/bin";
    QDir binDir(binPath);

    if (!binDir.exists()) {
        return "";
    }

    QStringList imageFilters;
    imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

    QStringList files = binDir.entryList(imageFilters, QDir::Files);
    for (const QString &file : files) {
        if (file.contains(productId, Qt::CaseInsensitive)) {
            return binDir.absoluteFilePath(file);
        }
    }

    for (const QString &file : files) {
        QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
        if (fileNameWithoutExt.contains(productName, Qt::CaseInsensitive)) {
            return binDir.absoluteFilePath(file);
        }
    }

    if (!files.isEmpty()) {
        return binDir.absoluteFilePath(files.first());
    }

    return "";
}

bool Cabinet_EditDialog::validateMainData()
{
    QString productId = ui->productIdEdit->text().trimmed();
    QString productName = ui->productNameEdit->text().trimmed();
    QString author = ui->authorEdit->text().trimmed();

    if (productId.isEmpty()) {
        showErrorMessage("验证失败", "产品ID不能为空！");
        ui->productIdEdit->setFocus();
        return false;
    }

    if (!productId.startsWith("PID") || productId.length() < 4) {
        showErrorMessage("验证失败", "产品ID格式不正确，应以PID开头！");
        ui->productIdEdit->setFocus();
        return false;
    }

    if (productName.isEmpty()) {
        showErrorMessage("验证失败", "产品名称不能为空！");
        ui->productNameEdit->setFocus();
        return false;
    }

    if (author.isEmpty()) {
        showErrorMessage("验证失败", "作者不能为空！");
        ui->authorEdit->setFocus();
        return false;
    }

    return true;
}

void Cabinet_EditDialog::saveProductData()
{
    if (!validateMainData()) {
        return;
    }

    if (!checkDatabaseConnection()) {
        return;
    }

    // 开始事务
    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    bool success = true;
    QString errorMsg;

    try {
        // 保存主表数据
        if (!saveMainTableData()) {
            success = false;
            errorMsg = "保存主表数据失败";
        }

        // 保存产品组成数据 - 移除内部事务管理
        if (success && !saveCompositionDataWithoutTransaction()) {
            success = false;
            errorMsg = "保存产品组成数据失败";
        }

        // 保存应用项目数据 - 移除内部事务管理
        if (success && !saveProjectDataWithoutTransaction()) {
            success = false;
            errorMsg = "保存应用项目数据失败";
        }

        // 保存更改记录数据 - 移除内部事务管理
        if (success && !saveChangeRecordDataWithoutTransaction()) {
            success = false;
            errorMsg = "保存更改记录数据失败";
        }

        // 保存产品详情数据 - 移除内部事务管理
        if (success && !saveProductDetailDataWithoutTransaction()) {
            success = false;
            errorMsg = "保存产品详情数据失败";
        }

    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("保存过程中发生异常: %1").arg(e.what());
    }

    // 提交或回滚事务
    if (success) {
        if (db.commit()) {
            refreshMainModel();
            showInfoMessage("保存成功", "产品信息已成功保存！");
            accept();
        } else {
            errorMsg = "提交事务失败: " + db.lastError().text();
            db.rollback();
            showErrorMessage("保存失败", errorMsg);
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", errorMsg);
    }
}

// 无事务版本的产品组成保存
bool Cabinet_EditDialog::saveCompositionDataWithoutTransaction()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 首先获取当前有效的组件ID列表
    QSet<QString> existingComponentIds;
    QString selectSql = "SELECT component_id FROM cabinet_composition_table WHERE product_id = ? AND status = 1";
    query.prepare(selectSql);
    query.addBindValue(productId);

    if (query.exec()) {
        while (query.next()) {
            existingComponentIds.insert(query.value("component_id").toString());
        }
    }

    // 检查模型中是否有重复的component_id
    QSet<QString> modelComponentIds;
    QList<QString> duplicateComponentIds;

    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        QStandardItem *componentIdItem = compositionModel->item(row, 1);
        if (!componentIdItem) continue;

        QString componentId = componentIdItem->text().trimmed();
        if (componentId.isEmpty()) continue;

        if (modelComponentIds.contains(componentId)) {
            duplicateComponentIds.append(componentId);
        } else {
            modelComponentIds.insert(componentId);
        }
    }

    // 如果有重复的component_id，提示用户
    if (!duplicateComponentIds.isEmpty()) {
        showErrorMessage("数据验证失败",
                        QString("发现重复的组件ID: %1\n请确保每个组件的ID都是唯一的。")
                        .arg(duplicateComponentIds.join(", ")));
        return false;
    }

    // 标记不再存在的组件为删除状态
    for (const QString &oldComponentId : existingComponentIds) {
        if (!modelComponentIds.contains(oldComponentId)) {
            QString markDeleteSql = "UPDATE cabinet_composition_table SET status = 0, updated_at = CURRENT_TIMESTAMP WHERE product_id = ? AND component_id = ?";
            query.prepare(markDeleteSql);
            query.addBindValue(productId);
            query.addBindValue(oldComponentId);

            if (!query.exec()) {
                showErrorMessage("数据库错误",
                                QString("标记删除组件失败 (组件ID: %1): %2")
                                .arg(oldComponentId).arg(query.lastError().text()));
                return false;
            }
        }
    }

    // 插入或更新组件数据
    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        QStandardItem *componentIdItem = compositionModel->item(row, 1);
        QStandardItem *componentNameItem = compositionModel->item(row, 2);

        if (!componentIdItem || !componentNameItem) continue;

        QString componentId = componentIdItem->text().trimmed();
        QString componentName = componentNameItem->text().trimmed();

        // 跳过空行
        if (componentId.isEmpty() || componentName.isEmpty()) continue;

        // 检查组件是否已存在
        bool componentExists = existingComponentIds.contains(componentId);

        if (componentExists) {
            // 更新现有记录
            QString updateSql = "UPDATE cabinet_composition_table SET "
                                "component_name = ?, model_spec = ?, quantity = ?, unit = ?, "
                                "description = ?, supplier = ?, price = ?, status = 1, "
                                "updated_at = CURRENT_TIMESTAMP "
                                "WHERE product_id = ? AND component_id = ?";

            query.prepare(updateSql);
            query.addBindValue(componentName);
            query.addBindValue(compositionModel->item(row, 3) ? compositionModel->item(row, 3)->text() : "");
            query.addBindValue(compositionModel->item(row, 4) ? compositionModel->item(row, 4)->text().toInt() : 1);
            query.addBindValue(compositionModel->item(row, 5) ? compositionModel->item(row, 5)->text() : "");
            query.addBindValue(compositionModel->item(row, 6) ? compositionModel->item(row, 6)->text() : "");
            query.addBindValue(compositionModel->item(row, 7) ? compositionModel->item(row, 7)->text() : "");
            query.addBindValue(compositionModel->item(row, 8) ? compositionModel->item(row, 8)->text().toDouble() : 0.0);
            query.addBindValue(productId);
            query.addBindValue(componentId);
        } else {
            // 插入新记录
            QString insertSql = "INSERT INTO cabinet_composition_table (product_id, component_id, component_name, "
                                "model_spec, quantity, unit, description, supplier, price, status) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";

            query.prepare(insertSql);
            query.addBindValue(productId);
            query.addBindValue(componentId);
            query.addBindValue(componentName);
            query.addBindValue(compositionModel->item(row, 3) ? compositionModel->item(row, 3)->text() : "");
            query.addBindValue(compositionModel->item(row, 4) ? compositionModel->item(row, 4)->text().toInt() : 1);
            query.addBindValue(compositionModel->item(row, 5) ? compositionModel->item(row, 5)->text() : "");
            query.addBindValue(compositionModel->item(row, 6) ? compositionModel->item(row, 6)->text() : "");
            query.addBindValue(compositionModel->item(row, 7) ? compositionModel->item(row, 7)->text() : "");
            query.addBindValue(compositionModel->item(row, 8) ? compositionModel->item(row, 8)->text().toDouble() : 0.0);
        }

        if (!query.exec()) {
            // 检查是否是唯一约束错误
            if (query.lastError().text().contains("UNIQUE constraint failed")) {
                showErrorMessage("保存失败",
                                QString("组件ID '%1' 已存在，请使用唯一的组件ID。")
                                .arg(componentId));
            } else {
                showErrorMessage("保存失败",
                                QString("保存组件 '%1' 失败: %2")
                                .arg(componentName).arg(query.lastError().text()));
            }
            return false;
        }
    }

    return true;
}

// 无事务版本的应用项目保存
bool Cabinet_EditDialog::saveProjectDataWithoutTransaction()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 首先验证数据
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QStandardItem *projectIdItem = projectModel->item(row, 1);
        QStandardItem *projectNameItem = projectModel->item(row, 2);

        if (!projectIdItem || !projectNameItem) continue;

        QString projectId = projectIdItem->text().trimmed();
        QString projectName = projectNameItem->text().trimmed();

        // 跳过空行
        if (projectId.isEmpty() || projectName.isEmpty()) {
            continue;
        }
    }

    // 保存数据
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QStandardItem *projectIdItem = projectModel->item(row, 1);
        QStandardItem *projectNameItem = projectModel->item(row, 2);

        if (!projectIdItem || !projectNameItem) continue;

        QString projectId = projectIdItem->text().trimmed();
        QString projectName = projectNameItem->text().trimmed();

        // 跳过空行
        if (projectId.isEmpty() || projectName.isEmpty()) {
            continue;
        }

        // 检查项目是否存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_project_table WHERE product_id = ? AND project_id = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查项目失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool projectExists = query.value(0).toInt() > 0;

        QString sql;
        if (projectExists) {
            // 更新现有项目
            sql = "UPDATE cabinet_project_table SET "
                  "project_name = ?, project_code = ?, project_description = ?, customer_name = ?, "
                  "project_location = ?, start_date = ?, end_date = ?, budget = ?, status = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ? AND project_id = ?";
        } else {
            // 插入新项目
            sql = "INSERT INTO cabinet_project_table (product_id, project_id, project_name, "
                  "project_code, project_description, customer_name, project_location, "
                  "start_date, end_date, budget, status, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        // 绑定参数 - 确保所有参数都有值
        if (projectExists) {
            // 更新操作的参数顺序
            query.addBindValue(projectName);
            query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text().trimmed() : "");

            // 处理预算字段 - 确保是数字
            QString budgetStr = projectModel->item(row, 9) ? projectModel->item(row, 9)->text().trimmed() : "0";
            bool ok;
            double budget = budgetStr.toDouble(&ok);
            if (!ok) budget = 0.0;
            query.addBindValue(budget);

            query.addBindValue(projectModel->item(row, 10) ? projectModel->item(row, 10)->text().trimmed() : "进行中");
            query.addBindValue(projectModel->item(row, 11) ? projectModel->item(row, 11)->text().trimmed() : "");
            query.addBindValue(productId);
            query.addBindValue(projectId);
        } else {
            // 插入操作的参数顺序
            query.addBindValue(productId);
            query.addBindValue(projectId);
            query.addBindValue(projectName);
            query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text().trimmed() : "");

            // 处理预算字段
            QString budgetStr = projectModel->item(row, 9) ? projectModel->item(row, 9)->text().trimmed() : "0";
            bool ok;
            double budget = budgetStr.toDouble(&ok);
            if (!ok) budget = 0.0;
            query.addBindValue(budget);

            query.addBindValue(projectModel->item(row, 10) ? projectModel->item(row, 10)->text().trimmed() : "进行中");
            query.addBindValue(projectModel->item(row, 11) ? projectModel->item(row, 11)->text().trimmed() : "");
        }

        if (!query.exec()) {
            showErrorMessage("数据库错误",
                            QString("保存项目 '%1' 失败: %2").arg(projectName).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

// 无事务版本的更改记录保存
bool Cabinet_EditDialog::saveChangeRecordDataWithoutTransaction()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 首先验证数据
    for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
        QStandardItem *versionItem = changeRecordModel->item(row, 1);
        if (!versionItem) continue;

        QString version = versionItem->text().trimmed();
        if (version.isEmpty()) continue;

        // 验证必要字段
        QString changeAuthor = getChangeAuthor(row);
        if (changeAuthor.isEmpty()) {
            showErrorMessage("数据验证失败",
                            QString("第%1行的更改人不能为空").arg(row + 1));
            return false;
        }

        QString changeContent = changeRecordModel->item(row, 3) ?
                               changeRecordModel->item(row, 3)->text().trimmed() : "";
        if (changeContent.isEmpty()) {
            showErrorMessage("数据验证失败",
                            QString("第%1行的更改内容不能为空").arg(row + 1));
            return false;
        }
    }

    // 保存数据
    for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
        QStandardItem *versionItem = changeRecordModel->item(row, 1);
        if (!versionItem) continue;

        QString version = versionItem->text().trimmed();
        if (version.isEmpty()) continue;

        // 获取经过验证的字段值
        QString changeAuthor = getChangeAuthor(row);
        QString changeDate = getChangeDate(row);
        QString changeContent = getChangeContent(row);
        QString changeType = getChangeType(row);

        // 检查记录是否存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_change_record_table WHERE product_id = ? AND version = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查更改记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool recordExists = query.value(0).toInt() > 0;

        QString sql;
        if (recordExists) {
            // 更新现有记录
            sql = "UPDATE cabinet_change_record_table SET "
                  "change_date = ?, change_content = ?, change_author = ?, change_type = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ? AND version = ?";
        } else {
            // 插入新记录
            sql = "INSERT INTO cabinet_change_record_table (product_id, version, change_date, "
                  "change_content, change_author, change_type, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        if (recordExists) {
            // 更新操作的参数顺序
            query.addBindValue(changeDate);
            query.addBindValue(changeContent);
            query.addBindValue(changeAuthor);
            query.addBindValue(changeType);
            query.addBindValue(changeRecordModel->item(row, 6) ? changeRecordModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(productId);
            query.addBindValue(version);
        } else {
            // 插入操作的参数顺序
            query.addBindValue(productId);
            query.addBindValue(version);
            query.addBindValue(changeDate);
            query.addBindValue(changeContent);
            query.addBindValue(changeAuthor);
            query.addBindValue(changeType);
            query.addBindValue(changeRecordModel->item(row, 6) ? changeRecordModel->item(row, 6)->text().trimmed() : "");
        }

        if (!query.exec()) {
            showErrorMessage("数据库错误",
                            QString("保存更改记录 '%1' 失败: %2").arg(version).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

// 新增辅助方法 - 获取更改人（确保不为空）
QString Cabinet_EditDialog::getChangeAuthor(int row)
{
    QString changeAuthor = "";

    // 首先尝试从第4列获取
    if (changeRecordModel->item(row, 4) && !changeRecordModel->item(row, 4)->text().trimmed().isEmpty()) {
        changeAuthor = changeRecordModel->item(row, 4)->text().trimmed();
    }
    // 如果第4列为空，尝试使用产品作者
    else if (!ui->authorEdit->text().trimmed().isEmpty()) {
        changeAuthor = ui->authorEdit->text().trimmed();
    }
    // 如果都为空，使用默认值
    else {
        changeAuthor = "系统管理员";
    }

    return changeAuthor;
}

// 新增辅助方法 - 获取更改日期（确保不为空）
QString Cabinet_EditDialog::getChangeDate(int row)
{
    QString changeDate = "";

    // 首先尝试从第2列获取
    if (changeRecordModel->item(row, 2) && !changeRecordModel->item(row, 2)->text().trimmed().isEmpty()) {
        changeDate = changeRecordModel->item(row, 2)->text().trimmed();
    }
    // 如果第2列为空，使用当前日期
    else {
        changeDate = QDate::currentDate().toString("yyyy-MM-dd");
    }

    return changeDate;
}

// 新增辅助方法 - 获取更改内容（确保不为空）
QString Cabinet_EditDialog::getChangeContent(int row)
{
    QString changeContent = "";

    // 首先尝试从第3列获取
    if (changeRecordModel->item(row, 3) && !changeRecordModel->item(row, 3)->text().trimmed().isEmpty()) {
        changeContent = changeRecordModel->item(row, 3)->text().trimmed();
    }
    // 如果第3列为空，使用默认内容
    else {
        changeContent = "无详细描述";
    }

    return changeContent;
}

// 新增辅助方法 - 获取更改类型（确保不为空）
QString Cabinet_EditDialog::getChangeType(int row)
{
    QString changeType = "";

    // 首先尝试从第5列获取
    if (changeRecordModel->item(row, 5) && !changeRecordModel->item(row, 5)->text().trimmed().isEmpty()) {
        changeType = changeRecordModel->item(row, 5)->text().trimmed();
    }
    // 如果第5列为空，使用默认类型
    else {
        changeType = "设计变更";
    }

    return changeType;
}

// 无事务版本的产品详情保存
bool Cabinet_EditDialog::saveProductDetailDataWithoutTransaction()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    QString sql = "INSERT OR REPLACE INTO cabinet_detail_table "
                  "(product_id, technical_parameters, design_features, "
                  "application_scenarios, maintenance_info, safety_requirements, "
                  "installation_guide, operation_manual, updated_at) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP)";

    query.prepare(sql);
    query.addBindValue(productId);
    query.addBindValue(ui->technicalParamsEdit->toPlainText());
    query.addBindValue(ui->designFeaturesEdit->toPlainText());
    query.addBindValue(ui->applicationScenariosEdit->toPlainText());
    query.addBindValue(ui->maintenanceInfoEdit->toPlainText());
    query.addBindValue(ui->safetyRequirementsEdit->toPlainText());
    query.addBindValue(ui->installationGuideEdit->toPlainText());
    query.addBindValue(ui->operationManualEdit->toPlainText());

    if (!query.exec()) {
        showErrorMessage("数据库错误", "保存产品详情失败: " + query.lastError().text());
        return false;
    }

    return true;
}

bool Cabinet_EditDialog::saveMainTableData()
{
    QSqlQuery query(db);
    QString currentProductId = ui->productIdEdit->text().trimmed();

    QString checkSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ?";
    query.prepare(checkSql);
    query.addBindValue(currentProductId);

    if (!query.exec()) {
        showErrorMessage("数据库错误", "检查记录失败: " + query.lastError().text());
        return false;
    }

    query.next();
    bool recordExists = query.value(0).toInt() > 0;

    if (recordExists) {
        QString updateSql = "UPDATE cabinet_main_table SET "
                            "product_name = ?, author = ?, image_path = ?, company = ?, "
                            "cabinet_type = ?, description = ?, updated_at = CURRENT_TIMESTAMP "
                            "WHERE product_id = ?";

        query.prepare(updateSql);
        query.addBindValue(ui->productNameEdit->text().trimmed());
        query.addBindValue(ui->authorEdit->text().trimmed());
        query.addBindValue(ui->imagePathEdit->text().trimmed());
        query.addBindValue(ui->companyEdit->text().trimmed());
        query.addBindValue(ui->cabinetTypeEdit->text().trimmed());
        query.addBindValue(ui->descriptionEdit->toPlainText().trimmed());
        query.addBindValue(currentProductId);
    } else {
        QString insertSql = "INSERT INTO cabinet_main_table (product_id, product_name, author, image_path, "
                            "company, cabinet_type, description, create_time) "
                            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";

        query.prepare(insertSql);
        query.addBindValue(currentProductId);
        query.addBindValue(ui->productNameEdit->text().trimmed());
        query.addBindValue(ui->authorEdit->text().trimmed());
        query.addBindValue(ui->imagePathEdit->text().trimmed());
        query.addBindValue(ui->companyEdit->text().trimmed());
        query.addBindValue(ui->cabinetTypeEdit->text().trimmed());
        query.addBindValue(ui->descriptionEdit->toPlainText().trimmed());
        query.addBindValue(ui->createTimeEdit->text());
    }

    if (!query.exec()) {
        showErrorMessage("数据库错误", "保存主表数据失败: " + query.lastError().text());
        return false;
    }

    if (currentProductId != productId) {
        productId = currentProductId;
    }

    return true;
}

bool Cabinet_EditDialog::saveCompositionData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 首先获取当前有效的组件ID列表，用于后续检查
    QSet<QString> existingComponentIds;
    QString selectSql = "SELECT component_id FROM cabinet_composition_table WHERE product_id = ? AND status = 1";
    query.prepare(selectSql);
    query.addBindValue(productId);

    if (query.exec()) {
        while (query.next()) {
            existingComponentIds.insert(query.value("component_id").toString());
        }
    }

    // 检查模型中是否有重复的component_id
    QSet<QString> modelComponentIds;
    QList<QString> duplicateComponentIds;

    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        QStandardItem *componentIdItem = compositionModel->item(row, 1);
        if (!componentIdItem) continue;

        QString componentId = componentIdItem->text().trimmed();
        if (componentId.isEmpty()) continue;

        if (modelComponentIds.contains(componentId)) {
            duplicateComponentIds.append(componentId);
        } else {
            modelComponentIds.insert(componentId);
        }
    }

    // 如果有重复的component_id，提示用户
    if (!duplicateComponentIds.isEmpty()) {
        showErrorMessage("数据验证失败",
                        QString("发现重复的组件ID: %1\n请确保每个组件的ID都是唯一的。")
                        .arg(duplicateComponentIds.join(", ")));
        return false;
    }

    // 开始事务
    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return false;
    }

    try {
        // 标记不再存在的组件为删除状态
        for (const QString &oldComponentId : existingComponentIds) {
            if (!modelComponentIds.contains(oldComponentId)) {
                QString markDeleteSql = "UPDATE cabinet_composition_table SET status = 0, updated_at = CURRENT_TIMESTAMP WHERE product_id = ? AND component_id = ?";
                query.prepare(markDeleteSql);
                query.addBindValue(productId);
                query.addBindValue(oldComponentId);

                if (!query.exec()) {
                    throw std::runtime_error(
                        QString("标记删除组件失败 (组件ID: %1): %2")
                        .arg(oldComponentId).arg(query.lastError().text()).toStdString()
                    );
                }
            }
        }

        // 插入或更新组件数据
        for (int row = 0; row < compositionModel->rowCount(); ++row) {
            QStandardItem *componentIdItem = compositionModel->item(row, 1);
            QStandardItem *componentNameItem = compositionModel->item(row, 2);

            if (!componentIdItem || !componentNameItem) continue;

            QString componentId = componentIdItem->text().trimmed();
            QString componentName = componentNameItem->text().trimmed();

            // 跳过空行
            if (componentId.isEmpty() || componentName.isEmpty()) continue;

            // 检查组件是否已存在
            bool componentExists = existingComponentIds.contains(componentId);

            if (componentExists) {
                // 更新现有记录
                QString updateSql = "UPDATE cabinet_composition_table SET "
                                    "component_name = ?, model_spec = ?, quantity = ?, unit = ?, "
                                    "description = ?, supplier = ?, price = ?, status = 1, "
                                    "updated_at = CURRENT_TIMESTAMP "
                                    "WHERE product_id = ? AND component_id = ?";

                query.prepare(updateSql);
                query.addBindValue(componentName);
                query.addBindValue(compositionModel->item(row, 3) ? compositionModel->item(row, 3)->text() : "");
                query.addBindValue(compositionModel->item(row, 4) ? compositionModel->item(row, 4)->text().toInt() : 1);
                query.addBindValue(compositionModel->item(row, 5) ? compositionModel->item(row, 5)->text() : "");
                query.addBindValue(compositionModel->item(row, 6) ? compositionModel->item(row, 6)->text() : "");
                query.addBindValue(compositionModel->item(row, 7) ? compositionModel->item(row, 7)->text() : "");
                query.addBindValue(compositionModel->item(row, 8) ? compositionModel->item(row, 8)->text().toDouble() : 0.0);
                query.addBindValue(productId);
                query.addBindValue(componentId);
            } else {
                // 插入新记录 - 确保component_id是唯一的
                QString insertSql = "INSERT INTO cabinet_composition_table (product_id, component_id, component_name, "
                                    "model_spec, quantity, unit, description, supplier, price, status) "
                                    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";

                query.prepare(insertSql);
                query.addBindValue(productId);
                query.addBindValue(componentId);
                query.addBindValue(componentName);
                query.addBindValue(compositionModel->item(row, 3) ? compositionModel->item(row, 3)->text() : "");
                query.addBindValue(compositionModel->item(row, 4) ? compositionModel->item(row, 4)->text().toInt() : 1);
                query.addBindValue(compositionModel->item(row, 5) ? compositionModel->item(row, 5)->text() : "");
                query.addBindValue(compositionModel->item(row, 6) ? compositionModel->item(row, 6)->text() : "");
                query.addBindValue(compositionModel->item(row, 7) ? compositionModel->item(row, 7)->text() : "");
                query.addBindValue(compositionModel->item(row, 8) ? compositionModel->item(row, 8)->text().toDouble() : 0.0);
            }

            if (!query.exec()) {
                // 检查是否是唯一约束错误
                if (query.lastError().text().contains("UNIQUE constraint failed")) {
                    throw std::runtime_error(
                        QString("组件ID '%1' 已存在，请使用唯一的组件ID。错误: %2")
                        .arg(componentId).arg(query.lastError().text()).toStdString()
                    );
                } else {
                    throw std::runtime_error(
                        QString("保存组件 '%1' 失败: %2")
                        .arg(componentName).arg(query.lastError().text()).toStdString()
                    );
                }
            }
        }

        // 提交事务
        if (!db.commit()) {
            throw std::runtime_error(
                QString("提交事务失败: %1").arg(db.lastError().text()).toStdString()
            );
        }

        return true;

    } catch (const std::exception& e) {
        db.rollback();
        showErrorMessage("保存失败", QString::fromStdString(e.what()));
        return false;
    }
}

bool Cabinet_EditDialog::saveProjectData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QStandardItem *projectIdItem = projectModel->item(row, 1);
        QStandardItem *projectNameItem = projectModel->item(row, 2);

        if (!projectIdItem || !projectNameItem) continue;

        QString projectId = projectIdItem->text().trimmed();
        QString projectName = projectNameItem->text().trimmed();

        if (projectName.isEmpty()) continue;

        QString checkSql = "SELECT COUNT(*) FROM cabinet_project_table WHERE product_id = ? AND project_id = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查项目失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool projectExists = query.value(0).toInt() > 0;

        if (projectExists) {
            QString updateSql = "UPDATE cabinet_project_table SET "
                                "project_name = ?, project_code = ?, project_description = ?, customer_name = ?, "
                                "project_location = ?, start_date = ?, end_date = ?, budget = ?, status = ?, remarks = ?, "
                                "updated_at = CURRENT_TIMESTAMP "
                                "WHERE product_id = ? AND project_id = ?";

            query.prepare(updateSql);
        } else {
            QString insertSql = "INSERT INTO cabinet_project_table (product_id, project_id, project_name, "
                                "project_code, project_description, customer_name, project_location, "
                                "start_date, end_date, budget, status, remarks) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

            query.prepare(insertSql);
        }

        query.addBindValue(projectName);
        query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text() : "");
        query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text() : "");
        query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text() : "");
        query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text() : "");
        query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text() : "");
        query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text() : "");
        query.addBindValue(projectModel->item(row, 9) ? projectModel->item(row, 9)->text().toDouble() : 0.0);
        query.addBindValue(projectModel->item(row, 10) ? projectModel->item(row, 10)->text() : "进行中");
        query.addBindValue(projectModel->item(row, 11) ? projectModel->item(row, 11)->text() : "");
        query.addBindValue(productId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误",
                            QString("保存项目 '%1' 失败: %2").arg(projectName).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

bool Cabinet_EditDialog::saveChangeRecordData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
        QStandardItem *versionItem = changeRecordModel->item(row, 1);
        if (!versionItem) continue;

        QString version = versionItem->text().trimmed();
        if (version.isEmpty()) continue;

        QString changeAuthor = "";
        if (changeRecordModel->item(row, 4) && !changeRecordModel->item(row, 4)->text().isEmpty()) {
            changeAuthor = changeRecordModel->item(row, 4)->text();
        } else if (!ui->authorEdit->text().isEmpty()) {
            changeAuthor = ui->authorEdit->text();
        } else {
            changeAuthor = "未知作者";
        }

        QString changeDate = "";
        if (changeRecordModel->item(row, 2) && !changeRecordModel->item(row, 2)->text().isEmpty()) {
            changeDate = changeRecordModel->item(row, 2)->text();
        } else {
            changeDate = QDate::currentDate().toString("yyyy-MM-dd");
        }

        QString changeContent = "";
        if (changeRecordModel->item(row, 3) && !changeRecordModel->item(row, 3)->text().isEmpty()) {
            changeContent = changeRecordModel->item(row, 3)->text();
        } else {
            changeContent = "无详细描述";
        }

        QString changeType = "";
        if (changeRecordModel->item(row, 5) && !changeRecordModel->item(row, 5)->text().isEmpty()) {
            changeType = changeRecordModel->item(row, 5)->text();
        } else {
            changeType = "设计变更";
        }

        QString checkSql = "SELECT COUNT(*) FROM cabinet_change_record_table WHERE product_id = ? AND version = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查更改记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool recordExists = query.value(0).toInt() > 0;

        if (recordExists) {
            QString updateSql = "UPDATE cabinet_change_record_table SET "
                                "change_date = ?, change_content = ?, change_author = ?, change_type = ?, remarks = ?, "
                                "updated_at = CURRENT_TIMESTAMP "
                                "WHERE product_id = ? AND version = ?";

            query.prepare(updateSql);
        } else {
            QString insertSql = "INSERT INTO cabinet_change_record_table (product_id, version, change_date, "
                                "change_content, change_author, change_type, remarks) "
                                "VALUES (?, ?, ?, ?, ?, ?, ?)";

            query.prepare(insertSql);
        }

        query.addBindValue(changeDate);
        query.addBindValue(changeContent);
        query.addBindValue(changeAuthor);
        query.addBindValue(changeType);
        query.addBindValue(changeRecordModel->item(row, 6) ? changeRecordModel->item(row, 6)->text() : "");
        query.addBindValue(productId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误",
                            QString("保存更改记录 '%1' 失败: %2").arg(version).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

bool Cabinet_EditDialog::saveProductDetailData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    QString sql = "INSERT OR REPLACE INTO cabinet_detail_table "
                  "(product_id, technical_parameters, design_features, "
                  "application_scenarios, maintenance_info, safety_requirements, "
                  "installation_guide, operation_manual, updated_at) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP)";

    query.prepare(sql);
    query.addBindValue(productId);
    query.addBindValue(ui->technicalParamsEdit->toPlainText());
    query.addBindValue(ui->designFeaturesEdit->toPlainText());
    query.addBindValue(ui->applicationScenariosEdit->toPlainText());
    query.addBindValue(ui->maintenanceInfoEdit->toPlainText());
    query.addBindValue(ui->safetyRequirementsEdit->toPlainText());
    query.addBindValue(ui->installationGuideEdit->toPlainText());
    query.addBindValue(ui->operationManualEdit->toPlainText());

    if (!query.exec()) {
        showErrorMessage("数据库错误", "保存产品详情失败: " + query.lastError().text());
        return false;
    }

    return true;
}

void Cabinet_EditDialog::refreshMainModel()
{
    if (!mainModel || currentRow < 0) {
        return;
    }

    if (isNewProduct || currentRow >= mainModel->rowCount()) {
        currentRow = mainModel->rowCount();
        mainModel->insertRow(currentRow);

        for (int col = 0; col < mainModel->columnCount(); ++col) {
            mainModel->setItem(currentRow, col, new QStandardItem());
        }

        mainModel->setItem(currentRow, 0, new QStandardItem("未选中"));
    }

    mainModel->item(currentRow, 2)->setText(ui->productIdEdit->text().trimmed());
    mainModel->item(currentRow, 3)->setText(ui->productNameEdit->text().trimmed());
    mainModel->item(currentRow, 4)->setText(ui->authorEdit->text().trimmed());
    mainModel->item(currentRow, 5)->setText(ui->imagePathEdit->text().trimmed());
    mainModel->item(currentRow, 6)->setText(ui->companyEdit->text().trimmed());
    mainModel->item(currentRow, 7)->setText(ui->createTimeEdit->text().trimmed());
    mainModel->item(currentRow, 8)->setText(ui->cabinetTypeEdit->text().trimmed());
    mainModel->item(currentRow, 12)->setText(ui->descriptionEdit->toPlainText().trimmed());

    mainModel->setItem(currentRow, 9, new QStandardItem("查看"));
    mainModel->setItem(currentRow, 10, new QStandardItem("查看"));
    mainModel->setItem(currentRow, 11, new QStandardItem("详细内容"));
    mainModel->setItem(currentRow, 13, new QStandardItem("编辑"));
}

// 产品组成相关槽函数实现
void Cabinet_EditDialog::onAddComponentClicked()
{
    int newRow = compositionModel->rowCount();
    compositionModel->insertRow(newRow);

    // 初始化所有列，避免空指针
    for (int col = 0; col < compositionModel->columnCount(); ++col) {
        compositionModel->setItem(newRow, col, new QStandardItem());
    }

    // 生成唯一的组件ID
    QString baseComponentId = QString("COMP%1").arg(newRow + 1, 3, 10, QChar('0'));
    QString componentId = baseComponentId;

    // 检查是否已存在该组件ID
    int suffix = 1;
    while (isComponentIdExists(componentId)) {
        componentId = QString("%1_%2").arg(baseComponentId).arg(suffix);
        suffix++;
    }

    compositionModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    compositionModel->setItem(newRow, 1, new QStandardItem(componentId));
    compositionModel->setItem(newRow, 4, new QStandardItem("1")); // 默认数量
    compositionModel->setItem(newRow, 5, new QStandardItem("个")); // 默认单位

    // 自动选择新行进行编辑
    QModelIndex index = compositionModel->index(newRow, 2);
    ui->compositionTableView->setCurrentIndex(index);
    ui->compositionTableView->edit(index);
}

// 新增辅助方法：检查组件ID是否已存在
bool Cabinet_EditDialog::isComponentIdExists(const QString &componentId)
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);
    QString sql = "SELECT COUNT(*) FROM cabinet_composition_table WHERE product_id = ? AND component_id = ? AND status = 1";
    query.prepare(sql);
    query.addBindValue(productId);
    query.addBindValue(componentId);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}

void Cabinet_EditDialog::onEditComponentClicked()
{
    QModelIndex currentIndex = ui->compositionTableView->currentIndex();
    if (currentIndex.isValid()) {
        ui->compositionTableView->edit(currentIndex);
    } else {
        showInfoMessage("编辑组件", "请先选择一个组件进行编辑！");
    }
}

void Cabinet_EditDialog::onDeleteComponentClicked()
{
    QModelIndex currentIndex = ui->compositionTableView->currentIndex();
    if (currentIndex.isValid()) {
        int row = currentIndex.row();
        QString componentName = compositionModel->item(row, 2) ? compositionModel->item(row, 2)->text() : "未知组件";
        QString componentId = compositionModel->item(row, 1) ? compositionModel->item(row, 1)->text() : "";

        QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                                  QString("确定要删除组件 '%1' 吗？").arg(componentName),
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            // 如果组件ID不为空，立即从数据库中删除（或标记删除）
            if (!componentId.isEmpty()) {
                if (!checkDatabaseConnection()) {
                    showErrorMessage("数据库错误", "无法连接数据库，删除失败");
                    return;
                }

                QSqlQuery query(db);
                QString deleteSql = "DELETE FROM cabinet_composition_table WHERE product_id = ? AND component_id = ?";
                query.prepare(deleteSql);
                query.addBindValue(productId);
                query.addBindValue(componentId);

                if (!query.exec()) {
                    showErrorMessage("数据库错误",
                                    QString("删除组件 '%1' 失败: %2")
                                    .arg(componentName).arg(query.lastError().text()));
                    return;
                }
            }

            // 从界面模型中移除
            compositionModel->removeRow(row);

            // 更新序号
            for (int i = 0; i < compositionModel->rowCount(); ++i) {
                if (compositionModel->item(i, 0)) {
                    compositionModel->item(i, 0)->setText(QString::number(i + 1));
                }
            }

            showInfoMessage("删除成功", QString("组件 '%1' 已删除").arg(componentName));
        }
    } else {
        showInfoMessage("删除组件", "请先选择一个组件！");
    }
}

void Cabinet_EditDialog::onComponentDoubleClicked(const QModelIndex &index)
{
    ui->compositionTableView->edit(index);
}

// 产品组成独立保存
void Cabinet_EditDialog::onSaveCompositionClicked()
{
    // 验证数据
    if (!validateCompositionData()) {
        return;
    }

    if (!checkDatabaseConnection()) {
        return;
    }

    // 显示保存进度
    QApplication::setOverrideCursor(Qt::WaitCursor);

    // 开始事务
    if (!db.transaction()) {
        QApplication::restoreOverrideCursor();
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    bool success = saveCompositionDataWithoutTransaction();

    if (success) {
        if (db.commit()) {
            showInfoMessage("保存成功", "产品组成数据已成功保存！");
            // 重新加载数据以确保显示最新状态
            loadCompositionData();
        } else {
            showErrorMessage("保存失败", "提交事务失败: " + db.lastError().text());
            db.rollback();
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存产品组成数据失败！");
    }

    QApplication::restoreOverrideCursor();
}

// 应用项目独立保存
void Cabinet_EditDialog::onSaveProjectClicked()
{
    // 验证数据
    if (!validateProjectData()) {
        return;
    }

    if (!checkDatabaseConnection()) {
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (!db.transaction()) {
        QApplication::restoreOverrideCursor();
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    if (saveProjectDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "应用项目数据已成功保存！");
            loadProjectData(); // 重新加载以确保显示最新数据
        } else {
            showErrorMessage("保存失败", "提交事务失败: " + db.lastError().text());
            db.rollback();
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存应用项目数据失败！");
    }

    QApplication::restoreOverrideCursor();
}

// 新增应用项目数据验证方法
bool Cabinet_EditDialog::validateProjectData()
{
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QStandardItem *projectIdItem = projectModel->item(row, 1);
        QStandardItem *projectNameItem = projectModel->item(row, 2);

        QString projectId = projectIdItem ? projectIdItem->text().trimmed() : "";
        QString projectName = projectNameItem ? projectNameItem->text().trimmed() : "";

        // 检查项目ID和名称是否为空
        if (projectId.isEmpty() || projectName.isEmpty()) {
            showErrorMessage("数据验证失败",
                            QString("第%1行的项目ID或项目名称为空，请填写完整信息。")
                            .arg(row + 1));
            return false;
        }
    }
    return true;
}

// 更改记录独立保存
void Cabinet_EditDialog::onSaveChangeRecordClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (!db.transaction()) {
        QApplication::restoreOverrideCursor();
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    if (saveChangeRecordDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "更改记录数据已成功保存！");
            loadChangeRecordData();
        } else {
            showErrorMessage("保存失败", "提交事务失败: " + db.lastError().text());
            db.rollback();
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存更改记录数据失败！");
    }

    QApplication::restoreOverrideCursor();
}

// 产品详情独立保存
void Cabinet_EditDialog::onSaveDetailClicked()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (!db.transaction()) {
        QApplication::restoreOverrideCursor();
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return;
    }

    if (saveProductDetailDataWithoutTransaction()) {
        if (db.commit()) {
            showInfoMessage("保存成功", "产品详情已成功保存！");
        } else {
            showErrorMessage("保存失败", "提交事务失败: " + db.lastError().text());
            db.rollback();
        }
    } else {
        db.rollback();
        showErrorMessage("保存失败", "保存产品详情失败！");
    }

    QApplication::restoreOverrideCursor();
}

// 新增验证方法
bool Cabinet_EditDialog::validateCompositionData()
{
    QSet<QString> componentIds;
    QList<QPair<int, QString>> emptyComponentNames;
    QList<QPair<int, QString>> duplicateComponentIds;

    for (int row = 0; row < compositionModel->rowCount(); ++row) {
        QStandardItem *componentIdItem = compositionModel->item(row, 1);
        QStandardItem *componentNameItem = compositionModel->item(row, 2);

        QString componentId = componentIdItem ? componentIdItem->text().trimmed() : "";
        QString componentName = componentNameItem ? componentNameItem->text().trimmed() : "";

        // 检查组件名称是否为空
        if (componentName.isEmpty()) {
            emptyComponentNames.append(qMakePair(row + 1, componentId));
        }

        // 检查组件ID是否重复
        if (!componentId.isEmpty()) {
            if (componentIds.contains(componentId)) {
                duplicateComponentIds.append(qMakePair(row + 1, componentId));
            } else {
                componentIds.insert(componentId);
            }
        }
    }

    // 构建错误消息
    QStringList errorMessages;

    if (!emptyComponentNames.isEmpty()) {
        QStringList emptyItems;
        for (const auto &item : emptyComponentNames) {
            emptyItems.append(QString("第%1行 (组件ID: %2)").arg(item.first).arg(item.second));
        }
        errorMessages.append("以下行的组件名称为空:\n" + emptyItems.join("\n"));
    }

    if (!duplicateComponentIds.isEmpty()) {
        QStringList duplicateItems;
        for (const auto &item : duplicateComponentIds) {
            duplicateItems.append(QString("第%1行 (组件ID: %2)").arg(item.first).arg(item.second));
        }
        errorMessages.append("以下行的组件ID重复:\n" + duplicateItems.join("\n"));
    }

    if (!errorMessages.isEmpty()) {
        showErrorMessage("数据验证失败", errorMessages.join("\n\n"));
        return false;
    }

    return true;
}

// 应用项目相关槽函数
void Cabinet_EditDialog::onAddProjectClicked()
{
    int newRow = projectModel->rowCount();
    projectModel->insertRow(newRow);

    for (int col = 0; col < projectModel->columnCount(); ++col) {
        projectModel->setItem(newRow, col, new QStandardItem());
    }

    projectModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    projectModel->setItem(newRow, 1, new QStandardItem(QString("PROJ%1").arg(newRow + 1, 3, 10, QChar('0'))));
    projectModel->setItem(newRow, 10, new QStandardItem("进行中"));

    QModelIndex index = projectModel->index(newRow, 2);
    ui->projectTableView->setCurrentIndex(index);
    ui->projectTableView->edit(index);
}

void Cabinet_EditDialog::onEditProjectClicked()
{
    QModelIndex currentIndex = ui->projectTableView->currentIndex();
    if (currentIndex.isValid()) {
        ui->projectTableView->edit(currentIndex);
    } else {
        showInfoMessage("编辑项目", "请先选择一个项目进行编辑！");
    }
}

void Cabinet_EditDialog::onDeleteProjectClicked()
{
    QModelIndex currentIndex = ui->projectTableView->currentIndex();
    if (currentIndex.isValid()) {
        int row = currentIndex.row();
        QString projectName = projectModel->item(row, 2) ? projectModel->item(row, 2)->text() : "未知项目";
        QString projectId = projectModel->item(row, 1) ? projectModel->item(row, 1)->text() : "";

        QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                                  QString("确定要删除项目 '%1' 吗？").arg(projectName),
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            // 如果项目ID不为空，立即从数据库中删除
            if (!projectId.isEmpty()) {
                if (!checkDatabaseConnection()) {
                    showErrorMessage("数据库错误", "无法连接数据库，删除失败");
                    return;
                }

                QSqlQuery query(db);
                QString deleteSql = "DELETE FROM cabinet_project_table WHERE product_id = ? AND project_id = ?";
                query.prepare(deleteSql);
                query.addBindValue(productId);
                query.addBindValue(projectId);

                if (!query.exec()) {
                    showErrorMessage("数据库错误",
                                    QString("删除项目 '%1' 失败: %2")
                                    .arg(projectName).arg(query.lastError().text()));
                    return;
                }
            }

            // 从界面模型中移除
            projectModel->removeRow(row);

            // 更新序号
            for (int i = 0; i < projectModel->rowCount(); ++i) {
                if (projectModel->item(i, 0)) {
                    projectModel->item(i, 0)->setText(QString::number(i + 1));
                }
            }

            showInfoMessage("删除成功", QString("项目 '%1' 已删除").arg(projectName));
        }
    } else {
        showInfoMessage("删除项目", "请先选择一个项目！");
    }
}

void Cabinet_EditDialog::onProjectDoubleClicked(const QModelIndex &index)
{
    ui->projectTableView->edit(index);
}

// 更改记录相关槽函数
void Cabinet_EditDialog::onAddChangeRecordClicked()
{
    int newRow = changeRecordModel->rowCount();
    changeRecordModel->insertRow(newRow);

    // 初始化所有列
    for (int col = 0; col < changeRecordModel->columnCount(); ++col) {
        changeRecordModel->setItem(newRow, col, new QStandardItem());
    }

    // 设置默认值
    changeRecordModel->setItem(newRow, 0, new QStandardItem(QString::number(newRow + 1)));
    changeRecordModel->setItem(newRow, 1, new QStandardItem(QString("V%1.0").arg(newRow + 1)));
    changeRecordModel->setItem(newRow, 2, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));

    // 确保更改人不为空
    QString changeAuthor = "";
    if (!ui->authorEdit->text().trimmed().isEmpty()) {
        changeAuthor = ui->authorEdit->text().trimmed();
    } else {
        changeAuthor = "系统管理员";
    }
    changeRecordModel->setItem(newRow, 4, new QStandardItem(changeAuthor));

    changeRecordModel->setItem(newRow, 5, new QStandardItem("设计变更"));

    QModelIndex index = changeRecordModel->index(newRow, 3);
    ui->changeRecordTableView->setCurrentIndex(index);
    ui->changeRecordTableView->edit(index);
}

void Cabinet_EditDialog::onEditChangeRecordClicked()
{
    QModelIndex currentIndex = ui->changeRecordTableView->currentIndex();
    if (currentIndex.isValid()) {
        ui->changeRecordTableView->edit(currentIndex);
    } else {
        showInfoMessage("编辑记录", "请先选择一个更改记录进行编辑！");
    }
}

void Cabinet_EditDialog::onDeleteChangeRecordClicked()
{
    QModelIndex currentIndex = ui->changeRecordTableView->currentIndex();
    if (currentIndex.isValid()) {
        int row = currentIndex.row();
        QString version = changeRecordModel->item(row, 1) ? changeRecordModel->item(row, 1)->text() : "未知版本";
        QString changeContent = changeRecordModel->item(row, 3) ? changeRecordModel->item(row, 3)->text() : "";

        QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
                                                                  QString("确定要删除版本 '%1' 的更改记录吗？").arg(version),
                                                                  QMessageBox::Yes | QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            // 如果版本号不为空，立即从数据库中删除
            if (!version.isEmpty()) {
                if (!checkDatabaseConnection()) {
                    showErrorMessage("数据库错误", "无法连接数据库，删除失败");
                    return;
                }

                QSqlQuery query(db);
                QString deleteSql = "DELETE FROM cabinet_change_record_table WHERE product_id = ? AND version = ?";
                query.prepare(deleteSql);
                query.addBindValue(productId);
                query.addBindValue(version);

                if (!query.exec()) {
                    showErrorMessage("数据库错误",
                                    QString("删除更改记录 '%1' 失败: %2")
                                    .arg(version).arg(query.lastError().text()));
                    return;
                }
            }

            // 从界面模型中移除
            changeRecordModel->removeRow(row);

            // 更新序号
            for (int i = 0; i < changeRecordModel->rowCount(); ++i) {
                if (changeRecordModel->item(i, 0)) {
                    changeRecordModel->item(i, 0)->setText(QString::number(i + 1));
                }
            }

            showInfoMessage("删除成功", QString("版本 '%1' 的更改记录已删除").arg(version));
        }
    } else {
        showInfoMessage("删除记录", "请先选择一个更改记录！");
    }
}

void Cabinet_EditDialog::onChangeRecordDoubleClicked(const QModelIndex &index)
{
    ui->changeRecordTableView->edit(index);
}

void Cabinet_EditDialog::onSaveButtonClicked()
{
    saveProductData();
}

void Cabinet_EditDialog::onCancelButtonClicked()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认取消",
                                  "确定要取消编辑吗？所有未保存的更改将丢失。",
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        reject();
    }
}

void Cabinet_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index);
}

void Cabinet_EditDialog::onBrowseImageClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择产品图片",
                                                    QApplication::applicationDirPath(),
                                                    "图片文件 (*.jpg *.jpeg *.png *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        // 将完整路径转换为相对路径
        QString relativePath = convertToRelativeImagePath(fileName);
        ui->imagePathEdit->setText(relativePath);
    }
}

// 新增辅助方法：将完整路径转换为相对路径
QString Cabinet_EditDialog::convertToRelativeImagePath(const QString &fullPath)
{
    // 获取应用程序目录
    QString appDir = QApplication::applicationDirPath();

    // 如果完整路径以应用程序目录开头，则转换为相对路径
    if (fullPath.startsWith(appDir)) {
        // 提取相对路径部分
        QString relativePath = fullPath.mid(appDir.length());

        // 统一使用正斜杠
        relativePath = relativePath.replace('\\', '/');

        // 确保路径以 /images 开头
        if (!relativePath.startsWith("/images")) {
            // 如果相对路径不以 /images 开头，查找 images 目录的位置
            int imagesIndex = relativePath.indexOf("/images");
            if (imagesIndex != -1) {
                // 从 /images 开始截取
                relativePath = relativePath.mid(imagesIndex);
            } else {
                // 如果没有找到 /images，保持原路径
                qDebug() << "警告：选择的图片不在 images 目录下，使用完整路径：" << fullPath;
                return fullPath;
            }
        }

        qDebug() << "完整路径:" << fullPath;
        qDebug() << "应用程序目录:" << appDir;
        qDebug() << "转换后的相对路径:" << relativePath;

        return relativePath;
    } else {
        // 如果图片不在应用程序目录下，可以选择复制图片到 images 目录
        // 这里我们先返回完整路径，您可以根据需要添加复制功能
        qDebug() << "图片不在应用程序目录下，使用完整路径：" << fullPath;

        // 可选：询问用户是否复制图片到 images 目录
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "图片位置",
            "选择的图片不在应用程序目录下，是否复制到 images 目录？\n"
            "如果选择否，将使用完整路径。",
            QMessageBox::Yes | QMessageBox::No
            );

        if (reply == QMessageBox::Yes) {
            // 复制图片到 images 目录
            QString newPath = copyImageToAppDirectory(fullPath);
            if (!newPath.isEmpty()) {
                return newPath;
            }
        }

        return fullPath;
    }
}

// 新增辅助方法：复制图片到应用程序的 images 目录
QString Cabinet_EditDialog::copyImageToAppDirectory(const QString &sourcePath)
{
    QFileInfo fileInfo(sourcePath);
    QString fileName = fileInfo.fileName();

    // 创建目标目录路径
    QString imagesDir = QApplication::applicationDirPath() + "/images/Composition_Cabinet";
    QDir dir;

    // 确保目录存在
    if (!dir.exists(imagesDir)) {
        if (!dir.mkpath(imagesDir)) {
            showErrorMessage("创建目录失败", "无法创建图片目录: " + imagesDir);
            return "";
        }
    }

    // 生成目标文件路径
    QString destinationPath = imagesDir + "/" + fileName;

    // 如果目标文件已存在，生成新文件名
    if (QFile::exists(destinationPath)) {
        QString baseName = fileInfo.completeBaseName();
        QString suffix = fileInfo.suffix();

        int counter = 1;
        do {
            destinationPath = imagesDir + "/" + baseName + "_" + QString::number(counter) + "." + suffix;
            counter++;
        } while (QFile::exists(destinationPath) && counter < 100);
    }

    // 复制文件
    if (QFile::copy(sourcePath, destinationPath)) {
        // 返回相对路径
        QString relativePath = "/images/Composition_Cabinet/" + QFileInfo(destinationPath).fileName();
        qDebug() << "图片已复制到:" << destinationPath;
        qDebug() << "相对路径:" << relativePath;
        return relativePath;
    } else {
        showErrorMessage("复制失败", "无法复制图片到目标目录: " + destinationPath);
        return "";
    }
}

// 新增辅助方法
bool Cabinet_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        // 尝试重新打开连接
        db = App_DBBase::getDatabase("Composition_Cabinet");
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Cabinet_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Cabinet_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

QString Cabinet_EditDialog::generateNewProductId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("PID%1").arg(timestamp);
}
