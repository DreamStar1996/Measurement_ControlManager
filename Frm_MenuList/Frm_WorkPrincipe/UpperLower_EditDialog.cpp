#include "UpperLower_EditDialog.h"
#include "ui_UpperLower_EditDialog.h"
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

UpperLower_EditDialog::UpperLower_EditDialog(const QString &principleId, const QString &principleName,
                                             QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UpperLower_EditDialog),
    principleId(principleId),
    principleName(principleName),
    mainModel(mainModel),
    currentRow(row),
    isNewPrinciple(principleId.isEmpty()),
    moduleModel(nullptr),
    projectModel(nullptr),
    workflowModel(nullptr),
    changeRecordModel(nullptr)
{
    ui->setupUi(this);

    if (isNewPrinciple) {
        setWindowTitle("新增工作原理");
        this->principleId = generateNewPrincipleId();
        this->principleName = "新原理";
    } else {
        setWindowTitle(QString("编辑工作原理 - %1 (%2)").arg(principleName).arg(principleId));
    }

    setAttribute(Qt::WA_DeleteOnClose);

    initDatabase();
    initForm();
    initData();

    if (!isNewPrinciple) {
        loadPrincipleData();
    } else {
        ui->principleIdEdit->setText(this->principleId);
        ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    }
}

UpperLower_EditDialog::~UpperLower_EditDialog()
{
    clearAllModels();
    delete ui;
}

void UpperLower_EditDialog::clearAllModels()
{
    if (moduleModel) {
        moduleModel->clear();
        delete moduleModel;
        moduleModel = nullptr;
    }
    if (projectModel) {
        projectModel->clear();
        delete projectModel;
        projectModel = nullptr;
    }
    if (workflowModel) {
        workflowModel->clear();
        delete workflowModel;
        workflowModel = nullptr;
    }
    if (changeRecordModel) {
        changeRecordModel->clear();
        delete changeRecordModel;
        changeRecordModel = nullptr;
    }
}

void UpperLower_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "无法连接数据库: " + db.lastError().text());
        }
    }
}

bool UpperLower_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void UpperLower_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void UpperLower_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

void UpperLower_EditDialog::initForm()
{
    resize(1200, 800);

    ui->tabWidget->setTabText(0, "基本信息");
    ui->tabWidget->setTabText(1, "涉及模块");
    ui->tabWidget->setTabText(2, "应用项目");
    ui->tabWidget->setTabText(3, "工作流程");
    ui->tabWidget->setTabText(4, "更改记录");

    ui->createTimeEdit->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));

    if (!isNewPrinciple) {
        ui->principleIdEdit->setReadOnly(true);
    }

    // 连接信号槽
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &UpperLower_EditDialog::onSaveButtonClicked);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &UpperLower_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &UpperLower_EditDialog::onTabChanged);
    connect(ui->browseImageButton, &QPushButton::clicked, this, &UpperLower_EditDialog::onBrowseImageClicked);

    // 涉及模块按钮
    connect(ui->addModuleBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onAddModuleClicked);
    connect(ui->editModuleBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onEditModuleClicked);
    connect(ui->deleteModuleBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onDeleteModuleClicked);
    connect(ui->saveModuleBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onSaveModuleClicked);

    // 应用项目按钮
    connect(ui->addProjectBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onAddProjectClicked);
    connect(ui->editProjectBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onEditProjectClicked);
    connect(ui->deleteProjectBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onDeleteProjectClicked);
    connect(ui->saveProjectBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onSaveProjectClicked);

    // 工作流程按钮
    connect(ui->addWorkflowBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onAddWorkflowClicked);
    connect(ui->editWorkflowBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onEditWorkflowClicked);
    connect(ui->deleteWorkflowBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onDeleteWorkflowClicked);
    connect(ui->saveWorkflowBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onSaveWorkflowClicked);

    // 更改记录按钮
    connect(ui->addChangeRecordBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onAddChangeRecordClicked);
    connect(ui->editChangeRecordBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onEditChangeRecordClicked);
    connect(ui->deleteChangeRecordBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onDeleteChangeRecordClicked);
    connect(ui->saveChangeRecordBtn, &QPushButton::clicked, this, &UpperLower_EditDialog::onSaveChangeRecordClicked);
}

void UpperLower_EditDialog::initData()
{
    setupTableViews();
}

