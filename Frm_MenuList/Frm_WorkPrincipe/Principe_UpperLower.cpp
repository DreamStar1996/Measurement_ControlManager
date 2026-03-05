#include "Principe_UpperLower.h"
#include "ui_Principe_UpperLower.h"
#include "App_DBTableList.h"
#include "UpperLower_ModuleDialog.h"
#include "UpperLower_ProjectDialog.h"
#include "UpperLower_DetailDialog.h"
#include "UpperLower_EditDialog.h"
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
#include <QStandardPaths>

static QString checkBoxChecked = QString::fromUtf8("选中");
static QString checkBoxUnchecked = QString::fromUtf8("未选中");

Principe_UpperLower::Principe_UpperLower(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Principe_UpperLower),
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
    connect(ui->importButton, &QPushButton::clicked, this, &Principe_UpperLower::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Principe_UpperLower::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Principe_UpperLower::onDownloadTemplateClicked);
}

Principe_UpperLower::~Principe_UpperLower()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }
    delete model;
    delete ui;
}

void Principe_UpperLower::initForm()
{
    ui->UpperLower_TableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->UpperLower_TableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->UpperLower_TableView->setAlternatingRowColors(true);
    ui->UpperLower_TableView->horizontalHeader()->setStretchLastSection(true);
    ui->UpperLower_TableView->verticalHeader()->setDefaultSectionSize(60);
    ui->UpperLower_TableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Principe_UpperLower::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Principe_UpperLower::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Principe_UpperLower::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Principe_UpperLower::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Principe_UpperLower::onDeleteButtonClicked);

    // 设置搜索条件下拉框
    ui->searchConditionCombo->addItem("原理ID", "principle_id");
    ui->searchConditionCombo->addItem("原理名称", "principle_name");
    ui->searchConditionCombo->addItem("作者", "author");
    ui->searchConditionCombo->addItem("定制公司", "company");
    ui->searchConditionCombo->addItem("原理类型", "principle_type");
    ui->searchConditionCombo->addItem("原理描述", "principle_description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Principe_UpperLower::onSelectAllClicked);
}

void Principe_UpperLower::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Principe_UpperLower::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Principe_UpperLower::onSubTableResetClicked);

    // 设置子表搜索类型
    ui->subTableSearchTypeCombo->addItem("涉及模块", "module");
    ui->subTableSearchTypeCombo->addItem("应用项目", "project");
    ui->subTableSearchTypeCombo->addItem("工作流程", "workflow");
    ui->subTableSearchTypeCombo->addItem("更改记录", "change_record");

    // 连接类型变化信号，动态更新字段下拉菜单
    connect(ui->subTableSearchTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                Q_UNUSED(index)
                updateSubTableFields();
            });

    // 初始化字段下拉菜单
    updateSubTableFields();
}

void Principe_UpperLower::updateSubTableFields()
{
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    ui->subTableFieldCombo->clear();

    if (searchType == "module") {
        // 涉及模块表字段
        ui->subTableFieldCombo->addItem("模块名称", "module_name");
        ui->subTableFieldCombo->addItem("模块类型", "module_type");
        ui->subTableFieldCombo->addItem("功能描述", "function_description");
        ui->subTableFieldCombo->addItem("关键信号", "key_signals");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    } else if (searchType == "project") {
        // 应用项目表字段
        ui->subTableFieldCombo->addItem("项目名称", "project_name");
        ui->subTableFieldCombo->addItem("项目编号", "project_code");
        ui->subTableFieldCombo->addItem("客户名称", "customer_name");
        ui->subTableFieldCombo->addItem("项目地点", "project_location");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    } else if (searchType == "workflow") {
        // 工作流程表字段
        ui->subTableFieldCombo->addItem("流程阶段", "process_stage");
        ui->subTableFieldCombo->addItem("功能描述", "function_description");
        ui->subTableFieldCombo->addItem("执行主体", "execution_subject");
        ui->subTableFieldCombo->addItem("关键信号", "key_data_signals");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    } else if (searchType == "change_record") {
        // 更改记录表字段
        ui->subTableFieldCombo->addItem("更改内容", "change_content");
        ui->subTableFieldCombo->addItem("更改人", "change_author");
        ui->subTableFieldCombo->addItem("更改类型", "change_type");
        ui->subTableFieldCombo->addItem("版本号", "version");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    }
}

