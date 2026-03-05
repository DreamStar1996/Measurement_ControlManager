#include "Software_EditDialog.h"
#include "ui_Software_EditDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QApplication>
#include <QProcess>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

Software_EditDialog::Software_EditDialog(const QString &softwareId, const QString &softwareName,
                                         QStandardItemModel *mainModel, int row, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Software_EditDialog),
    mainModel(mainModel),
    developerModel(nullptr),
    projectModel(nullptr),
    changeRecordModel(nullptr),
    softwareId(softwareId),
    softwareName(softwareName),
    currentRow(row),
    isNewSoftware(row < 0)
{
    ui->setupUi(this);

    QString title = isNewSoftware ? QString::fromUtf8("新增软件") : 
                                     QString::fromUtf8("编辑软件 - %1").arg(softwareName);
    setWindowTitle(title);
    setAttribute(Qt::WA_DeleteOnClose);

    initDatabase();
    initForm();
    initData();
    setupTableViews();

    if (!isNewSoftware) {
        loadSoftwareData();
    } else {
        ui->editSoftwareId->setText(softwareId);
        ui->editCurrentVersion->setText("V1.0");
        ui->comboLaunchType->setCurrentIndex(0);
    }

    // 连接信号槽
    connect(ui->btnSave, &QPushButton::clicked, this, &Software_EditDialog::onSaveButtonClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &Software_EditDialog::onCancelButtonClicked);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &Software_EditDialog::onTabChanged);
    connect(ui->btnBrowseExe, &QPushButton::clicked, this, &Software_EditDialog::onBrowseExeClicked);
    connect(ui->btnBrowseWorkDir, &QPushButton::clicked, this, &Software_EditDialog::onBrowseWorkDirClicked);
    connect(ui->btnBrowseImage, &QPushButton::clicked, this, &Software_EditDialog::onBrowseImageClicked);
    connect(ui->btnTestLaunch, &QPushButton::clicked, this, &Software_EditDialog::onTestLaunchClicked);

    // 开发者相关
    connect(ui->btnAddDeveloper, &QPushButton::clicked, this, &Software_EditDialog::onAddDeveloperClicked);
    connect(ui->btnEditDeveloper, &QPushButton::clicked, this, &Software_EditDialog::onEditDeveloperClicked);
    connect(ui->btnDeleteDeveloper, &QPushButton::clicked, this, &Software_EditDialog::onDeleteDeveloperClicked);
    connect(ui->tableDeveloper, &QTableView::doubleClicked, this, &Software_EditDialog::onDeveloperDoubleClicked);

    // 应用项目相关
    connect(ui->btnAddProject, &QPushButton::clicked, this, &Software_EditDialog::onAddProjectClicked);
    connect(ui->btnEditProject, &QPushButton::clicked, this, &Software_EditDialog::onEditProjectClicked);
    connect(ui->btnDeleteProject, &QPushButton::clicked, this, &Software_EditDialog::onDeleteProjectClicked);
    connect(ui->tableProject, &QTableView::doubleClicked, this, &Software_EditDialog::onProjectDoubleClicked);

    // 更改记录相关
    connect(ui->btnAddChangeRecord, &QPushButton::clicked, this, &Software_EditDialog::onAddChangeRecordClicked);
    connect(ui->btnEditChangeRecord, &QPushButton::clicked, this, &Software_EditDialog::onEditChangeRecordClicked);
    connect(ui->btnDeleteChangeRecord, &QPushButton::clicked, this, &Software_EditDialog::onDeleteChangeRecordClicked);
    connect(ui->tableChangeRecord, &QTableView::doubleClicked, this, &Software_EditDialog::onChangeRecordDoubleClicked);

    // 软件详情相关
    connect(ui->btnSaveDetail, &QPushButton::clicked, this, &Software_EditDialog::onSaveDetailClicked);
}

Software_EditDialog::~Software_EditDialog()
{
    delete developerModel;
    delete projectModel;
    delete changeRecordModel;
    delete ui;
}

void Software_EditDialog::initDatabase()
{
    db = App_DBBase::getDatabase("Software_EditDialog");
    if (!db.open()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接失败"));
    }
}

