#include "Composition_Cabinet.h"
#include "ui_Composition_Cabinet.h"
#include "App_DBTableList.h"
#include "Cabinet_ProductComposition.h"
#include "Cabinet_ProjectApplication.h"
#include "Cabinet_ProductDetail.h"
#include "Cabinet_EditDialog.h"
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

static QString checkBoxChecked = QString::fromUtf8("选中");
static QString checkBoxUnchecked = QString::fromUtf8("未选中");

Composition_Cabinet::Composition_Cabinet(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Composition_Cabinet),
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
    connect(ui->importButton, &QPushButton::clicked, this, &Composition_Cabinet::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Composition_Cabinet::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Composition_Cabinet::onDownloadTemplateClicked);
}

Composition_Cabinet::~Composition_Cabinet()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    // 不要关闭数据库连接，让连接池管理
    // if (db.isOpen()) {
    //     db.close();
    // }

    delete model;
    delete ui;
}

void Composition_Cabinet::initForm()
{
    ui->Composition_TableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->Composition_TableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->Composition_TableView->setAlternatingRowColors(true);
    ui->Composition_TableView->horizontalHeader()->setStretchLastSection(true);
    ui->Composition_TableView->verticalHeader()->setDefaultSectionSize(60);
    ui->Composition_TableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Composition_Cabinet::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Composition_Cabinet::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Composition_Cabinet::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Composition_Cabinet::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Composition_Cabinet::onDeleteButtonClicked);

    // 设置搜索条件下拉框
    ui->searchConditionCombo->addItem("产品ID", "product_id");
    ui->searchConditionCombo->addItem("产品名称", "product_name");
    ui->searchConditionCombo->addItem("作者", "author");
    ui->searchConditionCombo->addItem("定制公司", "company");
    ui->searchConditionCombo->addItem("机柜类型", "cabinet_type");
    ui->searchConditionCombo->addItem("产品描述", "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Composition_Cabinet::onSelectAllClicked);
}

void Composition_Cabinet::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Composition_Cabinet::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Composition_Cabinet::onSubTableResetClicked);

    // 设置子表搜索类型
    ui->subTableSearchTypeCombo->addItem("产品组成", "composition");
    ui->subTableSearchTypeCombo->addItem("应用项目", "project");

    // 连接类型变化信号，动态更新字段下拉菜单
    connect(ui->subTableSearchTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                updateSubTableFields();
            });

    // 初始化字段下拉菜单
    updateSubTableFields();
}

void Composition_Cabinet::updateSubTableFields()
{
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    ui->subTableFieldCombo->clear();

    if (searchType == "composition") {
        // 产品组成表字段 - 严格按照要求的字段
        ui->subTableFieldCombo->addItem("产品配件", "component_name");
        ui->subTableFieldCombo->addItem("生产厂家", "supplier");
        ui->subTableFieldCombo->addItem("产品编号", "component_id");
        ui->subTableFieldCombo->addItem("备注", "description");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    } else if (searchType == "project") {
        // 应用项目表字段 - 严格按照要求的字段
        ui->subTableFieldCombo->addItem("项目", "project_name");
        ui->subTableFieldCombo->addItem("项目编号", "project_code");
        ui->subTableFieldCombo->addItem("项目描述", "project_description");
        ui->subTableFieldCombo->addItem("备注", "remarks");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    }
}