QString Principe_UpperLower::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "module") {
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_module_table "
                            "WHERE (module_name LIKE '%%1%' OR module_type LIKE '%%1%' OR function_description LIKE '%%1%' OR key_signals LIKE '%%1%') AND status = 1"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_module_table "
                            "WHERE %1 LIKE '%%2%' AND status = 1"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_project_table "
                            "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR customer_name LIKE '%%1%' OR project_location LIKE '%%1%')"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_project_table "
                            "WHERE %1 LIKE '%%2%'"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else if (searchType == "workflow") {
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_workflow_table "
                            "WHERE (process_stage LIKE '%%1%' OR function_description LIKE '%%1%' OR execution_subject LIKE '%%1%' OR key_data_signals LIKE '%%1%')"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_workflow_table "
                            "WHERE %1 LIKE '%%2%'"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else if (searchType == "change_record") {
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_change_record_table "
                            "WHERE (change_content LIKE '%%1%' OR change_author LIKE '%%1%' OR change_type LIKE '%%1%' OR version LIKE '%%1%')"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND principle_id IN ("
                            "SELECT DISTINCT principle_id FROM upperlower_change_record_table "
                            "WHERE %1 LIKE '%%2%'"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Principe_UpperLower::initDatabase()
{
    db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "数据库连接成功";
    }
}

void Principe_UpperLower::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getUpperLowerColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->UpperLower_TableView->setModel(model);

    QList<int> widths = App_DBTableList::getUpperLowerColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->UpperLower_TableView->setColumnWidth(i, widths.at(i));
    }
}

void Principe_UpperLower::initDelegate()
{
    // 第0列：复选框委托
    DbDelegate *delegate_checkbox = new DbDelegate(ui->UpperLower_TableView);
    delegate_checkbox->setObjectName("d_checkbox");
    delegate_checkbox->setDelegateType("QCheckBox");
    delegate_checkbox->setCheckBoxText(checkBoxChecked, checkBoxUnchecked);
    delegate_checkbox->setDelegateColumn(0);
    ui->UpperLower_TableView->setItemDelegateForColumn(0, delegate_checkbox);
    connect(delegate_checkbox, SIGNAL(valueChanged(QString)), this, SLOT(onValueChanged(QString)));
    delegates.append(delegate_checkbox);

    // 第1列：序号委托
    DbDelegate *delegate_serial = new DbDelegate(ui->UpperLower_TableView);
    delegate_serial->setSerialNumberColumn(1);
    delegate_serial->setShowSerialNumber(true);
    delegate_serial->setDelegateColumn(1);
    ui->UpperLower_TableView->setItemDelegateForColumn(1, delegate_serial);
    delegates.append(delegate_serial);

    // 第2-4列：文本委托（禁用编辑）- 原理ID、原理名称、作者
    for (int col : {2, 3, 4}) {
        DbDelegate *delegate_text = new DbDelegate(ui->UpperLower_TableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->UpperLower_TableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第5列：原理图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->UpperLower_TableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(5);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->UpperLower_TableView->setItemDelegateForColumn(5, delegate_image);
    delegates.append(delegate_image);

    // 第6列：定制公司（文本委托）
    DbDelegate *delegate_company = new DbDelegate(ui->UpperLower_TableView);
    delegate_company->setDelegateType("QLineEdit");
    delegate_company->setDelegateEnable(false);
    delegate_company->setDelegateColumn(6);
    ui->UpperLower_TableView->setItemDelegateForColumn(6, delegate_company);
    delegates.append(delegate_company);

    // 第7列：创建时间（日期时间委托，禁用编辑）
    DbDelegate *delegate_datetime = new DbDelegate(ui->UpperLower_TableView);
    delegate_datetime->setDelegateType("QDateTimeEdit");
    delegate_datetime->setDelegateEnable(false);
    delegate_datetime->setDelegateColumn(7);
    ui->UpperLower_TableView->setItemDelegateForColumn(7, delegate_datetime);
    delegates.append(delegate_datetime);

    // 第8列：原理类型（文本委托）
    DbDelegate *delegate_type = new DbDelegate(ui->UpperLower_TableView);
    delegate_type->setDelegateType("QLineEdit");
    delegate_type->setDelegateEnable(false);
    delegate_type->setDelegateColumn(8);
    ui->UpperLower_TableView->setItemDelegateForColumn(8, delegate_type);
    delegates.append(delegate_type);

    // 第9列：涉及模块按钮
    DbDelegate *delegate_module = new DbDelegate(ui->UpperLower_TableView);
    delegate_module->setDelegateType("QPushButton");
    delegate_module->setDelegateColumn(9);
    ui->UpperLower_TableView->setItemDelegateForColumn(9, delegate_module);
    connect(delegate_module, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_module);

    // 第10列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->UpperLower_TableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(10);
    ui->UpperLower_TableView->setItemDelegateForColumn(10, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第11列：原理详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->UpperLower_TableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(11);
    ui->UpperLower_TableView->setItemDelegateForColumn(11, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第12列：原理描述（文本委托）
    DbDelegate *delegate_desc = new DbDelegate(ui->UpperLower_TableView);
    delegate_desc->setDelegateType("QLineEdit");
    delegate_desc->setDelegateEnable(false);
    delegate_desc->setDelegateColumn(12);
    ui->UpperLower_TableView->setItemDelegateForColumn(12, delegate_desc);
    delegates.append(delegate_desc);

    // 第13列：操作按钮
    DbDelegate *delegate_operation = new DbDelegate(ui->UpperLower_TableView);
    delegate_operation->setDelegateType("QPushButton");
    delegate_operation->setDelegateColumn(13);
    ui->UpperLower_TableView->setItemDelegateForColumn(13, delegate_operation);
    connect(delegate_operation, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_operation);
}

void Principe_UpperLower::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex)
    int column = index.column();
    int row = index.row();

    QString principleId = model->item(row, 2)->text();
    QString principleName = model->item(row, 3)->text();

    QString buttonName;
    switch (column) {
    case 9: buttonName = "涉及模块"; break;
    case 10: buttonName = "应用项目"; break;
    case 11: buttonName = "原理详情"; break;
    case 13: buttonName = "操作"; break;
    default: buttonName = "未知";
    }

    switch (column) {
    case 9:  // 涉及模块
    {
        UpperLower_ModuleDialog *dialog = new UpperLower_ModuleDialog(principleId, principleName, this);
        dialog->show();
    }
    break;
    case 10:  // 应用项目
    {
        UpperLower_ProjectDialog *dialog = new UpperLower_ProjectDialog(principleId, principleName, this);
        dialog->show();
    }
    break;
    case 11:  // 原理详情
    {
        UpperLower_DetailDialog *dialog = new UpperLower_DetailDialog(principleId, principleName, this);
        dialog->show();
    }
    break;
    case 13:  // 操作（编辑）
    {
        UpperLower_EditDialog *dialog = new UpperLower_EditDialog(principleId, principleName, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "原理信息已更新:" + principleId);
            ui->UpperLower_TableView->viewport()->update();
        }
    }
    break;
    }
}

void Principe_UpperLower::onValueChanged(const QString &value)
{
    QModelIndex index = ui->UpperLower_TableView->currentIndex();
    if (index.column() == 0) {
        QString status = (value == checkBoxChecked) ? "选中" : "未选中";

        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Principe_UpperLower::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Principe_UpperLower::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    // 列顺序: principle_id, principle_name, author, image_path, company, create_time, principle_type, principle_description
    QString sql = "SELECT principle_id, principle_name, author, image_path, company, "
                  "create_time, principle_type, principle_description, current_version "
                  "FROM upperlower_main_table " + whereClause + " ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        showErrorMessage("查询错误", "查询原理数据失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        // 第0列：复选框
        model->setItem(row, 0, new QStandardItem(checkBoxUnchecked));
        // 第1列：序号
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        QString principleId = query.value("principle_id").toString();
        model->setItem(row, 2, new QStandardItem(principleId));

        QString principleName = query.value("principle_name").toString();
        model->setItem(row, 3, new QStandardItem(principleName));

        // 第4列：作者
        model->setItem(row, 4, new QStandardItem(query.value("author").toString()));

        // 第5列：原理图片路径 - 将数据库中的相对路径转换为绝对路径
        QString dbImagePath = query.value("image_path").toString().trimmed();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            QString appPath = QApplication::applicationDirPath();
            
            // 处理不同格式的路径
            if (dbImagePath.startsWith("/") || dbImagePath.startsWith("\\")) {
                // 以/或\开头的相对路径，如 /images/xxx.png
                imagePath = appPath + dbImagePath;
            } else if (dbImagePath.contains(":")) {
                // 已经是绝对路径，如 C:/xxx/xxx.png 或 D:\xxx\xxx.png
                imagePath = dbImagePath;
            } else {
                // 不以/开头的相对路径，如 images/xxx.png
                imagePath = appPath + "/" + dbImagePath;
            }
            
            // 统一路径分隔符
            imagePath = QDir::toNativeSeparators(imagePath);

            // 检查文件是否存在
            if (!QFile::exists(imagePath)) {
                qDebug() << "图片文件不存在:" << imagePath << ", 数据库路径:" << dbImagePath;
                imagePath = ""; // 如果文件不存在，清空路径
            }
        }

        // 如果数据库路径无效，尝试从其他位置查找图片
        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(principleId, principleName);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
        model->setItem(row, 5, imageItem);

        // 第6列：定制公司
        model->setItem(row, 6, new QStandardItem(query.value("company").toString()));

        // 第7列：创建时间
        QDateTime createTime = query.value("create_time").toDateTime();
        model->setItem(row, 7, new QStandardItem(createTime.toString("yyyy-MM-dd HH:mm:ss")));

        // 第8列：原理类型
        model->setItem(row, 8, new QStandardItem(query.value("principle_type").toString()));

        // 第9列：涉及模块按钮
        model->setItem(row, 9, new QStandardItem("查看"));

        // 第10列：应用项目按钮
        model->setItem(row, 10, new QStandardItem("查看"));

        // 第11列：原理详情按钮
        model->setItem(row, 11, new QStandardItem("详细资料"));

        // 第12列：原理描述
        model->setItem(row, 12, new QStandardItem(query.value("principle_description").toString()));

        // 第13列：操作按钮
        model->setItem(row, 13, new QStandardItem("编辑"));

        setItemAlignment(row);
        row++;
    }

    if (row == 0) {
        showInfoMessage("数据提示", "数据库中没有原理数据，请先添加原理信息");
    }

    // 更新选中计数
    ui->selectedCountLabel->setText("已选中: 0 项");
    ui->selectAllCheckBox->setChecked(false);
}

QString Principe_UpperLower::findImageFromOtherLocations(const QString &principleId, const QString &principleName)
{
    // 首先尝试从 images 目录查找
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按原理ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(principleId, Qt::CaseInsensitive) == 0) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按原理ID包含匹配
        for (const QString &file : files) {
            if (file.contains(principleId, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按原理名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(principleName, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 如果还没找到，使用任意一张图片
        if (!files.isEmpty()) {
            return imagesDir.absoluteFilePath(files.first());
        }
    }

    // 如果 images 目录没有找到，尝试从 bin 目录查找（作为备用）
    QString binPath = QApplication::applicationDirPath();
    QDir binDir(binPath);

    if (binDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = binDir.entryList(imageFilters, QDir::Files);

        // 尝试按原理ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(principleId, Qt::CaseInsensitive) == 0) {
                return binDir.absoluteFilePath(file);
            }
        }

        // 尝试按原理ID包含匹配
        for (const QString &file : files) {
            if (file.contains(principleId, Qt::CaseInsensitive)) {
                return binDir.absoluteFilePath(file);
            }
        }

        // 尝试按原理名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(principleName, Qt::CaseInsensitive)) {
                return binDir.absoluteFilePath(file);
            }
        }

        // 如果还没找到，使用任意一张图片
        if (!files.isEmpty()) {
            return binDir.absoluteFilePath(files.first());
        }
    }

    return "";
}