void UpperLower_EditDialog::setupTableViews()
{
    // 初始化涉及模块表格
    // 数据库字段: module_id, module_name, module_type, function_description, key_signals, interface_type, module_status, remarks
    moduleModel = new QStandardItemModel(this);
    QStringList moduleHeaders = {"序号", "模块ID", "模块名称", "模块类型", "功能描述", "关键信号", "接口类型", "状态", "备注"};
    moduleModel->setHorizontalHeaderLabels(moduleHeaders);
    ui->moduleTableView->setModel(moduleModel);
    ui->moduleTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->moduleTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->moduleTableView->horizontalHeader()->setStretchLastSection(true);

    // 初始化应用项目表格
    // 数据库字段: project_id, project_name, project_code, project_description, customer_name, project_location, project_status, remarks
    // 注意: upperlower_project_table 没有 status 字段，只有 project_status
    projectModel = new QStandardItemModel(this);
    QStringList projectHeaders = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "状态", "备注"};
    projectModel->setHorizontalHeaderLabels(projectHeaders);
    ui->projectTableView->setModel(projectModel);
    ui->projectTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->projectTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->projectTableView->horizontalHeader()->setStretchLastSection(true);

    // 初始化工作流程表格
    // 数据库字段: step_number, process_stage, function_description, execution_subject, key_data_signals, target_module_interface, step_remarks
    // 注意: upperlower_workflow_table 没有 status 字段
    workflowModel = new QStandardItemModel(this);
    QStringList workflowHeaders = {"步骤", "流程阶段", "功能描述", "执行主体", "关键数据/信号", "目标模块/接口", "备注"};
    workflowModel->setHorizontalHeaderLabels(workflowHeaders);
    ui->workflowTableView->setModel(workflowModel);
    ui->workflowTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->workflowTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->workflowTableView->horizontalHeader()->setStretchLastSection(true);

    // 初始化更改记录表格
    // 数据库字段: version, change_date, change_content, change_author, change_type, remarks
    // 注意: upperlower_change_record_table 没有 status 字段
    changeRecordModel = new QStandardItemModel(this);
    QStringList changeHeaders = {"序号", "版本号", "更改日期", "更改内容", "更改人", "更改类型", "备注"};
    changeRecordModel->setHorizontalHeaderLabels(changeHeaders);
    ui->changeRecordTableView->setModel(changeRecordModel);
    ui->changeRecordTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->changeRecordTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->changeRecordTableView->horizontalHeader()->setStretchLastSection(true);
}

void UpperLower_EditDialog::loadPrincipleData()
{
    if (!checkDatabaseConnection()) {
        return;
    }

    if (mainModel && currentRow >= 0 && currentRow < mainModel->rowCount()) {
        ui->principleIdEdit->setText(mainModel->item(currentRow, 2)->text());
        ui->principleNameEdit->setText(mainModel->item(currentRow, 3)->text());
        ui->authorEdit->setText(mainModel->item(currentRow, 4)->text());

        // 从数据库获取图片路径
        QString imagePath = getImagePathFromDatabase();
        if (!imagePath.isEmpty()) {
            ui->imagePathEdit->setText(imagePath);
        } else {
            QString modelImagePath = mainModel->item(currentRow, 5)->text();
            ui->imagePathEdit->setText(modelImagePath);
        }

        ui->companyEdit->setText(mainModel->item(currentRow, 6)->text());
        ui->createTimeEdit->setText(mainModel->item(currentRow, 7)->text());
        ui->principleTypeEdit->setText(mainModel->item(currentRow, 8)->text());

        QString description = mainModel->item(currentRow, 12)->text();
        ui->descriptionEdit->setPlainText(description);
    }

    loadModuleData();
    loadProjectData();
    loadWorkflowData();
    loadChangeRecordData();
}

QString UpperLower_EditDialog::getImagePathFromDatabase()
{
    if (!checkDatabaseConnection()) return "";

    QSqlQuery query(db);
    query.prepare("SELECT image_path FROM upperlower_main_table WHERE principle_id = ?");
    query.addBindValue(principleId);

    if (query.exec() && query.next()) {
        return query.value("image_path").toString();
    }
    return "";
}