void Software_EditDialog::initForm()
{
    resize(900, 650);

    // 设置启动方式下拉框
    ui->comboLaunchType->addItem(QString::fromUtf8("0 - 直接运行"), 0);
    ui->comboLaunchType->addItem(QString::fromUtf8("1 - 带参数运行"), 1);
    ui->comboLaunchType->addItem(QString::fromUtf8("2 - 管理员权限"), 2);
    ui->comboLaunchType->addItem(QString::fromUtf8("3 - 指定工作目录"), 3);
    ui->comboLaunchType->addItem(QString::fromUtf8("4 - 分离运行"), 4);
    ui->comboLaunchType->addItem(QString::fromUtf8("5 - 隐藏运行"), 5);
    ui->comboLaunchType->addItem(QString::fromUtf8("6 - 最大化运行"), 6);

    // 设置软件类型下拉框
    ui->comboSoftwareType->setEditable(true);
    ui->comboSoftwareType->addItem(QString::fromUtf8("数据显示"));
    ui->comboSoftwareType->addItem(QString::fromUtf8("协议分析"));
    ui->comboSoftwareType->addItem(QString::fromUtf8("数据处理"));
    ui->comboSoftwareType->addItem(QString::fromUtf8("配置工具"));
    ui->comboSoftwareType->addItem(QString::fromUtf8("仿真软件"));
    ui->comboSoftwareType->addItem(QString::fromUtf8("测试工具"));
}

void Software_EditDialog::initData()
{
    ui->editSoftwareId->setReadOnly(true);
}

void Software_EditDialog::setupTableViews()
{
    // 开发者表
    developerModel = new QStandardItemModel(this);
    developerModel->setHorizontalHeaderLabels({
        QString::fromUtf8("开发者ID"), QString::fromUtf8("姓名"), QString::fromUtf8("角色"),
        QString::fromUtf8("部门"), QString::fromUtf8("联系方式"), QString::fromUtf8("加入日期"),
        QString::fromUtf8("贡献说明")
    });
    ui->tableDeveloper->setModel(developerModel);
    ui->tableDeveloper->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableDeveloper->setAlternatingRowColors(true);
    ui->tableDeveloper->horizontalHeader()->setStretchLastSection(true);
    ui->tableDeveloper->setColumnWidth(0, 80);
    ui->tableDeveloper->setColumnWidth(1, 80);
    ui->tableDeveloper->setColumnWidth(2, 80);
    ui->tableDeveloper->setColumnWidth(3, 80);
    ui->tableDeveloper->setColumnWidth(4, 100);
    ui->tableDeveloper->setColumnWidth(5, 100);

    // 应用项目表
    projectModel = new QStandardItemModel(this);
    projectModel->setHorizontalHeaderLabels({
        QString::fromUtf8("项目ID"), QString::fromUtf8("项目名称"), QString::fromUtf8("项目编号"),
        QString::fromUtf8("客户名称"), QString::fromUtf8("项目地点"), QString::fromUtf8("状态"),
        QString::fromUtf8("备注")
    });
    ui->tableProject->setModel(projectModel);
    ui->tableProject->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableProject->setAlternatingRowColors(true);
    ui->tableProject->horizontalHeader()->setStretchLastSection(true);

    // 更改记录表
    changeRecordModel = new QStandardItemModel(this);
    changeRecordModel->setHorizontalHeaderLabels({
        QString::fromUtf8("版本号"), QString::fromUtf8("更改日期"), QString::fromUtf8("更改类型"),
        QString::fromUtf8("更改人"), QString::fromUtf8("更改内容")
    });
    ui->tableChangeRecord->setModel(changeRecordModel);
    ui->tableChangeRecord->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableChangeRecord->setAlternatingRowColors(true);
    ui->tableChangeRecord->horizontalHeader()->setStretchLastSection(true);
    ui->tableChangeRecord->setColumnWidth(0, 80);
    ui->tableChangeRecord->setColumnWidth(1, 100);
    ui->tableChangeRecord->setColumnWidth(2, 100);
    ui->tableChangeRecord->setColumnWidth(3, 80);
}