void Principe_UpperLower::setItemAlignment(int row)
{
    for (int col = 0; col < model->columnCount(); ++col) {
        QStandardItem *item = model->item(row, col);
        if (item) {
            if (col == 1 || col == 2) {
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col >= 3 && col <= 12 && col != 5 && col != 9 && col != 10 && col != 11 && col != 13) {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }
        }
    }
}

// 搜索功能
void Principe_UpperLower::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Principe_UpperLower::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    ui->searchConditionCombo->setCurrentIndex(0);
    loadDataFromDatabase();
}

void Principe_UpperLower::onAddButtonClicked()
{
    // 创建新的原理编辑对话框，原理ID为空表示新增
    UpperLower_EditDialog *dialog = new UpperLower_EditDialog("", "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        // 刷新表格显示新数据
        loadDataFromDatabase();
    }
}

void Principe_UpperLower::onDeleteButtonClicked()
{
    deleteSelectedPrinciples();
}

void Principe_UpperLower::onSelectAllClicked(bool checked)
{
    QString value = checked ? checkBoxChecked : checkBoxUnchecked;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item) {
            item->setText(value);
        }
    }

    // 更新选中计数
    int selectedCount = checked ? model->rowCount() : 0;
    ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
}

void Principe_UpperLower::onSubTableSearchClicked()
{
    QString condition = buildSubTableSearchCondition();

    // 执行查询前先检查数据库连接
    if (!checkDatabaseConnection()) {
        return;
    }

    // 测试子查询是否返回结果
    QString testSql;
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    QString field = ui->subTableFieldCombo->currentData().toString();

    if (searchType == "module") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_module_table WHERE (module_name LIKE '%%1%' OR module_type LIKE '%%1%' OR function_description LIKE '%%1%' OR key_signals LIKE '%%1%') AND status = 1").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_module_table WHERE %1 LIKE '%%2%' AND status = 1").arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_project_table WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR customer_name LIKE '%%1%' OR project_location LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_project_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
        }
    } else if (searchType == "workflow") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_workflow_table WHERE (process_stage LIKE '%%1%' OR function_description LIKE '%%1%' OR execution_subject LIKE '%%1%' OR key_data_signals LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_workflow_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
        }
    } else if (searchType == "change_record") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_change_record_table WHERE (change_content LIKE '%%1%' OR change_author LIKE '%%1%' OR change_type LIKE '%%1%' OR version LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT principle_id) FROM upperlower_change_record_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
        }
    }

    if (!testSql.isEmpty()) {
        QSqlQuery testQuery(db);
        if (testQuery.exec(testSql) && testQuery.next()) {
            int count = testQuery.value(0).toInt();
            if (count == 0) {
                showInfoMessage("检索结果", "未找到匹配的原理数据");
            }
        } else {
            showErrorMessage("查询错误", "子表查询失败: " + testQuery.lastError().text());
        }
    }

    loadDataFromDatabase(condition);
}

void Principe_UpperLower::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    ui->subTableSearchTypeCombo->setCurrentIndex(0);
    updateSubTableFields(); // 重置字段下拉菜单
    loadDataFromDatabase();
}

void Principe_UpperLower::deleteSelectedPrinciples()
{
    QList<QString> selectedIds = getSelectedPrincipleIds();
    if (selectedIds.isEmpty()) {
        showInfoMessage("删除原理", "请先选择要删除的原理！");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认删除",
                                  QString("确定要永久删除选中的 %1 个原理吗？此操作不可恢复！").arg(selectedIds.size()),
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::No) {
        return;
    }

    // 检查数据库连接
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
        for (const QString &principleId : selectedIds) {
            // 先删除关联的子表记录，避免外键约束错误
            QSqlQuery query(db);

            // 删除涉及模块记录
            QString deleteModuleSql = "DELETE FROM upperlower_module_table WHERE principle_id = ?";
            query.prepare(deleteModuleSql);
            query.addBindValue(principleId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除涉及模块记录失败 (原理ID: %1): %2").arg(principleId).arg(query.lastError().text());
                break;
            }

            // 删除应用项目记录
            QString deleteProjectSql = "DELETE FROM upperlower_project_table WHERE principle_id = ?";
            query.prepare(deleteProjectSql);
            query.addBindValue(principleId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除应用项目记录失败 (原理ID: %1): %2").arg(principleId).arg(query.lastError().text());
                break;
            }

            // 删除工作流程记录
            QString deleteWorkflowSql = "DELETE FROM upperlower_workflow_table WHERE principle_id = ?";
            query.prepare(deleteWorkflowSql);
            query.addBindValue(principleId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除工作流程记录失败 (原理ID: %1): %2").arg(principleId).arg(query.lastError().text());
                break;
            }

            // 删除更改记录
            QString deleteChangeSql = "DELETE FROM upperlower_change_record_table WHERE principle_id = ?";
            query.prepare(deleteChangeSql);
            query.addBindValue(principleId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除更改记录失败 (原理ID: %1): %2").arg(principleId).arg(query.lastError().text());
                break;
            }

            // 最后删除主表记录
            QString deleteMainSql = "DELETE FROM upperlower_main_table WHERE principle_id = ?";
            query.prepare(deleteMainSql);
            query.addBindValue(principleId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除主表记录失败 (原理ID: %1): %2").arg(principleId).arg(query.lastError().text());
                break;
            }
        }
    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("删除过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("删除成功", QString("成功永久删除 %1 个原理").arg(selectedIds.size()));
            loadDataFromDatabase(); // 刷新表格
        } else {
            errorMsg = "提交事务失败: " + db.lastError().text();
            db.rollback();
            showErrorMessage("删除失败", errorMsg);
        }
    } else {
        db.rollback();
        showErrorMessage("删除失败", errorMsg);
    }
}