void UpperLower_EditDialog::loadModuleData()
{
    if (!checkDatabaseConnection()) return;

    moduleModel->removeRows(0, moduleModel->rowCount());

    QSqlQuery query(db);
    // upperlower_module_table 有 status 字段
    QString sql = "SELECT module_id, module_name, module_type, function_description, "
                  "key_signals, interface_type, module_status, remarks "
                  "FROM upperlower_module_table WHERE principle_id = ? AND status = 1 "
                  "ORDER BY module_id";

    query.prepare(sql);
    query.addBindValue(principleId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (moduleModel->rowCount() <= row) {
                moduleModel->insertRow(row);
            }

            moduleModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));

            for (int col = 1; col <= 8; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 1: item->setText(query.value("module_id").toString()); break;
                    case 2: item->setText(query.value("module_name").toString()); break;
                    case 3: item->setText(query.value("module_type").toString()); break;
                    case 4: item->setText(query.value("function_description").toString()); break;
                    case 5: item->setText(query.value("key_signals").toString()); break;
                    case 6: item->setText(query.value("interface_type").toString()); break;
                    case 7: item->setText(query.value("module_status").toString()); break;
                    case 8: item->setText(query.value("remarks").toString()); break;
                }
                moduleModel->setItem(row, col, item);
            }
            row++;
        }
    } else {
        showErrorMessage("数据库错误", "加载涉及模块数据失败: " + query.lastError().text());
    }

    ui->moduleTableView->resizeColumnsToContents();
}

void UpperLower_EditDialog::loadProjectData()
{
    if (!checkDatabaseConnection()) return;

    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    // upperlower_project_table 没有 status 字段，只有 project_status
    QString sql = "SELECT project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, project_status, remarks "
                  "FROM upperlower_project_table WHERE principle_id = ? "
                  "ORDER BY project_id";

    query.prepare(sql);
    query.addBindValue(principleId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (projectModel->rowCount() <= row) {
                projectModel->insertRow(row);
            }

            projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));

            for (int col = 1; col <= 8; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 1: item->setText(query.value("project_id").toString()); break;
                    case 2: item->setText(query.value("project_name").toString()); break;
                    case 3: item->setText(query.value("project_code").toString()); break;
                    case 4: item->setText(query.value("project_description").toString()); break;
                    case 5: item->setText(query.value("customer_name").toString()); break;
                    case 6: item->setText(query.value("project_location").toString()); break;
                    case 7: item->setText(query.value("project_status").toString()); break;
                    case 8: item->setText(query.value("remarks").toString()); break;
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

void UpperLower_EditDialog::loadWorkflowData()
{
    if (!checkDatabaseConnection()) return;

    workflowModel->removeRows(0, workflowModel->rowCount());

    QSqlQuery query(db);
    // upperlower_workflow_table 没有 status 字段
    QString sql = "SELECT step_number, process_stage, function_description, "
                  "execution_subject, key_data_signals, target_module_interface, step_remarks "
                  "FROM upperlower_workflow_table WHERE principle_id = ? "
                  "ORDER BY step_number";

    query.prepare(sql);
    query.addBindValue(principleId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            if (workflowModel->rowCount() <= row) {
                workflowModel->insertRow(row);
            }

            for (int col = 0; col <= 6; col++) {
                QStandardItem *item = new QStandardItem();
                switch(col) {
                    case 0: item->setText(query.value("step_number").toString()); break;
                    case 1: item->setText(query.value("process_stage").toString()); break;
                    case 2: item->setText(query.value("function_description").toString()); break;
                    case 3: item->setText(query.value("execution_subject").toString()); break;
                    case 4: item->setText(query.value("key_data_signals").toString()); break;
                    case 5: item->setText(query.value("target_module_interface").toString()); break;
                    case 6: item->setText(query.value("step_remarks").toString()); break;
                }
                workflowModel->setItem(row, col, item);
            }
            row++;
        }
    } else {
        showErrorMessage("数据库错误", "加载工作流程数据失败: " + query.lastError().text());
    }

    ui->workflowTableView->resizeColumnsToContents();
}

void UpperLower_EditDialog::loadChangeRecordData()
{
    if (!checkDatabaseConnection()) return;

    changeRecordModel->removeRows(0, changeRecordModel->rowCount());

    QSqlQuery query(db);
    // upperlower_change_record_table 没有 status 字段
    QString sql = "SELECT version, change_date, change_content, change_author, change_type, remarks "
                  "FROM upperlower_change_record_table WHERE principle_id = ? "
                  "ORDER BY change_date DESC";

    query.prepare(sql);
    query.addBindValue(principleId);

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

// ==================== 保存数据相关 ====================

void UpperLower_EditDialog::onSaveButtonClicked()
{
    if (!validateMainData()) {
        return;
    }

    if (saveMainTableData()) {
        refreshMainModel();
        accept();
    } else {
        showErrorMessage("错误", "保存基本信息失败");
    }
}

void UpperLower_EditDialog::onCancelButtonClicked()
{
    reject();
}

void UpperLower_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index)
}