void Software_EditDialog::loadSoftwareData()
{
    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    query.prepare("SELECT * FROM software_main_table WHERE software_id = ?");
    query.addBindValue(softwareId);

    if (query.exec() && query.next()) {
        ui->editSoftwareId->setText(query.value("software_id").toString());
        ui->editSoftwareName->setText(query.value("software_name").toString());
        ui->editAuthor->setText(query.value("author").toString());
        ui->editImagePath->setText(query.value("image_path").toString());
        ui->editCompilerEnv->setText(query.value("compiler_env").toString());
        ui->comboSoftwareType->setCurrentText(query.value("software_type").toString());
        ui->editDescription->setPlainText(query.value("description").toString());
        ui->editCurrentVersion->setText(query.value("current_version").toString());
        ui->editExePath->setText(query.value("exe_path").toString());
        ui->comboLaunchType->setCurrentIndex(query.value("launch_type").toInt());
        ui->editLaunchArgs->setText(query.value("launch_args").toString());
        ui->editWorkingDir->setText(query.value("working_dir").toString());
    }

    // 加载子表数据
    loadDeveloperData();
    loadProjectData();
    loadChangeRecordData();
    loadSoftwareDetailData();
}

void Software_EditDialog::loadDeveloperData()
{
    developerModel->removeRows(0, developerModel->rowCount());

    QSqlQuery query(db);
    query.prepare("SELECT * FROM software_developer_table WHERE software_id = ? AND status = 1");
    query.addBindValue(softwareId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            developerModel->setItem(row, 0, new QStandardItem(query.value("developer_id").toString()));
            developerModel->setItem(row, 1, new QStandardItem(query.value("developer_name").toString()));
            developerModel->setItem(row, 2, new QStandardItem(query.value("developer_role").toString()));
            developerModel->setItem(row, 3, new QStandardItem(query.value("department").toString()));
            developerModel->setItem(row, 4, new QStandardItem(query.value("contact").toString()));
            developerModel->setItem(row, 5, new QStandardItem(query.value("join_date").toString()));
            developerModel->setItem(row, 6, new QStandardItem(query.value("contribution").toString()));
            row++;
        }
    }
}

void Software_EditDialog::loadProjectData()
{
    projectModel->removeRows(0, projectModel->rowCount());

    QSqlQuery query(db);
    query.prepare("SELECT * FROM software_project_table WHERE software_id = ?");
    query.addBindValue(softwareId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            projectModel->setItem(row, 0, new QStandardItem(query.value("project_id").toString()));
            projectModel->setItem(row, 1, new QStandardItem(query.value("project_name").toString()));
            projectModel->setItem(row, 2, new QStandardItem(query.value("project_code").toString()));
            projectModel->setItem(row, 3, new QStandardItem(query.value("customer_name").toString()));
            projectModel->setItem(row, 4, new QStandardItem(query.value("project_location").toString()));
            projectModel->setItem(row, 5, new QStandardItem(query.value("status").toString()));
            projectModel->setItem(row, 6, new QStandardItem(query.value("remarks").toString()));
            row++;
        }
    }
}

void Software_EditDialog::loadChangeRecordData()
{
    changeRecordModel->removeRows(0, changeRecordModel->rowCount());

    QSqlQuery query(db);
    query.prepare("SELECT * FROM software_change_record_table WHERE software_id = ? ORDER BY change_date DESC");
    query.addBindValue(softwareId);

    if (query.exec()) {
        int row = 0;
        while (query.next()) {
            changeRecordModel->setItem(row, 0, new QStandardItem(query.value("version").toString()));
            changeRecordModel->setItem(row, 1, new QStandardItem(query.value("change_date").toString()));
            changeRecordModel->setItem(row, 2, new QStandardItem(query.value("change_type").toString()));
            changeRecordModel->setItem(row, 3, new QStandardItem(query.value("change_author").toString()));
            changeRecordModel->setItem(row, 4, new QStandardItem(query.value("change_content").toString()));
            row++;
        }
    }
}

void Software_EditDialog::loadSoftwareDetailData()
{
    QSqlQuery query(db);
    query.prepare("SELECT * FROM software_detail_table WHERE software_id = ?");
    query.addBindValue(softwareId);

    if (query.exec() && query.next()) {
        ui->editTechnicalParams->setPlainText(query.value("technical_parameters").toString());
        ui->editDesignFeatures->setPlainText(query.value("design_features").toString());
        ui->editApplicationScenarios->setPlainText(query.value("application_scenarios").toString());
        ui->editMaintenanceInfo->setPlainText(query.value("maintenance_info").toString());
        ui->editSafetyRequirements->setPlainText(query.value("safety_requirements").toString());
        ui->editInstallationGuide->setPlainText(query.value("installation_guide").toString());
        ui->editOperationManual->setPlainText(query.value("operation_manual").toString());
        ui->editDependencies->setPlainText(query.value("dependencies").toString());
    }
}