void Principe_UpperLower::refreshTable()
{
    loadDataFromDatabase();
}

QString Principe_UpperLower::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    return QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
}

int Principe_UpperLower::getSelectedCount()
{
    int count = 0;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item && item->text() == checkBoxChecked) {
            count++;
        }
    }
    return count;
}

QList<QString> Principe_UpperLower::getSelectedPrincipleIds()
{
    QList<QString> selectedIds;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item && item->text() == checkBoxChecked) {
            QString principleId = model->item(row, 2)->text();
            selectedIds.append(principleId);
        }
    }
    return selectedIds;
}

// 辅助方法
bool Principe_UpperLower::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Principe_UpperLower::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Principe_UpperLower::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

QString Principe_UpperLower::generateNewPrincipleId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("PL%1").arg(timestamp);
}

QString Principe_UpperLower::getNextModuleId(const QString &principleId)
{
    QSqlQuery query(db);
    query.prepare("SELECT MAX(CAST(SUBSTR(module_id, 4) AS INTEGER)) FROM upperlower_module_table WHERE principle_id = ?");
    query.addBindValue(principleId);
    query.exec();

    int maxNum = 0;
    if (query.next() && !query.value(0).isNull()) {
        maxNum = query.value(0).toInt();
    }

    return QString("MOD%1").arg(maxNum + 1, 3, 10, QChar('0'));
}

QString Principe_UpperLower::getNextProjectId(const QString &principleId)
{
    QSqlQuery query(db);
    query.prepare("SELECT MAX(CAST(SUBSTR(project_id, 5) AS INTEGER)) FROM upperlower_project_table WHERE principle_id = ?");
    query.addBindValue(principleId);
    query.exec();

    int maxNum = 0;
    if (query.next() && !query.value(0).isNull()) {
        maxNum = query.value(0).toInt();
    }

    return QString("PROJ%1").arg(maxNum + 1, 3, 10, QChar('0'));
}

QString Principe_UpperLower::getNextVersion(const QString &principleId)
{
    QSqlQuery query(db);
    query.prepare("SELECT current_version FROM upperlower_main_table WHERE principle_id = ?");
    query.addBindValue(principleId);
    query.exec();

    QString version = "V1.0";
    if (query.next()) {
        QString currentVersion = query.value(0).toString();
        if (currentVersion.startsWith("V")) {
            QStringList parts = currentVersion.mid(1).split(".");
            if (parts.size() >= 2) {
                int major = parts[0].toInt();
                int minor = parts[1].toInt() + 1;
                version = QString("V%1.%2").arg(major).arg(minor);
            }
        }
    }
    return version;
}

// =====================================================
// 导入导出功能
// =====================================================