QString Composition_Cabinet::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "composition") {
        // 产品组成搜索 - 严格按照要求的字段
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND product_id IN ("
                            "SELECT DISTINCT product_id FROM cabinet_composition_table "
                            "WHERE (component_name LIKE '%%1%' OR supplier LIKE '%%1%' OR component_id LIKE '%%1%' OR description LIKE '%%1%') AND status = 1"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND product_id IN ("
                            "SELECT DISTINCT product_id FROM cabinet_composition_table "
                            "WHERE %1 LIKE '%%2%' AND status = 1"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        // 应用项目搜索 - 严格按照要求的字段
        if (field == "all") {
            condition = QString(
                            "WHERE status = 1 AND product_id IN ("
                            "SELECT DISTINCT product_id FROM cabinet_project_table "
                            "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' OR remarks LIKE '%%1%')"
                            ")"
                            ).arg(keyword);
        } else {
            condition = QString(
                            "WHERE status = 1 AND product_id IN ("
                            "SELECT DISTINCT product_id FROM cabinet_project_table "
                            "WHERE %1 LIKE '%%2%'"
                            ")"
                            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Composition_Cabinet::initDatabase()
{
    db = App_DBBase::getDatabase("Composition_Cabinet");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "数据库连接成功";
    }
}

void Composition_Cabinet::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getCompositionColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->Composition_TableView->setModel(model);

    QList<int> widths = App_DBTableList::getCompositionColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->Composition_TableView->setColumnWidth(i, widths.at(i));
    }
}

void Composition_Cabinet::initDelegate()
{
    // 第0列：复选框委托
    DbDelegate *delegate_checkbox = new DbDelegate(ui->Composition_TableView);
    delegate_checkbox->setObjectName("d_checkbox");
    delegate_checkbox->setDelegateType("QCheckBox");
    delegate_checkbox->setCheckBoxText(checkBoxChecked, checkBoxUnchecked);
    delegate_checkbox->setDelegateColumn(0);
    ui->Composition_TableView->setItemDelegateForColumn(0, delegate_checkbox);
    connect(delegate_checkbox, SIGNAL(valueChanged(QString)), this, SLOT(onValueChanged(QString)));
    delegates.append(delegate_checkbox);

    // 第1列：序号委托
    DbDelegate *delegate_serial = new DbDelegate(ui->Composition_TableView);
    delegate_serial->setSerialNumberColumn(1);
    delegate_serial->setShowSerialNumber(true);
    delegate_serial->setDelegateColumn(1);
    ui->Composition_TableView->setItemDelegateForColumn(1, delegate_serial);
    delegates.append(delegate_serial);

    // 第2-4,6,8,12列：文本委托（禁用编辑）
    for (int col : {2, 3, 4, 6, 8, 12}) {
        DbDelegate *delegate_text = new DbDelegate(ui->Composition_TableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->Composition_TableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第5列：图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->Composition_TableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(5);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->Composition_TableView->setItemDelegateForColumn(5, delegate_image);
    delegates.append(delegate_image);

    // 第7列：日期时间委托（禁用编辑）
    DbDelegate *delegate_datetime = new DbDelegate(ui->Composition_TableView);
    delegate_datetime->setDelegateType("QDateTimeEdit");
    delegate_datetime->setDelegateEnable(false);
    delegate_datetime->setDelegateColumn(7);
    ui->Composition_TableView->setItemDelegateForColumn(7, delegate_datetime);
    delegates.append(delegate_datetime);

    // 第9列：产品组成按钮
    DbDelegate *delegate_composition = new DbDelegate(ui->Composition_TableView);
    delegate_composition->setDelegateType("QPushButton");
    delegate_composition->setDelegateColumn(9);
    ui->Composition_TableView->setItemDelegateForColumn(9, delegate_composition);
    connect(delegate_composition, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_composition);

    // 第10列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->Composition_TableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(10);
    ui->Composition_TableView->setItemDelegateForColumn(10, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第11列：产品详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->Composition_TableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(11);
    ui->Composition_TableView->setItemDelegateForColumn(11, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第13列：操作按钮
    DbDelegate *delegate_operation = new DbDelegate(ui->Composition_TableView);
    delegate_operation->setDelegateType("QPushButton");
    delegate_operation->setDelegateColumn(13);
    ui->Composition_TableView->setItemDelegateForColumn(13, delegate_operation);
    connect(delegate_operation, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_operation);
}

void Composition_Cabinet::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    int column = index.column();
    int row = index.row();

    QString productId = model->item(row, 2)->text();
    QString productName = model->item(row, 3)->text();

    QString buttonName;
    switch (column) {
    case 9: buttonName = "产品组成"; break;
    case 10: buttonName = "应用项目"; break;
    case 11: buttonName = "产品详情"; break;
    case 13: buttonName = "操作"; break;
    default: buttonName = "未知";
    }

    switch (column) {
    case 9:
    {
        Cabinet_ProductComposition *dialog = new Cabinet_ProductComposition(productId, productName, this);
        dialog->show();
    }
    break;
    case 10:
    {
        Cabinet_ProjectApplication *dialog = new Cabinet_ProjectApplication(productId, productName, this);
        dialog->show();
    }
    break;
    case 11:
    {
        Cabinet_ProductDetail *dialog = new Cabinet_ProductDetail(productId, productName, this);
        dialog->show();
    }
    break;
    case 13:
    {
        Cabinet_EditDialog *dialog = new Cabinet_EditDialog(productId, productName, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "产品信息已更新:" + productId);
            ui->Composition_TableView->viewport()->update();
        }
    }
    break;
    }
}

void Composition_Cabinet::onValueChanged(const QString &value)
{
    QModelIndex index = ui->Composition_TableView->currentIndex();
    if (index.column() == 0) {
        QString status = (value == checkBoxChecked) ? "选中" : "未选中";

        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Composition_Cabinet::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Composition_Cabinet::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = "SELECT product_id, product_name, author, image_path, company, "
                  "create_time, cabinet_type, description, current_version "
                  "FROM cabinet_main_table " + whereClause + " ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        showErrorMessage("查询错误", "查询产品数据失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        model->setItem(row, 0, new QStandardItem(checkBoxUnchecked));
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        QString productId = query.value("product_id").toString();
        model->setItem(row, 2, new QStandardItem(productId));

        QString productName = query.value("product_name").toString();
        model->setItem(row, 3, new QStandardItem(productName));

        model->setItem(row, 4, new QStandardItem(query.value("author").toString()));

        // 第5列：产品图片路径 - 将数据库中的相对路径转换为绝对路径
        QString dbImagePath = query.value("image_path").toString();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            // 将数据库中的相对路径转换为绝对路径
            imagePath = QApplication::applicationDirPath() + dbImagePath;

            // 检查文件是否存在
            if (!QFile::exists(imagePath)) {
                imagePath = ""; // 如果文件不存在，清空路径
            }
        }

        // 如果数据库路径无效，尝试从其他位置查找图片
        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(productId, productName);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
        model->setItem(row, 5, imageItem);

        model->setItem(row, 6, new QStandardItem(query.value("company").toString()));

        QDateTime createTime = query.value("create_time").toDateTime();
        model->setItem(row, 7, new QStandardItem(createTime.toString("yyyy-MM-dd HH:mm:ss")));

        model->setItem(row, 8, new QStandardItem(query.value("cabinet_type").toString()));
        model->setItem(row, 9, new QStandardItem("查看"));
        model->setItem(row, 10, new QStandardItem("查看"));
        model->setItem(row, 11, new QStandardItem("详细内容"));
        model->setItem(row, 12, new QStandardItem(query.value("description").toString()));
        model->setItem(row, 13, new QStandardItem("编辑"));

        setItemAlignment(row);
        row++;
    }

    if (row == 0) {
        showInfoMessage("数据提示", "数据库中没有产品数据，请先添加产品信息");
    }

    // 更新选中计数
    ui->selectedCountLabel->setText("已选中: 0 项");
    ui->selectAllCheckBox->setChecked(false);
}

QString Composition_Cabinet::findImageFromOtherLocations(const QString &productId, const QString &productName)
{
    // 首先尝试从 images 目录查找
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按产品ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(productId, Qt::CaseInsensitive) == 0) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按产品ID包含匹配
        for (const QString &file : files) {
            if (file.contains(productId, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按产品名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(productName, Qt::CaseInsensitive)) {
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

        // 尝试按产品ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(productId, Qt::CaseInsensitive) == 0) {
                return binDir.absoluteFilePath(file);
            }
        }

        // 尝试按产品ID包含匹配
        for (const QString &file : files) {
            if (file.contains(productId, Qt::CaseInsensitive)) {
                return binDir.absoluteFilePath(file);
            }
        }

        // 尝试按产品名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(productName, Qt::CaseInsensitive)) {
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

void Composition_Cabinet::setItemAlignment(int row)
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

// 新增方法实现
void Composition_Cabinet::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Composition_Cabinet::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    ui->searchConditionCombo->setCurrentIndex(0);
    loadDataFromDatabase();
}

void Composition_Cabinet::onAddButtonClicked()
{
    // 创建新的产品编辑对话框，产品ID为空表示新增
    Cabinet_EditDialog *dialog = new Cabinet_EditDialog("", "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        // 刷新表格显示新数据
        loadDataFromDatabase();
    }
}

void Composition_Cabinet::onDeleteButtonClicked()
{
    deleteSelectedProducts();
}

void Composition_Cabinet::onSelectAllClicked(bool checked)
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

void Composition_Cabinet::onSubTableSearchClicked()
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

    if (searchType == "composition") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM cabinet_composition_table WHERE (component_name LIKE '%%1%' OR supplier LIKE '%%1%' OR component_id LIKE '%%1%' OR description LIKE '%%1%') AND status = 1").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM cabinet_composition_table WHERE %1 LIKE '%%2%' AND status = 1").arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM cabinet_project_table WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' OR remarks LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM cabinet_project_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
        }
    }

    if (!testSql.isEmpty()) {
        QSqlQuery testQuery(db);
        if (testQuery.exec(testSql) && testQuery.next()) {
            int count = testQuery.value(0).toInt();
            if (count == 0) {
                showInfoMessage("检索结果", "未找到匹配的产品数据");
            }
        } else {
            showErrorMessage("查询错误", "子表查询失败: " + testQuery.lastError().text());
        }
    }

    loadDataFromDatabase(condition);
}

