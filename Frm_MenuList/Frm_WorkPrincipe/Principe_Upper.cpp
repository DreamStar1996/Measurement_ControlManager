#include "Principe_Upper.h"
#include "ui_Principe_Upper.h"
#include "App_DBTableList.h"
#include "Principe_Upper_ProjectApplication.h"
#include "Principe_Upper_DeviceDetail.h"
#include "Principe_Upper_EditDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QDebug>
#include <QDir>
#include <QApplication>
#include <QPainter>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QCheckBox>
#include <QFileDialog>

static QString checkBoxChecked = QString::fromUtf8("选中");
static QString checkBoxUnchecked = QString::fromUtf8("未选中");

Principe_Upper::Principe_Upper(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Principe_Upper),
    model(nullptr)
{
    ui->setupUi(this);
    initForm();
    initData();
    initDelegate();
    setupSearchBar();
    setupSubTableSearch();
    loadDataFromDatabase();

    // 连接导入导出按钮
    connect(ui->importButton, &QPushButton::clicked, this, &Principe_Upper::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Principe_Upper::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Principe_Upper::onDownloadTemplateClicked);
}

Principe_Upper::~Principe_Upper()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    delete model;
    delete ui;
}

void Principe_Upper::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(60);
    ui->tableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Principe_Upper::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Principe_Upper::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Principe_Upper::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Principe_Upper::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Principe_Upper::onDeleteButtonClicked);

    // 设置搜索条件下拉框 - 工控机专用字段
    ui->searchConditionCombo->addItem("型号ID", "device_id");
    ui->searchConditionCombo->addItem("品牌厂家", "brand");
    ui->searchConditionCombo->addItem("CPU型号", "cpu_model");
    ui->searchConditionCombo->addItem("操作系统", "os_type");
    ui->searchConditionCombo->addItem("扩展槽位", "expansion_slots");
    ui->searchConditionCombo->addItem("功能描述", "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Principe_Upper::onSelectAllClicked);
}

void Principe_Upper::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Principe_Upper::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Principe_Upper::onSubTableResetClicked);

    // 设置子表搜索类型
    ui->subTableSearchTypeCombo->addItem("应用项目", "project");

    // 连接类型变化信号，动态更新字段下拉菜单
    connect(ui->subTableSearchTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                Q_UNUSED(index);
                updateSubTableFields();
            });

    // 初始化字段下拉菜单
    updateSubTableFields();
}

void Principe_Upper::updateSubTableFields()
{
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    ui->subTableFieldCombo->clear();

    if (searchType == "project") {
        // 应用项目表字段
        ui->subTableFieldCombo->addItem("项目名称", "project_name");
        ui->subTableFieldCombo->addItem("项目编号", "project_code");
        ui->subTableFieldCombo->addItem("项目描述", "project_description");
        ui->subTableFieldCombo->addItem("客户名称", "customer_name");
        ui->subTableFieldCombo->addItem("备注", "remarks");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    }
}

QString Principe_Upper::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    QString condition = QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
    return condition;
}