// 导入Excel按钮点击事件
void Principe_UpperLower::onImportExcelClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择Excel文件",
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                   "Excel文件 (*.xlsx *.xls)");
    if (fileName.isEmpty()) {
        return;
    }

    // 验证文件是否存在
    if (!QFile::exists(fileName)) {
        showErrorMessage("文件错误", "选择的文件不存在！");
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (importFromExcel(fileName)) {
            showInfoMessage("导入成功", "Excel数据导入成功！");
            loadDataFromDatabase(); // 刷新表格
        } else {
            showErrorMessage("导入失败", "Excel数据导入失败！");
        }
    } catch (const std::exception& e) {
        showErrorMessage("导入异常", QString("导入过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

// 导入Excel主函数
bool Principe_UpperLower::importFromExcel(const QString &fileName)
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    QXlsx::Document xlsx(fileName);
    if (!xlsx.load()) {
        showErrorMessage("文件错误", "无法打开Excel文件，请检查文件格式！");
        return false;
    }

    // 验证数据格式
    QString errorMsg;
    if (!validateImportData(xlsx, errorMsg)) {
        showErrorMessage("数据验证失败", errorMsg);
        return false;
    }

    // 开始事务
    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool success = true;
    int totalImported = 0;

    try {
        int mainCount = 0, moduleCount = 0, projCount = 0, workflowCount = 0, changeCount = 0;

        // 按顺序导入各个表的数据
        if (!importMainTableData(xlsx, db, query, mainCount)) {
            success = false;
        } else {
            totalImported += mainCount;
        }

        if (success && !importModuleData(xlsx, db, query, moduleCount)) {
            success = false;
        } else {
            totalImported += moduleCount;
        }

        if (success && !importProjectData(xlsx, db, query, projCount)) {
            success = false;
        } else {
            totalImported += projCount;
        }

        if (success && !importWorkflowData(xlsx, db, query, workflowCount)) {
            success = false;
        } else {
            totalImported += workflowCount;
        }

        if (success && !importChangeRecordData(xlsx, db, query, changeCount)) {
            success = false;
        } else {
            totalImported += changeCount;
        }

        qDebug() << QString("导入统计 - 原理:%1, 模块:%2, 项目:%3, 流程:%4, 记录:%5, 总计:%6")
                    .arg(mainCount).arg(moduleCount).arg(projCount).arg(workflowCount).arg(changeCount).arg(totalImported);

    } catch (const std::exception& e) {
        success = false;
        showErrorMessage("导入异常", QString("导入过程中发生异常: %1").arg(e.what()));
    }

    // 提交或回滚事务
    if (success) {
        if (db.commit()) {
            showInfoMessage("导入成功", QString("成功导入 %1 条数据").arg(totalImported));
            return true;
        } else {
            showErrorMessage("提交失败", "提交事务失败: " + db.lastError().text());
            db.rollback();
            return false;
        }
    } else {
        db.rollback();
        return false;
    }
}

// 导入主表数据
bool Principe_UpperLower::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("原理基本信息"));
    if (!sheet) {
        showErrorMessage("数据错误", "Excel文件中缺少'原理基本信息'工作表！");
        return false;
    }

    int row = 2; // 从第2行开始（第1行是标题）
    importedCount = 0;

    while (true) {
        QString principleId = safeReadString(sheet, row, 1);
        if (principleId.isEmpty()) {
            break; // 空行表示数据结束
        }

        // 验证原理ID格式
        if (!principleId.startsWith("PL")) {
            showErrorMessage("数据错误", QString("第%1行: 原理ID格式不正确，应以PL开头").arg(row));
            return false;
        }

        QString principleName = safeReadString(sheet, row, 2);
        if (principleName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 原理名称不能为空").arg(row));
            return false;
        }

        // 检查原理ID是否已存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_main_table WHERE principle_id = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查原理ID失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            // 更新现有记录
            sql = "UPDATE upperlower_main_table SET "
                  "principle_name = ?, author = ?, image_path = ?, company = ?, "
                  "principle_type = ?, principle_description = ?, current_version = ?, status = 1, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE principle_id = ?";
        } else {
            // 插入新记录
            sql = "INSERT INTO upperlower_main_table "
                  "(principle_id, principle_name, author, image_path, company, "
                  "principle_type, principle_description, current_version, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(principleName);
            query.addBindValue(safeReadString(sheet, row, 3)); // author
            query.addBindValue(safeReadString(sheet, row, 4)); // image_path
            query.addBindValue(safeReadString(sheet, row, 5)); // company
            query.addBindValue(safeReadString(sheet, row, 6)); // principle_type
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // current_version
            query.addBindValue(principleId);
        } else {
            query.addBindValue(principleId);
            query.addBindValue(principleName);
            query.addBindValue(safeReadString(sheet, row, 3)); // author
            query.addBindValue(safeReadString(sheet, row, 4)); // image_path
            query.addBindValue(safeReadString(sheet, row, 5)); // company
            query.addBindValue(safeReadString(sheet, row, 6)); // principle_type
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // current_version
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入原理 '%2' 失败: %3")
                           .arg(row).arg(principleId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条原理基本信息";
    return true;
}

// 导入涉及模块数据
bool Principe_UpperLower::importModuleData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("涉及模块"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'涉及模块'工作表，跳过导入";
        return true; // 这个工作表是可选的
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString principleId = safeReadString(sheet, row, 1);
        QString moduleId = safeReadString(sheet, row, 2);

        if (principleId.isEmpty() || moduleId.isEmpty()) {
            break;
        }

        // 验证原理是否存在
        QString checkPrincipleSql = "SELECT COUNT(*) FROM upperlower_main_table WHERE principle_id = ? AND status = 1";
        query.prepare(checkPrincipleSql);
        query.addBindValue(principleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查原理失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 原理ID '%2' 不存在，请先导入原理基本信息").arg(row).arg(principleId));
            return false;
        }

        QString moduleName = safeReadString(sheet, row, 3);
        if (moduleName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 模块名称不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_module_table WHERE principle_id = ? AND module_id = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(moduleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查模块记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE upperlower_module_table SET "
                  "module_name = ?, module_type = ?, function_description = ?, key_signals = ?, "
                  "interface_type = ?, module_status = ?, remarks = ?, status = 1, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE principle_id = ? AND module_id = ?";
        } else {
            sql = "INSERT INTO upperlower_module_table "
                  "(principle_id, module_id, module_name, module_type, function_description, "
                  "key_signals, interface_type, module_status, remarks, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(moduleName);
            query.addBindValue(safeReadString(sheet, row, 4)); // module_type
            query.addBindValue(safeReadString(sheet, row, 5)); // function_description
            query.addBindValue(safeReadString(sheet, row, 6)); // key_signals
            query.addBindValue(safeReadString(sheet, row, 7)); // interface_type
            query.addBindValue(safeReadString(sheet, row, 8)); // module_status
            query.addBindValue(safeReadString(sheet, row, 9)); // remarks
            query.addBindValue(principleId);
            query.addBindValue(moduleId);
        } else {
            query.addBindValue(principleId);
            query.addBindValue(moduleId);
            query.addBindValue(moduleName);
            query.addBindValue(safeReadString(sheet, row, 4)); // module_type
            query.addBindValue(safeReadString(sheet, row, 5)); // function_description
            query.addBindValue(safeReadString(sheet, row, 6)); // key_signals
            query.addBindValue(safeReadString(sheet, row, 7)); // interface_type
            query.addBindValue(safeReadString(sheet, row, 8)); // module_status
            query.addBindValue(safeReadString(sheet, row, 9)); // remarks
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入模块 '%2' 失败: %3")
                           .arg(row).arg(moduleId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条涉及模块数据";
    return true;
}

// 导入应用项目数据
bool Principe_UpperLower::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("应用项目"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'应用项目'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString principleId = safeReadString(sheet, row, 1);
        QString projectId = safeReadString(sheet, row, 2);

        if (principleId.isEmpty() || projectId.isEmpty()) {
            break;
        }

        // 验证原理是否存在
        QString checkPrincipleSql = "SELECT COUNT(*) FROM upperlower_main_table WHERE principle_id = ? AND status = 1";
        query.prepare(checkPrincipleSql);
        query.addBindValue(principleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查原理失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 原理ID '%2' 不存在").arg(row).arg(principleId));
            return false;
        }

        QString projectName = safeReadString(sheet, row, 3);
        if (projectName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 项目名称不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_project_table WHERE principle_id = ? AND project_id = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查项目记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE upperlower_project_table SET "
                  "project_name = ?, project_code = ?, project_description = ?, customer_name = ?, "
                  "project_location = ?, start_date = ?, end_date = ?, budget = ?, project_status = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE principle_id = ? AND project_id = ?";
        } else {
            sql = "INSERT INTO upperlower_project_table "
                  "(principle_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, project_status, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        QDate startDate = safeReadDate(sheet, row, 7);
        QDate endDate = safeReadDate(sheet, row, 8);

        if (exists) {
            query.addBindValue(projectName);
            query.addBindValue(safeReadString(sheet, row, 4)); // project_code
            query.addBindValue(safeReadString(sheet, row, 5)); // project_description
            query.addBindValue(safeReadString(sheet, row, 6)); // customer_name
            query.addBindValue(safeReadString(sheet, row, 7)); // project_location
            query.addBindValue(startDate.isValid() ? startDate : QVariant());
            query.addBindValue(endDate.isValid() ? endDate : QVariant());
            query.addBindValue(safeReadDouble(sheet, row, 10)); // budget
            query.addBindValue(safeReadString(sheet, row, 11)); // project_status
            query.addBindValue(safeReadString(sheet, row, 12)); // remarks
            query.addBindValue(principleId);
            query.addBindValue(projectId);
        } else {
            query.addBindValue(principleId);
            query.addBindValue(projectId);
            query.addBindValue(projectName);
            query.addBindValue(safeReadString(sheet, row, 4)); // project_code
            query.addBindValue(safeReadString(sheet, row, 5)); // project_description
            query.addBindValue(safeReadString(sheet, row, 6)); // customer_name
            query.addBindValue(safeReadString(sheet, row, 7)); // project_location
            query.addBindValue(startDate.isValid() ? startDate : QVariant());
            query.addBindValue(endDate.isValid() ? endDate : QVariant());
            query.addBindValue(safeReadDouble(sheet, row, 10)); // budget
            query.addBindValue(safeReadString(sheet, row, 11)); // project_status
            query.addBindValue(safeReadString(sheet, row, 12)); // remarks
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入项目 '%2' 失败: %3")
                           .arg(row).arg(projectId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条应用项目数据";
    return true;
}

// 导入工作流程数据
bool Principe_UpperLower::importWorkflowData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("工作流程"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'工作流程'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString principleId = safeReadString(sheet, row, 1);
        int stepNumber = safeReadInt(sheet, row, 2);

        if (principleId.isEmpty() || stepNumber == 0) {
            break;
        }

        // 验证原理是否存在
        QString checkPrincipleSql = "SELECT COUNT(*) FROM upperlower_main_table WHERE principle_id = ? AND status = 1";
        query.prepare(checkPrincipleSql);
        query.addBindValue(principleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查原理失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 原理ID '%2' 不存在").arg(row).arg(principleId));
            return false;
        }

        QString processStage = safeReadString(sheet, row, 3);
        if (processStage.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 流程阶段不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_workflow_table WHERE principle_id = ? AND step_number = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(stepNumber);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查工作流程记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE upperlower_workflow_table SET "
                  "process_stage = ?, function_description = ?, execution_subject = ?, "
                  "key_data_signals = ?, target_module_interface = ?, step_remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE principle_id = ? AND step_number = ?";
        } else {
            sql = "INSERT INTO upperlower_workflow_table "
                  "(principle_id, step_number, process_stage, function_description, execution_subject, "
                  "key_data_signals, target_module_interface, step_remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(processStage);
            query.addBindValue(safeReadString(sheet, row, 4)); // function_description
            query.addBindValue(safeReadString(sheet, row, 5)); // execution_subject
            query.addBindValue(safeReadString(sheet, row, 6)); // key_data_signals
            query.addBindValue(safeReadString(sheet, row, 7)); // target_module_interface
            query.addBindValue(safeReadString(sheet, row, 8)); // step_remarks
            query.addBindValue(principleId);
            query.addBindValue(stepNumber);
        } else {
            query.addBindValue(principleId);
            query.addBindValue(stepNumber);
            query.addBindValue(processStage);
            query.addBindValue(safeReadString(sheet, row, 4)); // function_description
            query.addBindValue(safeReadString(sheet, row, 5)); // execution_subject
            query.addBindValue(safeReadString(sheet, row, 6)); // key_data_signals
            query.addBindValue(safeReadString(sheet, row, 7)); // target_module_interface
            query.addBindValue(safeReadString(sheet, row, 8)); // step_remarks
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入工作流程步骤 '%2' 失败: %3")
                           .arg(row).arg(stepNumber).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条工作流程数据";
    return true;
}

// 导入更改记录数据
bool Principe_UpperLower::importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("更改记录"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'更改记录'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString principleId = safeReadString(sheet, row, 1);
        QString version = safeReadString(sheet, row, 2);

        if (principleId.isEmpty() || version.isEmpty()) {
            break;
        }

        // 验证原理是否存在
        QString checkPrincipleSql = "SELECT COUNT(*) FROM upperlower_main_table WHERE principle_id = ? AND status = 1";
        query.prepare(checkPrincipleSql);
        query.addBindValue(principleId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查原理失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 原理ID '%2' 不存在").arg(row).arg(principleId));
            return false;
        }

        QString changeContent = safeReadString(sheet, row, 4);
        if (changeContent.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 更改内容不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM upperlower_change_record_table WHERE principle_id = ? AND version = ?";
        query.prepare(checkSql);
        query.addBindValue(principleId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查更改记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE upperlower_change_record_table SET "
                  "change_date = ?, change_content = ?, change_author = ?, change_type = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE principle_id = ? AND version = ?";
        } else {
            sql = "INSERT INTO upperlower_change_record_table "
                  "(principle_id, version, change_date, change_content, change_author, change_type, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        QDate changeDate = safeReadDate(sheet, row, 3);

        if (exists) {
            query.addBindValue(changeDate.isValid() ? changeDate : QDate::currentDate());
            query.addBindValue(changeContent);
            query.addBindValue(safeReadString(sheet, row, 5)); // change_author
            query.addBindValue(safeReadString(sheet, row, 6)); // change_type
            query.addBindValue(safeReadString(sheet, row, 7)); // remarks
            query.addBindValue(principleId);
            query.addBindValue(version);
        } else {
            query.addBindValue(principleId);
            query.addBindValue(version);
            query.addBindValue(changeDate.isValid() ? changeDate : QDate::currentDate());
            query.addBindValue(changeContent);
            query.addBindValue(safeReadString(sheet, row, 5)); // change_author
            query.addBindValue(safeReadString(sheet, row, 6)); // change_type
            query.addBindValue(safeReadString(sheet, row, 7)); // remarks
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入更改记录 '%2' 失败: %3")
                           .arg(row).arg(version).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条更改记录数据";
    return true;
}

// 导出Excel按钮点击事件
void Principe_UpperLower::onExportExcelClicked()
{
    QString defaultName = QString("上位机下位机工作原理数据_%1.xlsx")
                          .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, "保存Excel文件",
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
                                                   "Excel文件 (*.xlsx)");
    if (fileName.isEmpty()) {
        return;
    }

    // 确保文件扩展名
    if (!fileName.endsWith(".xlsx", Qt::CaseInsensitive)) {
        fileName += ".xlsx";
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (exportToExcel(fileName)) {
            showInfoMessage("导出成功", QString("数据已导出到: %1").arg(fileName));
        } else {
            showErrorMessage("导出失败", "Excel数据导出失败！");
        }
    } catch (const std::exception& e) {
        showErrorMessage("导出异常", QString("导出过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

// 导出Excel主函数
bool Principe_UpperLower::exportToExcel(const QString &fileName)
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    QXlsx::Document xlsx;

    int mainCount = 0, moduleCount = 0, projCount = 0, workflowCount = 0, changeCount = 0;

    // 导出各个表的数据
    exportMainTableData(xlsx, mainCount);
    exportModuleData(xlsx, moduleCount);
    exportProjectData(xlsx, projCount);
    exportWorkflowData(xlsx, workflowCount);
    exportChangeRecordData(xlsx, changeCount);

    int totalExported = mainCount + moduleCount + projCount + workflowCount + changeCount;
    qDebug() << QString("导出统计 - 原理:%1, 模块:%2, 项目:%3, 流程:%4, 记录:%5, 总计:%6")
                .arg(mainCount).arg(moduleCount).arg(projCount).arg(workflowCount).arg(changeCount).arg(totalExported);

    // 保存Excel文件
    if (xlsx.saveAs(fileName)) {
        qDebug() << "Excel文件保存成功:" << fileName;
        return true;
    } else {
        return false;
    }
}

// 导出主表数据
void Principe_UpperLower::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("原理基本信息");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建原理基本信息工作表";
        return;
    }

    // 设置标题行样式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);

    // 设置标题行
    QStringList headers = {"原理ID", "原理名称", "作者", "图片路径", "定制公司",
                          "创建时间", "原理类型", "原理描述", "当前版本"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT principle_id, principle_name, author, image_path, company, "
                  "create_time, principle_type, principle_description, current_version "
                  "FROM upperlower_main_table WHERE status = 1 ORDER BY create_time DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("principle_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("principle_name").toString(), dataFormat);
            sheet->write(row, 3, query.value("author").toString(), dataFormat);
            sheet->write(row, 4, query.value("image_path").toString(), dataFormat);
            sheet->write(row, 5, query.value("company").toString(), dataFormat);
            sheet->write(row, 6, query.value("create_time").toString(), dataFormat);
            sheet->write(row, 7, query.value("principle_type").toString(), dataFormat);
            sheet->write(row, 8, query.value("principle_description").toString(), dataFormat);
            sheet->write(row, 9, query.value("current_version").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条原理基本信息";
    }
}

// 导出涉及模块数据
void Principe_UpperLower::exportModuleData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("涉及模块");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建涉及模块工作表";
        return;
    }

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QStringList headers = {"原理ID", "模块ID", "模块名称", "模块类型", "功能描述",
                          "关键信号", "接口类型", "模块状态", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    QSqlQuery query(db);
    QString sql = "SELECT principle_id, module_id, module_name, module_type, function_description, "
                  "key_signals, interface_type, module_status, remarks "
                  "FROM upperlower_module_table WHERE status = 1 ORDER BY principle_id, module_id";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("principle_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("module_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("module_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("module_type").toString(), dataFormat);
            sheet->write(row, 5, query.value("function_description").toString(), dataFormat);
            sheet->write(row, 6, query.value("key_signals").toString(), dataFormat);
            sheet->write(row, 7, query.value("interface_type").toString(), dataFormat);
            sheet->write(row, 8, query.value("module_status").toString(), dataFormat);
            sheet->write(row, 9, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条涉及模块数据";
    }
}

// 导出应用项目数据
void Principe_UpperLower::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("应用项目");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建应用项目工作表";
        return;
    }

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QStringList headers = {"原理ID", "项目ID", "项目名称", "项目编号", "项目描述",
                          "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    QSqlQuery query(db);
    QString sql = "SELECT principle_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, project_status, remarks "
                  "FROM upperlower_project_table ORDER BY principle_id, start_date DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("principle_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("project_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("project_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("project_code").toString(), dataFormat);
            sheet->write(row, 5, query.value("project_description").toString(), dataFormat);
            sheet->write(row, 6, query.value("customer_name").toString(), dataFormat);
            sheet->write(row, 7, query.value("project_location").toString(), dataFormat);
            sheet->write(row, 8, query.value("start_date").toString(), dataFormat);
            sheet->write(row, 9, query.value("end_date").toString(), dataFormat);
            sheet->write(row, 10, query.value("budget").toDouble(), dataFormat);
            sheet->write(row, 11, query.value("project_status").toString(), dataFormat);
            sheet->write(row, 12, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条应用项目数据";
    }
}

// 导出工作流程数据
void Principe_UpperLower::exportWorkflowData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("工作流程");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建工作流程工作表";
        return;
    }

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QStringList headers = {"原理ID", "步骤号", "流程阶段", "功能描述",
                          "执行主体", "关键数据/信号", "目标模块/接口", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    QSqlQuery query(db);
    QString sql = "SELECT principle_id, step_number, process_stage, function_description, "
                  "execution_subject, key_data_signals, target_module_interface, step_remarks "
                  "FROM upperlower_workflow_table ORDER BY principle_id, step_number";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("principle_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("step_number").toInt(), dataFormat);
            sheet->write(row, 3, query.value("process_stage").toString(), dataFormat);
            sheet->write(row, 4, query.value("function_description").toString(), dataFormat);
            sheet->write(row, 5, query.value("execution_subject").toString(), dataFormat);
            sheet->write(row, 6, query.value("key_data_signals").toString(), dataFormat);
            sheet->write(row, 7, query.value("target_module_interface").toString(), dataFormat);
            sheet->write(row, 8, query.value("step_remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条工作流程数据";
    }
}

// 导出更改记录数据
void Principe_UpperLower::exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("更改记录");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建更改记录工作表";
        return;
    }

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QStringList headers = {"原理ID", "版本号", "更改日期", "更改内容", "更改人",
                          "更改类型", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    QSqlQuery query(db);
    QString sql = "SELECT principle_id, version, change_date, change_content, change_author, "
                  "change_type, remarks "
                  "FROM upperlower_change_record_table ORDER BY principle_id, change_date DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("principle_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("version").toString(), dataFormat);
            sheet->write(row, 3, query.value("change_date").toString(), dataFormat);
            sheet->write(row, 4, query.value("change_content").toString(), dataFormat);
            sheet->write(row, 5, query.value("change_author").toString(), dataFormat);
            sheet->write(row, 6, query.value("change_type").toString(), dataFormat);
            sheet->write(row, 7, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条更改记录数据";
    }
}

// 下载模板按钮点击事件
void Principe_UpperLower::onDownloadTemplateClicked()
{
    QString defaultName = "上位机下位机工作原理数据导入模板.xlsx";
    QString fileName = QFileDialog::getSaveFileName(this, "保存模板文件",
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
                                                   "Excel文件 (*.xlsx)");
    if (fileName.isEmpty()) {
        return;
    }

    // 确保文件扩展名
    if (!fileName.endsWith(".xlsx", Qt::CaseInsensitive)) {
        fileName += ".xlsx";
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (createTemplateFile(fileName)) {
            showInfoMessage("下载成功", QString("模板文件已保存到: %1").arg(fileName));
        } else {
            showErrorMessage("下载失败", "模板文件创建失败！");
        }
    } catch (const std::exception& e) {
        showErrorMessage("创建异常", QString("创建模板文件时发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

// 创建模板文件
bool Principe_UpperLower::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    // 设置默认格式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(180, 180, 180));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QXlsx::Format exampleFormat;
    exampleFormat.setFontSize(10);
    exampleFormat.setFontItalic(true);
    exampleFormat.setPatternBackgroundColor(QColor(240, 240, 240));

    // 1. 创建原理基本信息工作表
    xlsx.addSheet("原理基本信息");
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList mainHeaders = {"原理ID", "原理名称", "作者", "图片路径", "定制公司",
                              "创建时间", "原理类型", "原理描述", "当前版本"};
    for (int col = 0; col < mainHeaders.size(); ++col) {
        if (mainSheet) {
            mainSheet->write(1, col + 1, mainHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 添加示例数据
    if (mainSheet) {
        mainSheet->write(2, 1, "PL001", exampleFormat);
        mainSheet->write(2, 2, "作动器闭环控制原理", exampleFormat);
        mainSheet->write(2, 3, "张三", exampleFormat);
        mainSheet->write(2, 4, "/images/principle/PL001.png", exampleFormat);
        mainSheet->write(2, 5, "示例公司", exampleFormat);
        mainSheet->write(2, 6, QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), exampleFormat);
        mainSheet->write(2, 7, "控制原理", exampleFormat);
        mainSheet->write(2, 8, "这是一个示例原理描述", exampleFormat);
        mainSheet->write(2, 9, "V1.0", exampleFormat);
    }

    // 2. 创建涉及模块工作表
    xlsx.addSheet("涉及模块");
    QXlsx::Worksheet *moduleSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList moduleHeaders = {"原理ID", "模块ID", "模块名称", "模块类型", "功能描述",
                                "关键信号", "接口类型", "模块状态", "备注"};
    for (int col = 0; col < moduleHeaders.size(); ++col) {
        if (moduleSheet) {
            moduleSheet->write(1, col + 1, moduleHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 添加示例数据
    if (moduleSheet) {
        moduleSheet->write(2, 1, "PL001", exampleFormat);
        moduleSheet->write(2, 2, "MOD001", exampleFormat);
        moduleSheet->write(2, 3, "主控模块", exampleFormat);
        moduleSheet->write(2, 4, "控制类", exampleFormat);
        moduleSheet->write(2, 5, "产生控制信号和受控正弦信号", exampleFormat);
        moduleSheet->write(2, 6, "受控正弦信号、控制指令", exampleFormat);
        moduleSheet->write(2, 7, "数字接口", exampleFormat);
        moduleSheet->write(2, 8, "正常", exampleFormat);
        moduleSheet->write(2, 9, "", exampleFormat);
    }

    // 3. 创建应用项目工作表
    xlsx.addSheet("应用项目");
    QXlsx::Worksheet *projSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList projHeaders = {"原理ID", "项目ID", "项目名称", "项目编号", "项目描述",
                              "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < projHeaders.size(); ++col) {
        if (projSheet) {
            projSheet->write(1, col + 1, projHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 添加示例数据
    if (projSheet) {
        projSheet->write(2, 1, "PL001", exampleFormat);
        projSheet->write(2, 2, "PROJ001", exampleFormat);
        projSheet->write(2, 3, "示例项目", exampleFormat);
        projSheet->write(2, 4, "PROJ-2023-001", exampleFormat);
        projSheet->write(2, 5, "这是一个示例项目", exampleFormat);
        projSheet->write(2, 6, "示例客户", exampleFormat);
        projSheet->write(2, 7, "北京", exampleFormat);
        projSheet->write(2, 8, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
        projSheet->write(2, 9, QDate::currentDate().addDays(30).toString("yyyy-MM-dd"), exampleFormat);
        projSheet->write(2, 10, 100000.0, exampleFormat);
        projSheet->write(2, 11, "进行中", exampleFormat);
        projSheet->write(2, 12, "示例备注", exampleFormat);
    }

    // 4. 创建工作流程工作表
    xlsx.addSheet("工作流程");
    QXlsx::Worksheet *workflowSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList workflowHeaders = {"原理ID", "步骤号", "流程阶段", "功能描述",
                                  "执行主体", "关键数据/信号", "目标模块/接口", "备注"};
    for (int col = 0; col < workflowHeaders.size(); ++col) {
        if (workflowSheet) {
            workflowSheet->write(1, col + 1, workflowHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 添加示例数据
    if (workflowSheet) {
        workflowSheet->write(2, 1, "PL001", exampleFormat);
        workflowSheet->write(2, 2, 1, exampleFormat);
        workflowSheet->write(2, 3, "指令下发", exampleFormat);
        workflowSheet->write(2, 4, "上位机下发测试命令、配置参数", exampleFormat);
        workflowSheet->write(2, 5, "上位机", exampleFormat);
        workflowSheet->write(2, 6, "控制指令、参数配置", exampleFormat);
        workflowSheet->write(2, 7, "控制器主控模块", exampleFormat);
        workflowSheet->write(2, 8, "", exampleFormat);
    }

    // 5. 创建更改记录工作表
    xlsx.addSheet("更改记录");
    QXlsx::Worksheet *changeSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList changeHeaders = {"原理ID", "版本号", "更改日期", "更改内容", "更改人",
                                "更改类型", "备注"};
    for (int col = 0; col < changeHeaders.size(); ++col) {
        if (changeSheet) {
            changeSheet->write(1, col + 1, changeHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 添加示例数据
    if (changeSheet) {
        changeSheet->write(2, 1, "PL001", exampleFormat);
        changeSheet->write(2, 2, "V1.0", exampleFormat);
        changeSheet->write(2, 3, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
        changeSheet->write(2, 4, "初始版本设计", exampleFormat);
        changeSheet->write(2, 5, "张三", exampleFormat);
        changeSheet->write(2, 6, "设计变更", exampleFormat);
        changeSheet->write(2, 7, "初始版本", exampleFormat);
    }

    // 保存模板文件
    if (xlsx.saveAs(fileName)) {
        qDebug() << "模板文件创建成功:" << fileName;
        return true;
    } else {
        return false;
    }
}

// 数据验证方法
bool Principe_UpperLower::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    // 检查必需的工作表
    if (!xlsx.sheet("原理基本信息")) {
        errorMsg = "Excel文件中缺少'原理基本信息'工作表！";
        return false;
    }

    // 检查原理基本信息表是否有数据
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("原理基本信息"));
    QString firstPrincipleId = safeReadString(mainSheet, 2, 1);
    if (firstPrincipleId.isEmpty()) {
        errorMsg = "原理基本信息表中没有数据！";
        return false;
    }

    // 检查原理ID格式
    if (!firstPrincipleId.startsWith("PL")) {
        errorMsg = "原理ID格式不正确，应以PL开头！";
        return false;
    }

    return true;
}

// 安全的单元格读取方法
QVariant Principe_UpperLower::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    return sheet->read(row, col);
}

QString Principe_UpperLower::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Principe_UpperLower::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    int result = value.toInt(&ok);
    return ok ? result : 1; // 默认值1
}

double Principe_UpperLower::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    double result = value.toDouble(&ok);
    return ok ? result : 0.0; // 默认值0.0
}

QDate Principe_UpperLower::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);

    // 尝试作为QDate读取
    if (value.canConvert<QDate>()) {
        return value.toDate();
    }

    // 尝试作为字符串解析
    QString dateStr = value.toString().trimmed();
    if (!dateStr.isEmpty()) {
        QDate date = QDate::fromString(dateStr, "yyyy-MM-dd");
        if (date.isValid()) return date;

        date = QDate::fromString(dateStr, "yyyy/MM/dd");
        if (date.isValid()) return date;

        // 尝试其他常见格式
        date = QDate::fromString(dateStr, "dd-MM-yyyy");
        if (date.isValid()) return date;
    }

    return QDate(); // 无效日期
}