void UpperLower_EditDialog::onBrowseImageClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片",
                                                    QApplication::applicationDirPath(),
                                                    "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        // 将绝对路径转换为相对路径
        QString appPath = QApplication::applicationDirPath();
        QString relativePath;

        if (fileName.startsWith(appPath)) {
            relativePath = fileName.mid(appPath.length());
        } else {
            // 如果不在应用目录下，复制图片到应用目录
            QString destPath = appPath + "/images/principle/";
            QDir().mkpath(destPath);

            QFileInfo fileInfo(fileName);
            QString newFileName = destPath + principleId + "." + fileInfo.suffix();

            if (QFile::copy(fileName, newFileName)) {
                relativePath = "/images/principle/" + principleId + "." + fileInfo.suffix();
            } else {
                relativePath = fileName;
            }
        }

        ui->imagePathEdit->setText(relativePath);
    }
}

bool UpperLower_EditDialog::validateMainData()
{
    if (ui->principleIdEdit->text().trimmed().isEmpty()) {
        showErrorMessage("验证失败", "原理ID不能为空");
        return false;
    }
    if (ui->principleNameEdit->text().trimmed().isEmpty()) {
        showErrorMessage("验证失败", "原理名称不能为空");
        return false;
    }
    return true;
}

bool UpperLower_EditDialog::saveMainTableData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    if (isNewPrinciple) {
        // 插入新记录
        query.prepare("INSERT INTO upperlower_main_table "
                      "(principle_id, principle_name, author, image_path, company, "
                      "create_time, principle_type, principle_description, current_version, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 'V1.0', 1)");
        query.addBindValue(ui->principleIdEdit->text().trimmed());
        query.addBindValue(ui->principleNameEdit->text().trimmed());
        query.addBindValue(ui->authorEdit->text().trimmed());
        query.addBindValue(ui->imagePathEdit->text().trimmed());
        query.addBindValue(ui->companyEdit->text().trimmed());
        query.addBindValue(QDateTime::currentDateTime());
        query.addBindValue(ui->principleTypeEdit->text().trimmed());
        query.addBindValue(ui->descriptionEdit->toPlainText().trimmed());
    } else {
        // 更新现有记录
        query.prepare("UPDATE upperlower_main_table SET "
                      "principle_name = ?, author = ?, image_path = ?, company = ?, "
                      "principle_type = ?, principle_description = ?, updated_at = CURRENT_TIMESTAMP "
                      "WHERE principle_id = ?");
        query.addBindValue(ui->principleNameEdit->text().trimmed());
        query.addBindValue(ui->authorEdit->text().trimmed());
        query.addBindValue(ui->imagePathEdit->text().trimmed());
        query.addBindValue(ui->companyEdit->text().trimmed());
        query.addBindValue(ui->principleTypeEdit->text().trimmed());
        query.addBindValue(ui->descriptionEdit->toPlainText().trimmed());
        query.addBindValue(principleId);
    }

    if (!query.exec()) {
        showErrorMessage("数据库错误", "保存主表数据失败: " + query.lastError().text());
        return false;
    }

    if (isNewPrinciple) {
        isNewPrinciple = false;
    }

    return true;
}

void UpperLower_EditDialog::savePrincipleData()
{
    saveMainTableData();
}

void UpperLower_EditDialog::refreshMainModel()
{
    if (!mainModel || currentRow < 0) return;

    // 第3列：原理名称
    mainModel->setItem(currentRow, 3, new QStandardItem(ui->principleNameEdit->text()));
    // 第4列：作者
    mainModel->setItem(currentRow, 4, new QStandardItem(ui->authorEdit->text()));

    // 第5列：原理图片 - 将相对路径转为绝对路径用于显示
    QString dbImagePath = ui->imagePathEdit->text().trimmed();
    QString imagePath = "";
    if (!dbImagePath.isEmpty()) {
        QString appPath = QApplication::applicationDirPath();

        // 处理不同格式的路径
        if (dbImagePath.startsWith("/") || dbImagePath.startsWith("\\")) {
            imagePath = appPath + dbImagePath;
        } else if (dbImagePath.contains(":")) {
            imagePath = dbImagePath;
        } else {
            imagePath = appPath + "/" + dbImagePath;
        }

        // 统一路径分隔符
        imagePath = QDir::toNativeSeparators(imagePath);

        // 验证文件是否存在
        if (!QFile::exists(imagePath)) {
            qDebug() << "图片文件不存在:" << imagePath << ", 数据库路径:" << dbImagePath;
            imagePath = "";
        }
    }
    QStandardItem *imageItem = new QStandardItem(imagePath);
    imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
    mainModel->setItem(currentRow, 5, imageItem);

    // 第6列：定制公司
    mainModel->setItem(currentRow, 6, new QStandardItem(ui->companyEdit->text()));
    // 第8列：原理类型
    mainModel->setItem(currentRow, 8, new QStandardItem(ui->principleTypeEdit->text()));
    // 第12列：原理描述
    mainModel->setItem(currentRow, 12, new QStandardItem(ui->descriptionEdit->toPlainText()));
}