void Software_EditDialog::onSaveButtonClicked()
{
    if (!validateMainData()) return;

    db.transaction();

    bool success = saveMainTableData() &&
                   saveDeveloperData() &&
                   saveProjectData() &&
                   saveChangeRecordData() &&
                   saveSoftwareDetailData();

    if (success) {
        db.commit();
        showInfoMessage(QString::fromUtf8("保存成功"), QString::fromUtf8("软件信息已保存"));
        accept();
    } else {
        db.rollback();
        showErrorMessage(QString::fromUtf8("保存失败"), QString::fromUtf8("保存数据时发生错误"));
    }
}

bool Software_EditDialog::validateMainData()
{
    if (ui->editSoftwareName->text().trimmed().isEmpty()) {
        showErrorMessage(QString::fromUtf8("验证失败"), QString::fromUtf8("软件名称不能为空"));
        ui->tabWidget->setCurrentIndex(0);
        ui->editSoftwareName->setFocus();
        return false;
    }
    return true;
}

bool Software_EditDialog::saveMainTableData()
{
    QSqlQuery query(db);

    if (isNewSoftware) {
        query.prepare("INSERT INTO software_main_table "
                      "(software_id, software_name, author, image_path, compiler_env, software_type, "
                      "description, current_version, exe_path, launch_type, launch_args, working_dir, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)");
    } else {
        query.prepare("UPDATE software_main_table SET "
                      "software_name = ?, author = ?, image_path = ?, compiler_env = ?, software_type = ?, "
                      "description = ?, current_version = ?, exe_path = ?, launch_type = ?, launch_args = ?, "
                      "working_dir = ?, updated_at = CURRENT_TIMESTAMP "
                      "WHERE software_id = ?");
    }

    if (isNewSoftware) {
        query.addBindValue(ui->editSoftwareId->text());
    }
    query.addBindValue(ui->editSoftwareName->text());
    query.addBindValue(ui->editAuthor->text());
    query.addBindValue(ui->editImagePath->text());
    query.addBindValue(ui->editCompilerEnv->text());
    query.addBindValue(ui->comboSoftwareType->currentText());
    query.addBindValue(ui->editDescription->toPlainText());
    query.addBindValue(ui->editCurrentVersion->text());
    query.addBindValue(ui->editExePath->text());
    query.addBindValue(ui->comboLaunchType->currentData().toInt());
    query.addBindValue(ui->editLaunchArgs->text());
    query.addBindValue(ui->editWorkingDir->text());

    if (!isNewSoftware) {
        query.addBindValue(softwareId);
    }

    if (!query.exec()) {
        qDebug() << "保存主表失败:" << query.lastError().text();
        return false;
    }
    return true;
}

bool Software_EditDialog::saveDeveloperData()
{
    QSqlQuery query(db);

    // 先删除旧数据
    query.prepare("DELETE FROM software_developer_table WHERE software_id = ?");
    query.addBindValue(softwareId);
    query.exec();

    // 插入新数据
    for (int row = 0; row < developerModel->rowCount(); ++row) {
        query.prepare("INSERT INTO software_developer_table "
                      "(software_id, developer_id, developer_name, developer_role, department, "
                      "contact, join_date, contribution, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1)");
        query.addBindValue(softwareId);
        query.addBindValue(developerModel->item(row, 0)->text());
        query.addBindValue(developerModel->item(row, 1)->text());
        query.addBindValue(developerModel->item(row, 2)->text());
        query.addBindValue(developerModel->item(row, 3)->text());
        query.addBindValue(developerModel->item(row, 4)->text());
        query.addBindValue(developerModel->item(row, 5)->text());
        query.addBindValue(developerModel->item(row, 6)->text());

        if (!query.exec()) {
            qDebug() << "保存开发者失败:" << query.lastError().text();
        }
    }
    return true;
}