void Composition_Cabinet::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    ui->subTableSearchTypeCombo->setCurrentIndex(0);
    updateSubTableFields(); // 重置字段下拉菜单
    loadDataFromDatabase();
}

void Composition_Cabinet::deleteSelectedProducts()
{
    QList<QString> selectedIds = getSelectedProductIds();
    if (selectedIds.isEmpty()) {
        showInfoMessage("删除产品", "请先选择要删除的产品！");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认删除",
                                  QString("确定要永久删除选中的 %1 个产品吗？此操作不可恢复！").arg(selectedIds.size()),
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
        for (const QString &productId : selectedIds) {
            // 先删除关联的子表记录，避免外键约束错误
            QSqlQuery query(db);

            // 删除产品组成记录
            QString deleteCompositionSql = "DELETE FROM cabinet_composition_table WHERE product_id = ?";
            query.prepare(deleteCompositionSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除产品组成记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除应用项目记录
            QString deleteProjectSql = "DELETE FROM cabinet_project_table WHERE product_id = ?";
            query.prepare(deleteProjectSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除应用项目记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除产品详情记录
            QString deleteDetailSql = "DELETE FROM cabinet_detail_table WHERE product_id = ?";
            query.prepare(deleteDetailSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除产品详情记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除更改记录
            QString deleteChangeSql = "DELETE FROM cabinet_change_record_table WHERE product_id = ?";
            query.prepare(deleteChangeSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除更改记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 最后删除主表记录
            QString deleteMainSql = "DELETE FROM cabinet_main_table WHERE product_id = ?";
            query.prepare(deleteMainSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除主表记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }
        }
    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("删除过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("删除成功", QString("成功永久删除 %1 个产品").arg(selectedIds.size()));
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

void Composition_Cabinet::refreshTable()
{
    loadDataFromDatabase();
}

QString Composition_Cabinet::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    return QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
}

int Composition_Cabinet::getSelectedCount()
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

QList<QString> Composition_Cabinet::getSelectedProductIds()
{
    QList<QString> selectedIds;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item && item->text() == checkBoxChecked) {
            QString productId = model->item(row, 2)->text();
            selectedIds.append(productId);
        }
    }
    return selectedIds;
}

// 新增辅助方法
bool Composition_Cabinet::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Composition_Cabinet::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Composition_Cabinet::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

// 导入Excel按钮点击事件
void Composition_Cabinet::onImportExcelClicked()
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
bool Composition_Cabinet::importFromExcel(const QString &fileName)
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
        int mainCount = 0, compCount = 0, projCount = 0, detailCount = 0, changeCount = 0;

        // 按顺序导入各个表的数据
        if (!importMainTableData(xlsx, db, query, mainCount)) {
            success = false;
        } else {
            totalImported += mainCount;
        }

        if (success && !importCompositionData(xlsx, db, query, compCount)) {
            success = false;
        } else {
            totalImported += compCount;
        }

        if (success && !importProjectData(xlsx, db, query, projCount)) {
            success = false;
        } else {
            totalImported += projCount;
        }

        if (success && !importDetailData(xlsx, db, query, detailCount)) {
            success = false;
        } else {
            totalImported += detailCount;
        }

        if (success && !importChangeRecordData(xlsx, db, query, changeCount)) {
            success = false;
        } else {
            totalImported += changeCount;
        }

        qDebug() << QString("导入统计 - 产品:%1, 组件:%2, 项目:%3, 详情:%4, 记录:%5, 总计:%6")
                    .arg(mainCount).arg(compCount).arg(projCount).arg(detailCount).arg(changeCount).arg(totalImported);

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
bool Composition_Cabinet::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("产品基本信息"));
    if (!sheet) {
        showErrorMessage("数据错误", "Excel文件中缺少'产品基本信息'工作表！");
        return false;
    }

    int row = 2; // 从第2行开始（第1行是标题）
    importedCount = 0;

    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) {
            break; // 空行表示数据结束
        }

        // 验证产品ID格式
        if (!productId.startsWith("PID")) {
            showErrorMessage("数据错误", QString("第%1行: 产品ID格式不正确，应以PID开头").arg(row));
            return false;
        }

        QString productName = safeReadString(sheet, row, 2);
        if (productName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 产品名称不能为空").arg(row));
            return false;
        }

        // 检查产品ID是否已存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查产品ID失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            // 更新现有记录
            sql = "UPDATE cabinet_main_table SET "
                  "product_name = ?, author = ?, image_path = ?, company = ?, "
                  "cabinet_type = ?, description = ?, current_version = ?, status = 1, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ?";
        } else {
            // 插入新记录
            sql = "INSERT INTO cabinet_main_table "
                  "(product_id, product_name, author, image_path, company, "
                  "cabinet_type, description, current_version, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(productName);
            query.addBindValue(safeReadString(sheet, row, 3)); // author
            query.addBindValue(safeReadString(sheet, row, 4)); // image_path
            query.addBindValue(safeReadString(sheet, row, 5)); // company
            query.addBindValue(safeReadString(sheet, row, 6)); // cabinet_type
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // current_version
            query.addBindValue(productId);
        } else {
            query.addBindValue(productId);
            query.addBindValue(productName);
            query.addBindValue(safeReadString(sheet, row, 3)); // author
            query.addBindValue(safeReadString(sheet, row, 4)); // image_path
            query.addBindValue(safeReadString(sheet, row, 5)); // company
            query.addBindValue(safeReadString(sheet, row, 6)); // cabinet_type
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // current_version
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入产品 '%2' 失败: %3")
                           .arg(row).arg(productId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条产品基本信息";
    return true;
}

// 导入产品组成数据
bool Composition_Cabinet::importCompositionData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("产品组成"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'产品组成'工作表，跳过导入";
        return true; // 这个工作表是可选的
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        QString componentId = safeReadString(sheet, row, 2);

        if (productId.isEmpty() || componentId.isEmpty()) {
            break;
        }

        // 验证产品是否存在
        QString checkProductSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ? AND status = 1";
        query.prepare(checkProductSql);
        query.addBindValue(productId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查产品失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 产品ID '%2' 不存在，请先导入产品基本信息").arg(row).arg(productId));
            return false;
        }

        QString componentName = safeReadString(sheet, row, 3);
        if (componentName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 组件名称不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_composition_table WHERE product_id = ? AND component_id = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(componentId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查组件记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE cabinet_composition_table SET "
                  "component_name = ?, model_spec = ?, quantity = ?, unit = ?, "
                  "description = ?, supplier = ?, price = ?, status = 1, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ? AND component_id = ?";
        } else {
            sql = "INSERT INTO cabinet_composition_table "
                  "(product_id, component_id, component_name, model_spec, quantity, "
                  "unit, description, supplier, price, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(componentName);
            query.addBindValue(safeReadString(sheet, row, 4)); // model_spec
            query.addBindValue(safeReadInt(sheet, row, 5));    // quantity
            query.addBindValue(safeReadString(sheet, row, 6)); // unit
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // supplier
            query.addBindValue(safeReadDouble(sheet, row, 9)); // price
            query.addBindValue(productId);
            query.addBindValue(componentId);
        } else {
            query.addBindValue(productId);
            query.addBindValue(componentId);
            query.addBindValue(componentName);
            query.addBindValue(safeReadString(sheet, row, 4)); // model_spec
            query.addBindValue(safeReadInt(sheet, row, 5));    // quantity
            query.addBindValue(safeReadString(sheet, row, 6)); // unit
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // supplier
            query.addBindValue(safeReadDouble(sheet, row, 9)); // price
        }

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入组件 '%2' 失败: %3")
                           .arg(row).arg(componentId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条产品组成数据";
    return true;
}

// 导入应用项目数据
bool Composition_Cabinet::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("应用项目"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'应用项目'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        QString projectId = safeReadString(sheet, row, 2);

        if (productId.isEmpty() || projectId.isEmpty()) {
            break;
        }

        // 验证产品是否存在
        QString checkProductSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ? AND status = 1";
        query.prepare(checkProductSql);
        query.addBindValue(productId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查产品失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 产品ID '%2' 不存在").arg(row).arg(productId));
            return false;
        }

        QString projectName = safeReadString(sheet, row, 3);
        if (projectName.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 项目名称不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_project_table WHERE product_id = ? AND project_id = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(projectId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查项目记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE cabinet_project_table SET "
                  "project_name = ?, project_code = ?, project_description = ?, customer_name = ?, "
                  "project_location = ?, start_date = ?, end_date = ?, budget = ?, status = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ? AND project_id = ?";
        } else {
            sql = "INSERT INTO cabinet_project_table "
                  "(product_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, status, remarks) "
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
            query.addBindValue(startDate.isValid() ? startDate.toString("yyyy-MM-dd") : QVariant());
            query.addBindValue(endDate.isValid() ? endDate.toString("yyyy-MM-dd") : QVariant());
            query.addBindValue(safeReadDouble(sheet, row, 9)); // budget
            query.addBindValue(safeReadString(sheet, row, 10)); // status
            query.addBindValue(safeReadString(sheet, row, 11)); // remarks
            query.addBindValue(productId);
            query.addBindValue(projectId);
        } else {
            query.addBindValue(productId);
            query.addBindValue(projectId);
            query.addBindValue(projectName);
            query.addBindValue(safeReadString(sheet, row, 4)); // project_code
            query.addBindValue(safeReadString(sheet, row, 5)); // project_description
            query.addBindValue(safeReadString(sheet, row, 6)); // customer_name
            query.addBindValue(safeReadString(sheet, row, 7)); // project_location
            query.addBindValue(startDate.isValid() ? startDate.toString("yyyy-MM-dd") : QVariant());
            query.addBindValue(endDate.isValid() ? endDate.toString("yyyy-MM-dd") : QVariant());
            query.addBindValue(safeReadDouble(sheet, row, 9)); // budget
            query.addBindValue(safeReadString(sheet, row, 10)); // status
            query.addBindValue(safeReadString(sheet, row, 11)); // remarks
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

// 导入产品详情数据
bool Composition_Cabinet::importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("产品详情"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'产品详情'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) {
            break;
        }

        // 验证产品是否存在
        QString checkProductSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ? AND status = 1";
        query.prepare(checkProductSql);
        query.addBindValue(productId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查产品失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 产品ID '%2' 不存在").arg(row).arg(productId));
            return false;
        }

        // 使用INSERT OR REPLACE来处理插入和更新
        QString sql = "INSERT OR REPLACE INTO cabinet_detail_table "
                      "(product_id, technical_parameters, design_features, "
                      "application_scenarios, maintenance_info, safety_requirements, "
                      "installation_guide, operation_manual, updated_at) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, CURRENT_TIMESTAMP)";

        query.prepare(sql);
        query.addBindValue(productId);
        query.addBindValue(safeReadString(sheet, row, 2)); // technical_parameters
        query.addBindValue(safeReadString(sheet, row, 3)); // design_features
        query.addBindValue(safeReadString(sheet, row, 4)); // application_scenarios
        query.addBindValue(safeReadString(sheet, row, 5)); // maintenance_info
        query.addBindValue(safeReadString(sheet, row, 6)); // safety_requirements
        query.addBindValue(safeReadString(sheet, row, 7)); // installation_guide
        query.addBindValue(safeReadString(sheet, row, 8)); // operation_manual

        if (!query.exec()) {
            showErrorMessage("导入失败",
                           QString("第%1行: 导入产品详情失败: %2")
                           .arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条产品详情数据";
    return true;
}

// 导入更改记录数据
bool Composition_Cabinet::importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("更改记录"));
    if (!sheet) {
        qDebug() << "Excel文件中没有'更改记录'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        QString version = safeReadString(sheet, row, 2);

        if (productId.isEmpty() || version.isEmpty()) {
            break;
        }

        // 验证产品是否存在
        QString checkProductSql = "SELECT COUNT(*) FROM cabinet_main_table WHERE product_id = ? AND status = 1";
        query.prepare(checkProductSql);
        query.addBindValue(productId);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查产品失败: " + query.lastError().text());
            return false;
        }

        query.next();
        if (query.value(0).toInt() == 0) {
            showErrorMessage("数据错误",
                           QString("第%1行: 产品ID '%2' 不存在").arg(row).arg(productId));
            return false;
        }

        QString changeContent = safeReadString(sheet, row, 4);
        if (changeContent.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 更改内容不能为空").arg(row));
            return false;
        }

        QString changeAuthor = safeReadString(sheet, row, 5);
        if (changeAuthor.isEmpty()) {
            showErrorMessage("数据错误", QString("第%1行: 更改人不能为空").arg(row));
            return false;
        }

        // 检查记录是否已存在
        QString checkSql = "SELECT COUNT(*) FROM cabinet_change_record_table WHERE product_id = ? AND version = ?";
        query.prepare(checkSql);
        query.addBindValue(productId);
        query.addBindValue(version);

        if (!query.exec()) {
            showErrorMessage("数据库错误", "检查更改记录失败: " + query.lastError().text());
            return false;
        }

        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE cabinet_change_record_table SET "
                  "change_date = ?, change_content = ?, change_author = ?, change_type = ?, remarks = ?, "
                  "updated_at = CURRENT_TIMESTAMP "
                  "WHERE product_id = ? AND version = ?";
        } else {
            sql = "INSERT INTO cabinet_change_record_table "
                  "(product_id, version, change_date, change_content, change_author, change_type, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        QDate changeDate = safeReadDate(sheet, row, 3);

        if (exists) {
            query.addBindValue(changeDate.isValid() ? changeDate.toString("yyyy-MM-dd") : QDate::currentDate().toString("yyyy-MM-dd"));
            query.addBindValue(changeContent);
            query.addBindValue(changeAuthor);
            query.addBindValue(safeReadString(sheet, row, 6)); // change_type
            query.addBindValue(safeReadString(sheet, row, 7)); // remarks
            query.addBindValue(productId);
            query.addBindValue(version);
        } else {
            query.addBindValue(productId);
            query.addBindValue(version);
            query.addBindValue(changeDate.isValid() ? changeDate.toString("yyyy-MM-dd") : QDate::currentDate().toString("yyyy-MM-dd"));
            query.addBindValue(changeContent);
            query.addBindValue(changeAuthor);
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
void Composition_Cabinet::onExportExcelClicked()
{
    QString defaultName = QString("机柜产品数据_%1.xlsx").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, "导出Excel文件",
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
            showInfoMessage("导出成功", QString("数据已成功导出到: %1").arg(fileName));
        } else {
            showErrorMessage("导出失败", "数据导出失败！");
        }
    } catch (const std::exception& e) {
        showErrorMessage("导出异常", QString("导出过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

// 导出Excel主函数
bool Composition_Cabinet::exportToExcel(const QString &fileName)
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    QXlsx::Document xlsx;

    int totalExported = 0;
    int mainCount = 0, compCount = 0, projCount = 0, detailCount = 0, changeCount = 0;

    // 导出各个表的数据
    exportMainTableData(xlsx, mainCount);
    exportCompositionData(xlsx, compCount);
    exportProjectData(xlsx, projCount);
    exportDetailData(xlsx, detailCount);
    exportChangeRecordData(xlsx, changeCount);

    totalExported = mainCount + compCount + projCount + detailCount + changeCount;

    // 保存文件
    if (xlsx.saveAs(fileName)) {
        qDebug() << QString("导出统计 - 产品:%1, 组件:%2, 项目:%3, 详情:%4, 记录:%5, 总计:%6")
                    .arg(mainCount).arg(compCount).arg(projCount).arg(detailCount).arg(changeCount).arg(totalExported);
        qDebug() << "Excel文件保存成功:" << fileName;
        return true;
    } else {
        showErrorMessage("保存失败", "无法保存Excel文件！");
        return false;
    }
}

// 导出主表数据 - 移除自动筛选版本
void Composition_Cabinet::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("产品基本信息");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建产品基本信息工作表";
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
    QStringList headers = {"产品ID", "产品名称", "作者", "图片路径", "定制公司",
                          "创建时间", "机柜类型", "产品描述", "当前版本"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        // 使用Document的setColumnWidth
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT product_id, product_name, author, image_path, company, "
                  "create_time, cabinet_type, description, current_version "
                  "FROM cabinet_main_table WHERE status = 1 ORDER BY create_time DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("product_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("product_name").toString(), dataFormat);
            sheet->write(row, 3, query.value("author").toString(), dataFormat);
            sheet->write(row, 4, query.value("image_path").toString(), dataFormat);
            sheet->write(row, 5, query.value("company").toString(), dataFormat);
            sheet->write(row, 6, query.value("create_time").toString(), dataFormat);
            sheet->write(row, 7, query.value("cabinet_type").toString(), dataFormat);
            sheet->write(row, 8, query.value("description").toString(), dataFormat);
            sheet->write(row, 9, query.value("current_version").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条产品基本信息";

        // 完全移除setAutoFilter调用
        // 这个版本的QXlsx不支持自动筛选功能
    }
}

// 导出产品组成数据 - 移除自动筛选版本
void Composition_Cabinet::exportCompositionData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("产品组成");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建产品组成工作表";
        return;
    }

    // 设置标题行样式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // 设置标题行
    QStringList headers = {"产品ID", "组件ID", "组件名称", "型号规格", "数量",
                          "单位", "描述", "供应商", "价格"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT product_id, component_id, component_name, model_spec, quantity, "
                  "unit, description, supplier, price "
                  "FROM cabinet_composition_table WHERE status = 1 ORDER BY product_id, component_id";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("product_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("component_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("component_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("model_spec").toString(), dataFormat);
            sheet->write(row, 5, query.value("quantity").toInt(), dataFormat);
            sheet->write(row, 6, query.value("unit").toString(), dataFormat);
            sheet->write(row, 7, query.value("description").toString(), dataFormat);
            sheet->write(row, 8, query.value("supplier").toString(), dataFormat);
            sheet->write(row, 9, query.value("price").toDouble(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条产品组成数据";

        // 完全移除setAutoFilter调用
    }
}

// 导出应用项目数据 - 移除自动筛选版本
void Composition_Cabinet::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("应用项目");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建应用项目工作表";
        return;
    }

    // 设置标题行样式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // 设置标题行
    QStringList headers = {"产品ID", "项目ID", "项目名称", "项目编号", "项目描述",
                          "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT product_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, status, remarks "
                  "FROM cabinet_project_table ORDER BY product_id, start_date DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("product_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("project_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("project_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("project_code").toString(), dataFormat);
            sheet->write(row, 5, query.value("project_description").toString(), dataFormat);
            sheet->write(row, 6, query.value("customer_name").toString(), dataFormat);
            sheet->write(row, 7, query.value("project_location").toString(), dataFormat);
            sheet->write(row, 8, query.value("start_date").toString(), dataFormat);
            sheet->write(row, 9, query.value("end_date").toString(), dataFormat);
            sheet->write(row, 10, query.value("budget").toDouble(), dataFormat);
            sheet->write(row, 11, query.value("status").toString(), dataFormat);
            sheet->write(row, 12, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条应用项目数据";

        // 完全移除setAutoFilter调用
    }
}

// 导出产品详情数据 - 移除自动筛选版本
void Composition_Cabinet::exportDetailData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("产品详情");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建产品详情工作表";
        return;
    }

    // 设置标题行样式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // 设置标题行
    QStringList headers = {"产品ID", "技术参数", "设计特点", "应用场景", "维护信息",
                          "安全要求", "安装指南", "操作手册"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 20);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT product_id, technical_parameters, design_features, "
                  "application_scenarios, maintenance_info, safety_requirements, "
                  "installation_guide, operation_manual "
                  "FROM cabinet_detail_table ORDER BY product_id";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("product_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("technical_parameters").toString(), dataFormat);
            sheet->write(row, 3, query.value("design_features").toString(), dataFormat);
            sheet->write(row, 4, query.value("application_scenarios").toString(), dataFormat);
            sheet->write(row, 5, query.value("maintenance_info").toString(), dataFormat);
            sheet->write(row, 6, query.value("safety_requirements").toString(), dataFormat);
            sheet->write(row, 7, query.value("installation_guide").toString(), dataFormat);
            sheet->write(row, 8, query.value("operation_manual").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
        qDebug() << "导出" << exportedCount << "条产品详情数据";

        // 完全移除setAutoFilter调用
    }
}

// 导出更改记录数据 - 移除自动筛选版本
void Composition_Cabinet::exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("更改记录");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    if (!sheet) {
        qDebug() << "无法创建更改记录工作表";
        return;
    }

    // 设置标题行样式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // 设置标题行
    QStringList headers = {"产品ID", "版本号", "更改日期", "更改内容", "更改人",
                          "更改类型", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 查询数据
    QSqlQuery query(db);
    QString sql = "SELECT product_id, version, change_date, change_content, change_author, "
                  "change_type, remarks "
                  "FROM cabinet_change_record_table ORDER BY product_id, change_date DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("product_id").toString(), dataFormat);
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

        // 完全移除setAutoFilter调用
    }
}

// 下载模板按钮点击事件
void Composition_Cabinet::onDownloadTemplateClicked()
{
    QString defaultName = "机柜产品数据导入模板.xlsx";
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

// 创建模板文件 - 移除自动筛选版本
bool Composition_Cabinet::createTemplateFile(const QString &fileName)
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

    // 1. 创建产品基本信息工作表
    xlsx.addSheet("产品基本信息");
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList mainHeaders = {"产品ID", "产品名称", "作者", "图片路径", "定制公司",
                              "创建时间", "机柜类型", "产品描述", "当前版本"};
    for (int col = 0; col < mainHeaders.size(); ++col) {
        if (mainSheet) {
            mainSheet->write(1, col + 1, mainHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 添加示例数据
    if (mainSheet) {
        mainSheet->write(2, 1, "PID10001", exampleFormat);
        mainSheet->write(2, 2, "智能机柜示例", exampleFormat);
        mainSheet->write(2, 3, "张三", exampleFormat);
        mainSheet->write(2, 4, "/images/cabinet1.jpg", exampleFormat);
        mainSheet->write(2, 5, "示例公司", exampleFormat);
        mainSheet->write(2, 6, QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), exampleFormat);
        mainSheet->write(2, 7, "网络机柜", exampleFormat);
        mainSheet->write(2, 8, "这是一个示例产品描述", exampleFormat);
        mainSheet->write(2, 9, "V1.0", exampleFormat);
    }

    // 2. 创建产品组成工作表
    xlsx.addSheet("产品组成");
    QXlsx::Worksheet *compSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList compHeaders = {"产品ID", "组件ID", "组件名称", "型号规格", "数量",
                              "单位", "描述", "供应商", "价格"};
    for (int col = 0; col < compHeaders.size(); ++col) {
        if (compSheet) {
            compSheet->write(1, col + 1, compHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 添加示例数据
    if (compSheet) {
        compSheet->write(2, 1, "PID10001", exampleFormat);
        compSheet->write(2, 2, "COMP001", exampleFormat);
        compSheet->write(2, 3, "机柜主体", exampleFormat);
        compSheet->write(2, 4, "标准19英寸42U", exampleFormat);
        compSheet->write(2, 5, 1, exampleFormat);
        compSheet->write(2, 6, "台", exampleFormat);
        compSheet->write(2, 7, "主体结构", exampleFormat);
        compSheet->write(2, 8, "机柜制造有限公司", exampleFormat);
        compSheet->write(2, 9, 0.0, exampleFormat);
    }

    // 3. 创建应用项目工作表
    xlsx.addSheet("应用项目");
    QXlsx::Worksheet *projSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList projHeaders = {"产品ID", "项目ID", "项目名称", "项目编号", "项目描述",
                              "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < projHeaders.size(); ++col) {
        if (projSheet) {
            projSheet->write(1, col + 1, projHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    // 添加示例数据
    if (projSheet) {
        projSheet->write(2, 1, "PID10001", exampleFormat);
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

    // 4. 创建产品详情工作表
    xlsx.addSheet("产品详情");
    QXlsx::Worksheet *detailSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList detailHeaders = {"产品ID", "技术参数", "设计特点", "应用场景", "维护信息",
                                "安全要求", "安装指南", "操作手册"};
    for (int col = 0; col < detailHeaders.size(); ++col) {
        if (detailSheet) {
            detailSheet->write(1, col + 1, detailHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 20);
    }

    // 添加示例数据
    if (detailSheet) {
        detailSheet->write(2, 1, "PID10001", exampleFormat);
        detailSheet->write(2, 2, "尺寸：600×1000×2000mm\n材质：优质冷轧钢板", exampleFormat);
        detailSheet->write(2, 3, "模块化设计，便于维护和升级", exampleFormat);
        detailSheet->write(2, 4, "数据中心基础设施\n工业自动化控制系统", exampleFormat);
        detailSheet->write(2, 5, "定期检查，保持清洁", exampleFormat);
        detailSheet->write(2, 6, "符合国家安全标准", exampleFormat);
        detailSheet->write(2, 7, "按照安装手册逐步操作", exampleFormat);
        detailSheet->write(2, 8, "详细的操作步骤说明", exampleFormat);
    }

    // 5. 创建更改记录工作表
    xlsx.addSheet("更改记录");
    QXlsx::Worksheet *changeSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList changeHeaders = {"产品ID", "版本号", "更改日期", "更改内容", "更改人",
                                "更改类型", "备注"};
    for (int col = 0; col < changeHeaders.size(); ++col) {
        if (changeSheet) {
            changeSheet->write(1, col + 1, changeHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 添加示例数据
    if (changeSheet) {
        changeSheet->write(2, 1, "PID10001", exampleFormat);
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
bool Composition_Cabinet::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    // 检查必需的工作表
    if (!xlsx.sheet("产品基本信息")) {
        errorMsg = "Excel文件中缺少'产品基本信息'工作表！";
        return false;
    }

    // 检查产品基本信息表是否有数据
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet("产品基本信息"));
    QString firstProductId = safeReadString(mainSheet, 2, 1);
    if (firstProductId.isEmpty()) {
        errorMsg = "产品基本信息表中没有数据！";
        return false;
    }

    // 检查产品ID格式
    if (!firstProductId.startsWith("PID")) {
        errorMsg = "产品ID格式不正确，应以PID开头！";
        return false;
    }

    return true;
}

// 安全的单元格读取方法
QVariant Composition_Cabinet::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    return sheet->read(row, col);
}

QString Composition_Cabinet::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Composition_Cabinet::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    int result = value.toInt(&ok);
    return ok ? result : 1; // 默认值1
}

double Composition_Cabinet::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    double result = value.toDouble(&ok);
    return ok ? result : 0.0; // 默认值0.0
}

QDate Composition_Cabinet::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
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

// 生成新的产品ID
QString Composition_Cabinet::generateNewProductId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("PID%1").arg(timestamp);
}