QString Principe_Upper::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "project") {
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND device_id IN ("
                "SELECT DISTINCT device_id FROM principe_upper_project_table "
                "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND device_id IN ("
                "SELECT DISTINCT device_id FROM principe_upper_project_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Principe_Upper::initDatabase()
{
    db = App_DBBase::getDatabase("Principe_Upper");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "工控机模块数据库连接成功";
    }
}

void Principe_Upper::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getPrincipeUpperColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getPrincipeUpperColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Principe_Upper::initDelegate()
{
    // 列定义：
    // 0-选择, 1-序号, 2-型号ID, 3-品牌厂家, 4-CPU型号, 5-内存容量, 
    // 6-硬盘容量, 7-操作系统, 8-扩展槽位, 9-接口配置, 10-功耗, 
    // 11-工作温度, 12-成本, 13-产品图片, 14-应用项目, 15-设备详情, 16-功能描述, 17-操作

    // 第0列：复选框委托
    DbDelegate *delegate_checkbox = new DbDelegate(ui->tableView);
    delegate_checkbox->setObjectName("d_checkbox");
    delegate_checkbox->setDelegateType("QCheckBox");
    delegate_checkbox->setCheckBoxText(checkBoxChecked, checkBoxUnchecked);
    delegate_checkbox->setDelegateColumn(0);
    ui->tableView->setItemDelegateForColumn(0, delegate_checkbox);
    connect(delegate_checkbox, SIGNAL(valueChanged(QString)), this, SLOT(onValueChanged(QString)));
    delegates.append(delegate_checkbox);

    // 第1列：序号委托
    DbDelegate *delegate_serial = new DbDelegate(ui->tableView);
    delegate_serial->setSerialNumberColumn(1);
    delegate_serial->setShowSerialNumber(true);
    delegate_serial->setDelegateColumn(1);
    ui->tableView->setItemDelegateForColumn(1, delegate_serial);
    delegates.append(delegate_serial);

    // 第2-12,16列：文本委托（禁用编辑）
    for (int col : {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 16}) {
        DbDelegate *delegate_text = new DbDelegate(ui->tableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->tableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第13列：图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->tableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(13);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->tableView->setItemDelegateForColumn(13, delegate_image);
    delegates.append(delegate_image);

    // 第14列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->tableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(14);
    ui->tableView->setItemDelegateForColumn(14, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第15列：设备详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->tableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(15);
    ui->tableView->setItemDelegateForColumn(15, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第17列：操作按钮
    DbDelegate *delegate_operation = new DbDelegate(ui->tableView);
    delegate_operation->setDelegateType("QPushButton");
    delegate_operation->setDelegateColumn(17);
    ui->tableView->setItemDelegateForColumn(17, delegate_operation);
    connect(delegate_operation, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_operation);
}

void Principe_Upper::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex);
    int column = index.column();
    int row = index.row();

    QString deviceId = model->item(row, 2)->text();
    QString brand = model->item(row, 3)->text();

    switch (column) {
    case 14:
    {
        Principe_Upper_ProjectApplication *dialog = new Principe_Upper_ProjectApplication(deviceId, brand, this);
        dialog->show();
    }
    break;
    case 15:
    {
        Principe_Upper_DeviceDetail *dialog = new Principe_Upper_DeviceDetail(deviceId, brand, this);
        dialog->show();
    }
    break;
    case 17:
    {
        Principe_Upper_EditDialog *dialog = new Principe_Upper_EditDialog(deviceId, brand, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "设备信息已更新:" + deviceId);
            ui->tableView->viewport()->update();
        }
    }
    break;
    }
}

void Principe_Upper::onValueChanged(const QString &value)
{
    QModelIndex index = ui->tableView->currentIndex();
    if (index.column() == 0) {
        Q_UNUSED(value);
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Principe_Upper::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Principe_Upper::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = "SELECT device_id, brand, cpu_model, memory_capacity, storage_capacity, "
                  "os_type, expansion_slots, interface_config, power_consumption, working_temp, "
                  "cost, image_path1, description "
                  "FROM principe_upper_main_table " + whereClause + " ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        showErrorMessage("查询错误", "查询设备数据失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        // 列定义：0-选择, 1-序号, 2-型号ID, 3-品牌厂家, 4-CPU型号, 5-内存容量,
        // 6-硬盘容量, 7-操作系统, 8-扩展槽位, 9-接口配置, 10-功耗,
        // 11-工作温度, 12-成本, 13-产品图片, 14-应用项目, 15-设备详情, 16-功能描述, 17-操作
        model->setItem(row, 0, new QStandardItem(checkBoxUnchecked));
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        QString deviceId = query.value("device_id").toString();
        model->setItem(row, 2, new QStandardItem(deviceId));

        model->setItem(row, 3, new QStandardItem(query.value("brand").toString()));
        model->setItem(row, 4, new QStandardItem(query.value("cpu_model").toString()));
        model->setItem(row, 5, new QStandardItem(query.value("memory_capacity").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("storage_capacity").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("os_type").toString()));
        model->setItem(row, 8, new QStandardItem(query.value("expansion_slots").toString()));
        model->setItem(row, 9, new QStandardItem(query.value("interface_config").toString()));
        model->setItem(row, 10, new QStandardItem(query.value("power_consumption").toString()));
        model->setItem(row, 11, new QStandardItem(query.value("working_temp").toString()));
        model->setItem(row, 12, new QStandardItem(QString::number(query.value("cost").toDouble(), 'f', 2)));

        // 第13列：产品图片路径
        QString dbImagePath = query.value("image_path1").toString();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            imagePath = QApplication::applicationDirPath() + dbImagePath;
            if (!QFile::exists(imagePath)) {
                imagePath = "";
            }
        }

        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(deviceId);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
        model->setItem(row, 13, imageItem);

        model->setItem(row, 14, new QStandardItem("查看"));
        model->setItem(row, 15, new QStandardItem("详细内容"));
        model->setItem(row, 16, new QStandardItem(query.value("description").toString()));
        model->setItem(row, 17, new QStandardItem("编辑"));

        setItemAlignment(row);
        row++;
    }

    if (row == 0) {
        showInfoMessage("数据提示", "数据库中没有工控机数据，请先添加设备信息");
    }

    ui->selectedCountLabel->setText("已选中: 0 项");
    ui->selectAllCheckBox->setChecked(false);
}

QString Principe_Upper::findImageFromOtherLocations(const QString &deviceId)
{
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(deviceId, Qt::CaseInsensitive) == 0) {
                return imagesDir.absoluteFilePath(file);
            }
        }
    }

    return "";
}