bool Software_EditDialog::saveProjectData()
{
    QSqlQuery query(db);

    query.prepare("DELETE FROM software_project_table WHERE software_id = ?");
    query.addBindValue(softwareId);
    query.exec();

    for (int row = 0; row < projectModel->rowCount(); ++row) {
        query.prepare("INSERT INTO software_project_table "
                      "(software_id, project_id, project_name, project_code, customer_name, "
                      "project_location, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(softwareId);
        query.addBindValue(projectModel->item(row, 0)->text());
        query.addBindValue(projectModel->item(row, 1)->text());
        query.addBindValue(projectModel->item(row, 2)->text());
        query.addBindValue(projectModel->item(row, 3)->text());
        query.addBindValue(projectModel->item(row, 4)->text());
        query.addBindValue(projectModel->item(row, 5)->text());
        query.addBindValue(projectModel->item(row, 6)->text());

        if (!query.exec()) {
            qDebug() << "保存项目失败:" << query.lastError().text();
        }
    }
    return true;
}

bool Software_EditDialog::saveChangeRecordData()
{
    QSqlQuery query(db);

    query.prepare("DELETE FROM software_change_record_table WHERE software_id = ?");
    query.addBindValue(softwareId);
    query.exec();

    for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
        query.prepare("INSERT INTO software_change_record_table "
                      "(software_id, version, change_date, change_type, change_author, change_content) "
                      "VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(softwareId);
        query.addBindValue(changeRecordModel->item(row, 0)->text());
        query.addBindValue(changeRecordModel->item(row, 1)->text());
        query.addBindValue(changeRecordModel->item(row, 2)->text());
        query.addBindValue(changeRecordModel->item(row, 3)->text());
        query.addBindValue(changeRecordModel->item(row, 4)->text());

        if (!query.exec()) {
            qDebug() << "保存更改记录失败:" << query.lastError().text();
        }
    }
    return true;
}

bool Software_EditDialog::saveSoftwareDetailData()
{
    QSqlQuery query(db);

    query.prepare("SELECT COUNT(*) FROM software_detail_table WHERE software_id = ?");
    query.addBindValue(softwareId);
    query.exec();
    query.next();
    bool exists = query.value(0).toInt() > 0;

    if (exists) {
        query.prepare("UPDATE software_detail_table SET "
                      "technical_parameters = ?, design_features = ?, application_scenarios = ?, "
                      "maintenance_info = ?, safety_requirements = ?, installation_guide = ?, "
                      "operation_manual = ?, dependencies = ? "
                      "WHERE software_id = ?");
    } else {
        query.prepare("INSERT INTO software_detail_table "
                      "(technical_parameters, design_features, application_scenarios, "
                      "maintenance_info, safety_requirements, installation_guide, "
                      "operation_manual, dependencies, software_id) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
    }

    query.addBindValue(ui->editTechnicalParams->toPlainText());
    query.addBindValue(ui->editDesignFeatures->toPlainText());
    query.addBindValue(ui->editApplicationScenarios->toPlainText());
    query.addBindValue(ui->editMaintenanceInfo->toPlainText());
    query.addBindValue(ui->editSafetyRequirements->toPlainText());
    query.addBindValue(ui->editInstallationGuide->toPlainText());
    query.addBindValue(ui->editOperationManual->toPlainText());
    query.addBindValue(ui->editDependencies->toPlainText());
    query.addBindValue(softwareId);

    return query.exec();
}

void Software_EditDialog::onCancelButtonClicked()
{
    reject();
}

void Software_EditDialog::onTabChanged(int index)
{
    Q_UNUSED(index);
}

void Software_EditDialog::onBrowseExeClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, 
        QString::fromUtf8("选择程序文件"), "", 
        QString::fromUtf8("可执行文件 (*.exe);;所有文件 (*)"));
    if (!fileName.isEmpty()) {
        ui->editExePath->setText(fileName);
    }
}

void Software_EditDialog::onBrowseWorkDirClicked()
{
    QString dirName = QFileDialog::getExistingDirectory(this, 
        QString::fromUtf8("选择工作目录"));
    if (!dirName.isEmpty()) {
        ui->editWorkingDir->setText(dirName);
    }
}

void Software_EditDialog::onBrowseImageClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, 
        QString::fromUtf8("选择图片文件"), "", 
        QString::fromUtf8("图片文件 (*.png *.jpg *.jpeg *.bmp *.gif);;所有文件 (*)"));
    if (!fileName.isEmpty()) {
        ui->editImagePath->setText(fileName);
    }
}