QString UpperLower_EditDialog::generateNewPrincipleId()
{
    if (!checkDatabaseConnection()) return "PL001";

    QSqlQuery query(db);
    query.exec("SELECT MAX(CAST(SUBSTR(principle_id, 3) AS INTEGER)) FROM upperlower_main_table");

    if (query.next()) {
        int maxId = query.value(0).toInt();
        return QString("PL%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "PL001";
}

// ==================== 涉及模块操作 ====================

void UpperLower_EditDialog::onAddModuleClicked()
{
    int row = moduleModel->rowCount();
    moduleModel->insertRow(row);
    moduleModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
    moduleModel->setItem(row, 1, new QStandardItem(generateNewModuleId()));
    moduleModel->setItem(row, 7, new QStandardItem("正常"));
    ui->moduleTableView->selectRow(row);
    ui->moduleTableView->edit(moduleModel->index(row, 2));
}

void UpperLower_EditDialog::onEditModuleClicked()
{
    QModelIndex index = ui->moduleTableView->currentIndex();
    if (index.isValid()) {
        ui->moduleTableView->edit(index);
    }
}

void UpperLower_EditDialog::onDeleteModuleClicked()
{
    QModelIndex index = ui->moduleTableView->currentIndex();
    if (index.isValid()) {
        moduleModel->removeRow(index.row());
        // 更新序号
        for (int row = 0; row < moduleModel->rowCount(); ++row) {
            moduleModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        }
    }
}

void UpperLower_EditDialog::onSaveModuleClicked()
{
    if (isNewPrinciple) {
        if (!validateMainData()) return;
        if (!saveMainTableData()) {
            showErrorMessage("错误", "保存主表失败，无法保存模块数据");
            return;
        }
        isNewPrinciple = false;
    }

    if (!saveModuleData()) {
        showErrorMessage("错误", "保存模块数据失败");
    } else {
        showInfoMessage("成功", "模块数据保存成功");
    }
}

bool UpperLower_EditDialog::saveModuleData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 保存数据 (使用 UPSERT 逻辑)
    for (int row = 0; row < moduleModel->rowCount(); ++row) {
        QStandardItem *moduleIdItem = moduleModel->item(row, 1);
        QStandardItem *moduleNameItem = moduleModel->item(row, 2);

        if (!moduleIdItem || !moduleNameItem) continue;

        QString moduleId = moduleIdItem->text().trimmed();
        QString moduleName = moduleNameItem->text().trimmed();

        if (moduleId.isEmpty() || moduleName.isEmpty()) continue;

        // 检查模块是否存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_module_table WHERE principle_id = ? AND module_id = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(moduleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查模块失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool moduleExists = query.value(0).toInt() > 0;

        if (moduleExists) {
            // 更新现有模块
            query.prepare("UPDATE upperlower_module_table SET "
                          "module_name = ?, module_type = ?, function_description = ?, "
                          "key_signals = ?, interface_type = ?, module_status = ?, remarks = ?, "
                          "updated_at = CURRENT_TIMESTAMP "
                          "WHERE principle_id = ? AND module_id = ?");
            query.addBindValue(moduleName);
            query.addBindValue(moduleModel->item(row, 3) ? moduleModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 4) ? moduleModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 5) ? moduleModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 6) ? moduleModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 7) ? moduleModel->item(row, 7)->text().trimmed() : "正常");
            query.addBindValue(moduleModel->item(row, 8) ? moduleModel->item(row, 8)->text().trimmed() : "");
            query.addBindValue(principleId);
            query.addBindValue(moduleId);
        } else {
            // 插入新模块
            query.prepare("INSERT INTO upperlower_module_table "
                          "(principle_id, module_id, module_name, module_type, function_description, "
                          "key_signals, interface_type, module_status, remarks, status) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)");
            query.addBindValue(principleId);
            query.addBindValue(moduleId);
            query.addBindValue(moduleName);
            query.addBindValue(moduleModel->item(row, 3) ? moduleModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 4) ? moduleModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 5) ? moduleModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 6) ? moduleModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(moduleModel->item(row, 7) ? moduleModel->item(row, 7)->text().trimmed() : "正常");
            query.addBindValue(moduleModel->item(row, 8) ? moduleModel->item(row, 8)->text().trimmed() : "");
        }

        if (!query.exec()) {
            showErrorMessage("数据库错误", QString("保存模块 '%1' 失败: %2").arg(moduleName).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

QString UpperLower_EditDialog::generateNewModuleId()
{
    if (!checkDatabaseConnection()) return "MOD001";

    QSqlQuery query(db);
    query.prepare("SELECT MAX(CAST(SUBSTR(module_id, 4) AS INTEGER)) FROM upperlower_module_table WHERE principle_id = ?");
    query.addBindValue(principleId);

    if (query.exec() && query.next()) {
        int maxId = query.value(0).toInt();
        return QString("MOD%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "MOD001";
}

// ==================== 应用项目操作 ====================

void UpperLower_EditDialog::onAddProjectClicked()
{
    int row = projectModel->rowCount();
    projectModel->insertRow(row);
    projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
    projectModel->setItem(row, 1, new QStandardItem(generateNewProjectId()));
    projectModel->setItem(row, 7, new QStandardItem("进行中"));
    ui->projectTableView->selectRow(row);
    ui->projectTableView->edit(projectModel->index(row, 2));
}

void UpperLower_EditDialog::onEditProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        ui->projectTableView->edit(index);
    }
}

void UpperLower_EditDialog::onDeleteProjectClicked()
{
    QModelIndex index = ui->projectTableView->currentIndex();
    if (index.isValid()) {
        projectModel->removeRow(index.row());
        // 更新序号
        for (int row = 0; row < projectModel->rowCount(); ++row) {
            projectModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        }
    }
}

void UpperLower_EditDialog::onSaveProjectClicked()
{
    if (isNewPrinciple) {
        if (!validateMainData()) return;
        if (!saveMainTableData()) {
            showErrorMessage("错误", "保存主表失败，无法保存项目数据");
            return;
        }
        isNewPrinciple = false;
    }

    if (!saveProjectData()) {
        showErrorMessage("错误", "保存项目数据失败");
    } else {
        showInfoMessage("成功", "项目数据保存成功");
    }
}

bool UpperLower_EditDialog::saveProjectData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // 保存数据 (使用 UPSERT 逻辑)
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QStandardItem *projectIdItem = projectModel->item(row, 1);
        QStandardItem *projectNameItem = projectModel->item(row, 2);

        if (!projectIdItem || !projectNameItem) continue;

        QString projectId = projectIdItem->text().trimmed();
        QString projectName = projectNameItem->text().trimmed();

        if (projectId.isEmpty() || projectName.isEmpty()) continue;

        // 检查项目是否存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_project_table WHERE principle_id = ? AND project_id = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查项目失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool projectExists = query.value(0).toInt() > 0;

        if (projectExists) {
            // 更新现有项目
            // 注意: upperlower_project_table 没有 status 字段，使用 project_status
            query.prepare("UPDATE upperlower_project_table SET "
                          "project_name = ?, project_code = ?, project_description = ?, "
                          "customer_name = ?, project_location = ?, project_status = ?, remarks = ?, "
                          "updated_at = CURRENT_TIMESTAMP "
                          "WHERE principle_id = ? AND project_id = ?");
            query.addBindValue(projectName);
            query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text().trimmed() : "进行中");
            query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text().trimmed() : "");
            query.addBindValue(principleId);
            query.addBindValue(projectId);
        } else {
            // 插入新项目
            // 注意: upperlower_project_table 字段顺序
            query.prepare("INSERT INTO upperlower_project_table "
                          "(principle_id, project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, project_status, remarks) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
            query.addBindValue(principleId);
            query.addBindValue(projectId);
            query.addBindValue(projectName);
            query.addBindValue(projectModel->item(row, 3) ? projectModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 4) ? projectModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 5) ? projectModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 6) ? projectModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(projectModel->item(row, 7) ? projectModel->item(row, 7)->text().trimmed() : "进行中");
            query.addBindValue(projectModel->item(row, 8) ? projectModel->item(row, 8)->text().trimmed() : "");
        }

        if (!query.exec()) {
            showErrorMessage("数据库错误", QString("保存项目 '%1' 失败: %2").arg(projectName).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

QString UpperLower_EditDialog::generateNewProjectId()
{
    if (!checkDatabaseConnection()) return "PROJ001";

    QSqlQuery query(db);
    query.prepare("SELECT MAX(CAST(SUBSTR(project_id, 5) AS INTEGER)) FROM upperlower_project_table WHERE principle_id = ?");
    query.addBindValue(principleId);

    if (query.exec() && query.next()) {
        int maxId = query.value(0).toInt();
        return QString("PROJ%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "PROJ001";
}

// ==================== 工作流程操作 ====================

void UpperLower_EditDialog::onAddWorkflowClicked()
{
    int row = workflowModel->rowCount();
    workflowModel->insertRow(row);
    workflowModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
    ui->workflowTableView->selectRow(row);
    ui->workflowTableView->edit(workflowModel->index(row, 1));
}

void UpperLower_EditDialog::onEditWorkflowClicked()
{
    QModelIndex index = ui->workflowTableView->currentIndex();
    if (index.isValid()) {
        ui->workflowTableView->edit(index);
    }
}

void UpperLower_EditDialog::onDeleteWorkflowClicked()
{
    QModelIndex index = ui->workflowTableView->currentIndex();
    if (index.isValid()) {
        workflowModel->removeRow(index.row());
        // 更新步骤号
        for (int row = 0; row < workflowModel->rowCount(); ++row) {
            workflowModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        }
    }
}

void UpperLower_EditDialog::onSaveWorkflowClicked()
{
    if (isNewPrinciple) {
        if (!validateMainData()) return;
        if (!saveMainTableData()) {
            showErrorMessage("错误", "保存主表失败，无法保存工作流程数据");
            return;
        }
        isNewPrinciple = false;
    }

    if (!saveWorkflowData()) {
        showErrorMessage("错误", "保存工作流程数据失败");
    } else {
        showInfoMessage("成功", "工作流程数据保存成功");
    }
}

bool UpperLower_EditDialog::saveWorkflowData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // upperlower_workflow_table 没有 status 字段，先删除所有现有记录，再重新插入
    query.prepare("DELETE FROM upperlower_workflow_table WHERE principle_id = ?");
    query.addBindValue(principleId);
    if (!query.exec()) {
        showErrorMessage("数据库错误", "删除工作流程失败: " + query.lastError().text());
        return false;
    }

    // 插入新数据
    for (int row = 0; row < workflowModel->rowCount(); ++row) {
        QStandardItem *stepItem = workflowModel->item(row, 0);
        QStandardItem *stageItem = workflowModel->item(row, 1);

        if (!stepItem || !stageItem) continue;

        QString stage = stageItem->text().trimmed();
        if (stage.isEmpty()) continue;

        query.prepare("INSERT INTO upperlower_workflow_table "
                      "(principle_id, step_number, process_stage, function_description, "
                      "execution_subject, key_data_signals, target_module_interface, step_remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");

        query.addBindValue(principleId);
        query.addBindValue(stepItem->text().toInt());
        query.addBindValue(stage);
        query.addBindValue(workflowModel->item(row, 2) ? workflowModel->item(row, 2)->text().trimmed() : "");
        query.addBindValue(workflowModel->item(row, 3) ? workflowModel->item(row, 3)->text().trimmed() : "");
        query.addBindValue(workflowModel->item(row, 4) ? workflowModel->item(row, 4)->text().trimmed() : "");
        query.addBindValue(workflowModel->item(row, 5) ? workflowModel->item(row, 5)->text().trimmed() : "");
        query.addBindValue(workflowModel->item(row, 6) ? workflowModel->item(row, 6)->text().trimmed() : "");

        if (!query.exec()) {
            showErrorMessage("数据库错误", QString("插入工作流程第%1步失败: %2").arg(row + 1).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

// ==================== 更改记录操作 ====================

void UpperLower_EditDialog::onAddChangeRecordClicked()
{
    int row = changeRecordModel->rowCount();
    changeRecordModel->insertRow(row);
    changeRecordModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
    changeRecordModel->setItem(row, 1, new QStandardItem(getNextVersion()));
    changeRecordModel->setItem(row, 2, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    ui->changeRecordTableView->selectRow(row);
    ui->changeRecordTableView->edit(changeRecordModel->index(row, 3));
}

void UpperLower_EditDialog::onEditChangeRecordClicked()
{
    QModelIndex index = ui->changeRecordTableView->currentIndex();
    if (index.isValid()) {
        ui->changeRecordTableView->edit(index);
    }
}

void UpperLower_EditDialog::onDeleteChangeRecordClicked()
{
    QModelIndex index = ui->changeRecordTableView->currentIndex();
    if (index.isValid()) {
        changeRecordModel->removeRow(index.row());
        // 更新序号
        for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
            changeRecordModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        }
    }
}

void UpperLower_EditDialog::onSaveChangeRecordClicked()
{
    if (isNewPrinciple) {
        if (!validateMainData()) return;
        if (!saveMainTableData()) {
            showErrorMessage("错误", "保存主表失败，无法保存更改记录");
            return;
        }
        isNewPrinciple = false;
    }

    if (!saveChangeRecordData()) {
        showErrorMessage("错误", "保存更改记录失败");
    } else {
        showInfoMessage("成功", "更改记录保存成功");
    }
}

bool UpperLower_EditDialog::saveChangeRecordData()
{
    if (!checkDatabaseConnection()) return false;

    QSqlQuery query(db);

    // upperlower_change_record_table 没有 status 字段，使用 UPSERT 逻辑
    for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
        QStandardItem *versionItem = changeRecordModel->item(row, 1);
        if (!versionItem) continue;

        QString version = versionItem->text().trimmed();
        if (version.isEmpty()) continue;

        // 检查版本是否存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_change_record_table WHERE principle_id = ? AND version = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查版本失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool versionExists = query.value(0).toInt() > 0;

        if (versionExists) {
            // 更新现有记录
            query.prepare("UPDATE upperlower_change_record_table SET "
                          "change_date = ?, change_content = ?, change_author = ?, "
                          "change_type = ?, remarks = ?, updated_at = CURRENT_TIMESTAMP "
                          "WHERE principle_id = ? AND version = ?");
            query.addBindValue(changeRecordModel->item(row, 2) ? changeRecordModel->item(row, 2)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 3) ? changeRecordModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 4) ? changeRecordModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 5) ? changeRecordModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 6) ? changeRecordModel->item(row, 6)->text().trimmed() : "");
            query.addBindValue(principleId);
            query.addBindValue(version);
        } else {
            // 插入新记录
            query.prepare("INSERT INTO upperlower_change_record_table "
                          "(principle_id, version, change_date, change_content, change_author, change_type, remarks) "
                          "VALUES (?, ?, ?, ?, ?, ?, ?)");
            query.addBindValue(principleId);
            query.addBindValue(version);
            query.addBindValue(changeRecordModel->item(row, 2) ? changeRecordModel->item(row, 2)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 3) ? changeRecordModel->item(row, 3)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 4) ? changeRecordModel->item(row, 4)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 5) ? changeRecordModel->item(row, 5)->text().trimmed() : "");
            query.addBindValue(changeRecordModel->item(row, 6) ? changeRecordModel->item(row, 6)->text().trimmed() : "");
        }

        if (!query.exec()) {
            showErrorMessage("数据库错误", QString("保存版本 '%1' 失败: %2").arg(version).arg(query.lastError().text()));
            return false;
        }
    }

    return true;
}

QString UpperLower_EditDialog::getNextVersion()
{
    if (!checkDatabaseConnection()) return "V1.0";

    QSqlQuery query(db);
    query.prepare("SELECT MAX(version) FROM upperlower_change_record_table WHERE principle_id = ?");
    query.addBindValue(principleId);

    if (query.exec() && query.next()) {
        QString lastVersion = query.value(0).toString();
        if (!lastVersion.isEmpty()) {
            // 解析版本号 V1.0 -> V1.1
            QRegularExpression re("V(\\d+)\\.(\\d+)");
            QRegularExpressionMatch match = re.match(lastVersion);
            if (match.hasMatch()) {
                int major = match.captured(1).toInt();
                int minor = match.captured(2).toInt();
                return QString("V%1.%2").arg(major).arg(minor + 1);
            }
        }
    }

    return "V1.0";
}