void Principe_Upper::setItemAlignment(int row)
{
    for (int col = 0; col < model->columnCount(); ++col) {
        QStandardItem *item = model->item(row, col);
        if (item) {
            item->setTextAlignment(Qt::AlignCenter);
        }
    }
}

void Principe_Upper::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Principe_Upper::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    loadDataFromDatabase();
}

void Principe_Upper::onAddButtonClicked()
{
    Principe_Upper_EditDialog *dialog = new Principe_Upper_EditDialog("", "", nullptr, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        showInfoMessage("操作成功", "新设备已添加");
        loadDataFromDatabase();
    }
}

void Principe_Upper::onDeleteButtonClicked()
{
    deleteSelectedDevices();
}

void Principe_Upper::onSelectAllClicked(bool checked)
{
    QString text = checked ? checkBoxChecked : checkBoxUnchecked;
    for (int row = 0; row < model->rowCount(); ++row) {
        model->item(row, 0)->setText(text);
    }
    int selectedCount = checked ? model->rowCount() : 0;
    ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
}

void Principe_Upper::onSubTableSearchClicked()
{
    QString condition = buildSubTableSearchCondition();
    loadDataFromDatabase(condition);
}

void Principe_Upper::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    loadDataFromDatabase();
}

void Principe_Upper::deleteSelectedDevices()
{
    QList<QString> selectedIds = getSelectedDeviceIds();
    if (selectedIds.isEmpty()) {
        showInfoMessage("提示", "请先选择要删除的设备");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(this, "确认删除",
        QString("确定要删除选中的 %1 个设备吗？").arg(selectedIds.size()),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(db);
    int deletedCount = 0;

    for (const QString &deviceId : selectedIds) {
        query.prepare("UPDATE principe_upper_main_table SET status = 0 WHERE device_id = :id");
        query.bindValue(":id", deviceId);
        if (query.exec()) {
            deletedCount++;
        }
    }

    showInfoMessage("删除完成", QString("成功删除 %1 个设备").arg(deletedCount));
    loadDataFromDatabase();
}

void Principe_Upper::refreshTable()
{
    loadDataFromDatabase();
}

int Principe_Upper::getSelectedCount()
{
    int count = 0;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->item(row, 0)->text() == checkBoxChecked) {
            count++;
        }
    }
    return count;
}

QList<QString> Principe_Upper::getSelectedDeviceIds()
{
    QList<QString> ids;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->item(row, 0)->text() == checkBoxChecked) {
            ids.append(model->item(row, 2)->text());
        }
    }
    return ids;
}

bool Principe_Upper::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        showErrorMessage("数据库错误", "数据库连接已断开");
        return false;
    }
    return true;
}

void Principe_Upper::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Principe_Upper::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

QString Principe_Upper::generateNewDeviceId()
{
    QSqlQuery query(db);
    QString prefix = "IPC";
    int maxNum = 0;

    query.exec(QString("SELECT device_id FROM principe_upper_main_table WHERE device_id LIKE '%1%'").arg(prefix));
    while (query.next()) {
        QString id = query.value(0).toString();
        QString numPart = id.mid(prefix.length());
        int num = numPart.toInt();
        if (num > maxNum) {
            maxNum = num;
        }
    }

    return QString("%1%2").arg(prefix).arg(maxNum + 1, 4, 10, QChar('0'));
}

QString Principe_Upper::getNextProjectId(const QString &deviceId)
{
    QSqlQuery query(db);
    int maxNum = 0;

    query.exec(QString("SELECT project_id FROM principe_upper_project_table WHERE device_id = '%1'").arg(deviceId));
    while (query.next()) {
        QString id = query.value(0).toString();
        int num = id.mid(id.lastIndexOf("_P") + 2).toInt();
        if (num > maxNum) {
            maxNum = num;
        }
    }

    return QString("%1_P%2").arg(deviceId).arg(maxNum + 1, 3, 10, QChar('0'));
}

// ============ 导入导出功能 ============