void Software_EditDialog::onTestLaunchClicked()
{
    QString exePath = ui->editExePath->text();
    if (exePath.isEmpty()) {
        showErrorMessage(QString::fromUtf8("测试失败"), QString::fromUtf8("请先设置程序路径"));
        return;
    }

    if (!QFileInfo::exists(exePath)) {
        showErrorMessage(QString::fromUtf8("测试失败"), QString::fromUtf8("程序文件不存在: ") + exePath);
        return;
    }

    if (testLaunchSoftware()) {
        showInfoMessage(QString::fromUtf8("测试成功"), QString::fromUtf8("程序启动成功！"));
    } else {
        showErrorMessage(QString::fromUtf8("测试失败"), QString::fromUtf8("程序启动失败！"));
    }
}

bool Software_EditDialog::testLaunchSoftware()
{
    QString exePath = ui->editExePath->text();
    int launchType = ui->comboLaunchType->currentData().toInt();
    QString launchArgs = ui->editLaunchArgs->text();
    QString workingDir = ui->editWorkingDir->text();

    switch (launchType) {
        case 0:
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
        case 1:
        case 3:
        {
            QProcess *process = new QProcess(this);
            if (launchType == 3 && !workingDir.isEmpty()) {
                process->setWorkingDirectory(workingDir);
            }
            QStringList argList = launchArgs.split(" ", Qt::SkipEmptyParts);
            process->start(exePath, argList);
            return process->waitForStarted(3000);
        }
        case 2:
#ifdef Q_OS_WIN
        {
            HINSTANCE result = ShellExecuteW(nullptr, L"runas",
                reinterpret_cast<LPCWSTR>(exePath.utf16()),
                launchArgs.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(launchArgs.utf16()),
                nullptr, SW_SHOWNORMAL);
            return (intptr_t)result > 32;
        }
#else
            return false;
#endif
        case 4:
        {
            qint64 pid;
            QStringList argList = launchArgs.isEmpty() ? QStringList() : launchArgs.split(" ", Qt::SkipEmptyParts);
            return QProcess::startDetached(exePath, argList, QString(), &pid);
        }
        case 6:
#ifdef Q_OS_WIN
        {
            HINSTANCE result = ShellExecuteW(nullptr, L"open",
                reinterpret_cast<LPCWSTR>(exePath.utf16()),
                launchArgs.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(launchArgs.utf16()),
                nullptr, SW_SHOWMAXIMIZED);
            return (intptr_t)result > 32;
        }
#else
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
#endif
        default:
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
    }
}

// ==================== 开发者管理 ====================

void Software_EditDialog::onAddDeveloperClicked()
{
    QString newId = getNextDeveloperId();
    int row = developerModel->rowCount();

    developerModel->setItem(row, 0, new QStandardItem(newId));
    developerModel->setItem(row, 1, new QStandardItem(QString::fromUtf8("")));
    developerModel->setItem(row, 2, new QStandardItem(QString::fromUtf8("主开发")));
    developerModel->setItem(row, 3, new QStandardItem(QString::fromUtf8("")));
    developerModel->setItem(row, 4, new QStandardItem(QString::fromUtf8("")));
    developerModel->setItem(row, 5, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    developerModel->setItem(row, 6, new QStandardItem(QString::fromUtf8("")));

    ui->tableDeveloper->selectRow(row);
    ui->tableDeveloper->edit(developerModel->index(row, 1));
}

void Software_EditDialog::onEditDeveloperClicked()
{
    QModelIndex index = ui->tableDeveloper->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要编辑的开发者"));
        return;
    }
    ui->tableDeveloper->edit(developerModel->index(index.row(), 1));
}

void Software_EditDialog::onDeleteDeveloperClicked()
{
    QModelIndex index = ui->tableDeveloper->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要删除的开发者"));
        return;
    }
    developerModel->removeRow(index.row());
}

void Software_EditDialog::onDeveloperDoubleClicked(const QModelIndex &index)
{
    ui->tableDeveloper->edit(index);
}

// ==================== 应用项目管理 ====================