void Principe_Upper::onImportExcelClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择导入文件",
        QDir::homePath(), "Excel文件 (*.xlsx)");

    if (fileName.isEmpty()) {
        return;
    }

    if (importFromExcel(fileName)) {
        showInfoMessage("导入成功", "数据已成功导入");
        loadDataFromDatabase();
    }
}

void Principe_Upper::onExportExcelClicked()
{
    QString defaultName = QString("工控机数据_%1.xlsx").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, "导出到Excel",
        QDir::homePath() + "/" + defaultName, "Excel文件 (*.xlsx)");

    if (fileName.isEmpty()) {
        return;
    }

    if (exportToExcel(fileName)) {
        showInfoMessage("导出成功", "数据已成功导出到:\n" + fileName);
    }
}

void Principe_Upper::onDownloadTemplateClicked()
{
    QString defaultName = "工控机导入模板.xlsx";
    QString fileName = QFileDialog::getSaveFileName(this, "下载模板",
        QDir::homePath() + "/" + defaultName, "Excel文件 (*.xlsx)");

    if (fileName.isEmpty()) {
        return;
    }

    if (createTemplateFile(fileName)) {
        showInfoMessage("下载成功", "模板文件已保存到:\n" + fileName);
    }
}

bool Principe_Upper::importFromExcel(const QString &fileName)
{
    QXlsx::Document xlsx(fileName);

    if (!xlsx.load()) {
        showErrorMessage("导入错误", "无法打开Excel文件");
        return false;
    }

    QXlsx::Worksheet *sheet = xlsx.currentWorksheet();
    if (!sheet) {
        showErrorMessage("导入错误", "无法读取工作表");
        return false;
    }

    QSqlQuery query(db);
    db.transaction();

    int importedCount = 0;
    int row = 3; // 从第3行开始读取数据（跳过标题行）

    while (true) {
        QString deviceId = sheet->read(row, 1).toString().trimmed();
        if (deviceId.isEmpty()) {
            break;
        }

        QString brand = sheet->read(row, 2).toString();
        QString cpuModel = sheet->read(row, 3).toString();
        QString memoryCapacity = sheet->read(row, 4).toString();
        QString storageCapacity = sheet->read(row, 5).toString();
        QString osType = sheet->read(row, 6).toString();
        QString expansionSlots = sheet->read(row, 7).toString();
        QString interfaceConfig = sheet->read(row, 8).toString();
        QString powerConsumption = sheet->read(row, 9).toString();
        QString workingTemp = sheet->read(row, 10).toString();
        double cost = sheet->read(row, 11).toDouble();
        QString description = sheet->read(row, 12).toString();

        query.prepare("INSERT OR REPLACE INTO principe_upper_main_table "
                      "(device_id, brand, cpu_model, memory_capacity, storage_capacity, "
                      "os_type, expansion_slots, interface_config, power_consumption, working_temp, "
                      "cost, description, status, create_time, update_time) "
                      "VALUES (:device_id, :brand, :cpu_model, :memory_capacity, :storage_capacity, "
                      ":os_type, :expansion_slots, :interface_config, :power_consumption, :working_temp, "
                      ":cost, :description, 1, datetime('now'), datetime('now'))");

        query.bindValue(":device_id", deviceId);
        query.bindValue(":brand", brand);
        query.bindValue(":cpu_model", cpuModel);
        query.bindValue(":memory_capacity", memoryCapacity);
        query.bindValue(":storage_capacity", storageCapacity);
        query.bindValue(":os_type", osType);
        query.bindValue(":expansion_slots", expansionSlots);
        query.bindValue(":interface_config", interfaceConfig);
        query.bindValue(":power_consumption", powerConsumption);
        query.bindValue(":working_temp", workingTemp);
        query.bindValue(":cost", cost);
        query.bindValue(":description", description);

        if (query.exec()) {
            importedCount++;
        }

        row++;
    }

    if (importedCount > 0) {
        db.commit();
        return true;
    } else {
        db.rollback();
        showErrorMessage("导入错误", "没有有效数据被导入");
        return false;
    }
}

bool Principe_Upper::exportToExcel(const QString &fileName)
{
    QXlsx::Document xlsx;

    // 标题格式
    QXlsx::Format titleFormat;
    titleFormat.setFontSize(16);
    titleFormat.setFontBold(true);
    titleFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    titleFormat.setFontColor(QColor("#2c5aa0"));

    // 表头格式
    QXlsx::Format headerFormat;
    headerFormat.setFontSize(11);
    headerFormat.setFontBold(true);
    headerFormat.setFontColor(Qt::white);
    headerFormat.setPatternBackgroundColor(QColor("#2c5aa0"));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    // 数据格式
    QXlsx::Format dataFormat;
    dataFormat.setFontSize(10);
    dataFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    dataFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    dataFormat.setBorderStyle(QXlsx::Format::BorderThin);

    // 写入标题
    xlsx.write(1, 1, "工控机设备清单", titleFormat);
    xlsx.mergeCells("A1:L1");

    // 写入表头
    QStringList headers = {"型号ID", "品牌厂家", "CPU型号", "内存容量", "硬盘容量",
                           "操作系统", "扩展槽位", "接口配置", "功耗", "工作温度", "成本", "功能描述"};

    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(2, i + 1, headers[i], headerFormat);
    }

    // 写入数据
    QSqlQuery query(db);
    query.exec("SELECT device_id, brand, cpu_model, memory_capacity, storage_capacity, "
               "os_type, expansion_slots, interface_config, power_consumption, working_temp, "
               "cost, description FROM principe_upper_main_table WHERE status = 1 ORDER BY create_time DESC");

    int row = 3;
    while (query.next()) {
        xlsx.write(row, 1, query.value("device_id").toString(), dataFormat);
        xlsx.write(row, 2, query.value("brand").toString(), dataFormat);
        xlsx.write(row, 3, query.value("cpu_model").toString(), dataFormat);
        xlsx.write(row, 4, query.value("memory_capacity").toString(), dataFormat);
        xlsx.write(row, 5, query.value("storage_capacity").toString(), dataFormat);
        xlsx.write(row, 6, query.value("os_type").toString(), dataFormat);
        xlsx.write(row, 7, query.value("expansion_slots").toString(), dataFormat);
        xlsx.write(row, 8, query.value("interface_config").toString(), dataFormat);
        xlsx.write(row, 9, query.value("power_consumption").toString(), dataFormat);
        xlsx.write(row, 10, query.value("working_temp").toString(), dataFormat);
        xlsx.write(row, 11, query.value("cost").toDouble(), dataFormat);
        xlsx.write(row, 12, query.value("description").toString(), dataFormat);
        row++;
    }

    // 设置列宽
    xlsx.setColumnWidth(1, 12);
    xlsx.setColumnWidth(2, 12);
    xlsx.setColumnWidth(3, 15);
    xlsx.setColumnWidth(4, 10);
    xlsx.setColumnWidth(5, 10);
    xlsx.setColumnWidth(6, 12);
    xlsx.setColumnWidth(7, 12);
    xlsx.setColumnWidth(8, 15);
    xlsx.setColumnWidth(9, 10);
    xlsx.setColumnWidth(10, 10);
    xlsx.setColumnWidth(11, 10);
    xlsx.setColumnWidth(12, 25);

    return xlsx.saveAs(fileName);
}

bool Principe_Upper::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    // 标题格式
    QXlsx::Format titleFormat;
    titleFormat.setFontSize(14);
    titleFormat.setFontBold(true);
    titleFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    titleFormat.setFontColor(QColor("#2c5aa0"));

    // 表头格式
    QXlsx::Format headerFormat;
    headerFormat.setFontSize(11);
    headerFormat.setFontBold(true);
    headerFormat.setFontColor(Qt::white);
    headerFormat.setPatternBackgroundColor(QColor("#2c5aa0"));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    // 写入标题
    xlsx.write(1, 1, "工控机设备导入模板 - 请从第3行开始填写数据", titleFormat);
    xlsx.mergeCells("A1:L1");

    // 写入表头
    QStringList headers = {"型号ID*", "品牌厂家", "CPU型号", "内存容量", "硬盘容量",
                           "操作系统", "扩展槽位", "接口配置", "功耗", "工作温度", "成本", "功能描述"};

    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(2, i + 1, headers[i], headerFormat);
    }

    // 设置列宽
    xlsx.setColumnWidth(1, 12);
    xlsx.setColumnWidth(2, 12);
    xlsx.setColumnWidth(3, 15);
    xlsx.setColumnWidth(4, 10);
    xlsx.setColumnWidth(5, 10);
    xlsx.setColumnWidth(6, 12);
    xlsx.setColumnWidth(7, 12);
    xlsx.setColumnWidth(8, 15);
    xlsx.setColumnWidth(9, 10);
    xlsx.setColumnWidth(10, 10);
    xlsx.setColumnWidth(11, 10);
    xlsx.setColumnWidth(12, 25);

    return xlsx.saveAs(fileName);
}