void Software_EditDialog::onAddProjectClicked()
{
    QString newId = getNextProjectId();
    int row = projectModel->rowCount();

    projectModel->setItem(row, 0, new QStandardItem(newId));
    projectModel->setItem(row, 1, new QStandardItem(QString::fromUtf8("")));
    projectModel->setItem(row, 2, new QStandardItem(QString::fromUtf8("")));
    projectModel->setItem(row, 3, new QStandardItem(QString::fromUtf8("")));
    projectModel->setItem(row, 4, new QStandardItem(QString::fromUtf8("")));
    projectModel->setItem(row, 5, new QStandardItem(QString::fromUtf8("进行中")));
    projectModel->setItem(row, 6, new QStandardItem(QString::fromUtf8("")));

    ui->tableProject->selectRow(row);
    ui->tableProject->edit(projectModel->index(row, 1));
}

void Software_EditDialog::onEditProjectClicked()
{
    QModelIndex index = ui->tableProject->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要编辑的项目"));
        return;
    }
    ui->tableProject->edit(projectModel->index(index.row(), 1));
}

void Software_EditDialog::onDeleteProjectClicked()
{
    QModelIndex index = ui->tableProject->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要删除的项目"));
        return;
    }
    projectModel->removeRow(index.row());
}

void Software_EditDialog::onProjectDoubleClicked(const QModelIndex &index)
{
    ui->tableProject->edit(index);
}

// ==================== 更改记录管理 ====================

void Software_EditDialog::onAddChangeRecordClicked()
{
    QString newVersion = getNextVersion();
    int row = changeRecordModel->rowCount();

    changeRecordModel->setItem(row, 0, new QStandardItem(newVersion));
    changeRecordModel->setItem(row, 1, new QStandardItem(QDate::currentDate().toString("yyyy-MM-dd")));
    changeRecordModel->setItem(row, 2, new QStandardItem(QString::fromUtf8("功能新增")));
    changeRecordModel->setItem(row, 3, new QStandardItem(QString::fromUtf8("")));
    changeRecordModel->setItem(row, 4, new QStandardItem(QString::fromUtf8("")));

    // 更新主表版本
    ui->editCurrentVersion->setText(newVersion);

    ui->tableChangeRecord->selectRow(row);
    ui->tableChangeRecord->edit(changeRecordModel->index(row, 4));
}

void Software_EditDialog::onEditChangeRecordClicked()
{
    QModelIndex index = ui->tableChangeRecord->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要编辑的记录"));
        return;
    }
    ui->tableChangeRecord->edit(changeRecordModel->index(index.row(), 4));
}

void Software_EditDialog::onDeleteChangeRecordClicked()
{
    QModelIndex index = ui->tableChangeRecord->currentIndex();
    if (!index.isValid()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先选择要删除的记录"));
        return;
    }
    changeRecordModel->removeRow(index.row());
}

void Software_EditDialog::onChangeRecordDoubleClicked(const QModelIndex &index)
{
    ui->tableChangeRecord->edit(index);
}

void Software_EditDialog::onSaveDetailClicked()
{
    if (saveSoftwareDetailData()) {
        showInfoMessage(QString::fromUtf8("保存成功"), QString::fromUtf8("软件详情已保存"));
    } else {
        showErrorMessage(QString::fromUtf8("保存失败"), QString::fromUtf8("软件详情保存失败"));
    }
}

// ==================== 辅助方法 ====================

QString Software_EditDialog::getNextDeveloperId()
{
    int maxNum = 0;
    for (int row = 0; row < developerModel->rowCount(); ++row) {
        QString id = developerModel->item(row, 0)->text();
        if (id.startsWith("DEV")) {
            int num = id.mid(3).toInt();
            if (num > maxNum) maxNum = num;
        }
    }
    return QString("DEV%1").arg(maxNum + 1, 3, 10, QChar('0'));
}

QString Software_EditDialog::getNextProjectId()
{
    int maxNum = 0;
    for (int row = 0; row < projectModel->rowCount(); ++row) {
        QString id = projectModel->item(row, 0)->text();
        if (id.startsWith("PROJ")) {
            int num = id.mid(4).toInt();
            if (num > maxNum) maxNum = num;
        }
    }
    return QString("PROJ%1").arg(maxNum + 1, 3, 10, QChar('0'));
}

QString Software_EditDialog::getNextVersion()
{
    if (changeRecordModel->rowCount() == 0) {
        return "V1.0";
    }

    QString lastVer = changeRecordModel->item(0, 0)->text();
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
    return "V1.1";
}

bool Software_EditDialog::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接已断开"));
            return false;
        }
    }
    return true;
}

void Software_EditDialog::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Software_EditDialog::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}
