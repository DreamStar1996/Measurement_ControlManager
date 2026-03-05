#include "Composition_Industrial.h"
#include "ui_Composition_Industrial.h"
#include "App_DBTableList.h"
#include "Industrial_ProductComposition.h"
#include "Industrial_ProjectApplication.h"
#include "Industrial_ProductDetail.h"
#include "Industrial_EditDialog.h"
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

Composition_Industrial::Composition_Industrial(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Composition_Industrial),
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
    connect(ui->importButton, &QPushButton::clicked, this, &Composition_Industrial::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Composition_Industrial::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Composition_Industrial::onDownloadTemplateClicked);
}

Composition_Industrial::~Composition_Industrial()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    delete model;
    delete ui;
}

void Composition_Industrial::initForm()
{
    ui->Industrial_TableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->Industrial_TableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->Industrial_TableView->setAlternatingRowColors(true);
    ui->Industrial_TableView->horizontalHeader()->setStretchLastSection(true);
    ui->Industrial_TableView->verticalHeader()->setDefaultSectionSize(60);
    ui->Industrial_TableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Composition_Industrial::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Composition_Industrial::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Composition_Industrial::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Composition_Industrial::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Composition_Industrial::onDeleteButtonClicked);

    // 设置搜索条件下拉框（去除作者字段）
    ui->searchConditionCombo->addItem("产品ID", "product_id");
    ui->searchConditionCombo->addItem("产品名称", "product_name");
    ui->searchConditionCombo->addItem("定制公司", "company");
    ui->searchConditionCombo->addItem("工控机型号", "industrial_model");
    ui->searchConditionCombo->addItem("产品描述", "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Composition_Industrial::onSelectAllClicked);
}

void Composition_Industrial::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Composition_Industrial::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Composition_Industrial::onSubTableResetClicked);

    // 设置子表搜索类型
    ui->subTableSearchTypeCombo->addItem("产品组成", "composition");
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

void Composition_Industrial::updateSubTableFields()
{
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    ui->subTableFieldCombo->clear();

    if (searchType == "composition") {
        // 产品组成表字段
        ui->subTableFieldCombo->addItem("硬件组件", "component_name");
        ui->subTableFieldCombo->addItem("生产厂家", "supplier");
        ui->subTableFieldCombo->addItem("组件编号", "component_id");
        ui->subTableFieldCombo->addItem("组件类型", "component_type");
        ui->subTableFieldCombo->addItem("备注", "description");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    } else if (searchType == "project") {
        // 应用项目表字段
        ui->subTableFieldCombo->addItem("项目名称", "project_name");
        ui->subTableFieldCombo->addItem("项目编号", "project_code");
        ui->subTableFieldCombo->addItem("项目描述", "project_description");
        ui->subTableFieldCombo->addItem("客户名称", "customer_name");
        ui->subTableFieldCombo->addItem("备注", "remarks");
        ui->subTableFieldCombo->addItem("所有字段", "all");
    }
}

QString Composition_Industrial::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "composition") {
        // 产品组成搜索
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND product_id IN ("
                "SELECT DISTINCT product_id FROM industrial_composition_table "
                "WHERE (component_name LIKE '%%1%' OR supplier LIKE '%%1%' OR component_id LIKE '%%1%' "
                "OR component_type LIKE '%%1%' OR description LIKE '%%1%') AND status = 1"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND product_id IN ("
                "SELECT DISTINCT product_id FROM industrial_composition_table "
                "WHERE %1 LIKE '%%2%' AND status = 1"
                ")"
            ).arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        // 应用项目搜索
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND product_id IN ("
                "SELECT DISTINCT product_id FROM industrial_project_table "
                "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND product_id IN ("
                "SELECT DISTINCT product_id FROM industrial_project_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Composition_Industrial::initDatabase()
{
    db = App_DBBase::getDatabase("Composition_Industrial");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "便携式工控机数据库连接成功";
    }
}

void Composition_Industrial::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getIndustrialColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->Industrial_TableView->setModel(model);

    QList<int> widths = App_DBTableList::getIndustrialColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->Industrial_TableView->setColumnWidth(i, widths.at(i));
    }
}

void Composition_Industrial::initDelegate()
{
    // 列定义（去除作者列）：
    // 0-选择, 1-序号, 2-产品ID, 3-工控机名称, 4-产品图片, 5-定制公司, 
    // 6-创建时间, 7-工控机型号, 8-产品组成, 9-应用项目, 10-产品详情, 11-产品描述, 12-操作

    // 第0列：复选框委托
    DbDelegate *delegate_checkbox = new DbDelegate(ui->Industrial_TableView);
    delegate_checkbox->setObjectName("d_checkbox");
    delegate_checkbox->setDelegateType("QCheckBox");
    delegate_checkbox->setCheckBoxText(checkBoxChecked, checkBoxUnchecked);
    delegate_checkbox->setDelegateColumn(0);
    ui->Industrial_TableView->setItemDelegateForColumn(0, delegate_checkbox);
    connect(delegate_checkbox, SIGNAL(valueChanged(QString)), this, SLOT(onValueChanged(QString)));
    delegates.append(delegate_checkbox);

    // 第1列：序号委托
    DbDelegate *delegate_serial = new DbDelegate(ui->Industrial_TableView);
    delegate_serial->setSerialNumberColumn(1);
    delegate_serial->setShowSerialNumber(true);
    delegate_serial->setDelegateColumn(1);
    ui->Industrial_TableView->setItemDelegateForColumn(1, delegate_serial);
    delegates.append(delegate_serial);

    // 第2,3,5,7,11列：文本委托（禁用编辑）
    for (int col : {2, 3, 5, 7, 11}) {
        DbDelegate *delegate_text = new DbDelegate(ui->Industrial_TableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->Industrial_TableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第4列：图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->Industrial_TableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(4);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->Industrial_TableView->setItemDelegateForColumn(4, delegate_image);
    delegates.append(delegate_image);

    // 第6列：日期时间委托（禁用编辑）
    DbDelegate *delegate_datetime = new DbDelegate(ui->Industrial_TableView);
    delegate_datetime->setDelegateType("QDateTimeEdit");
    delegate_datetime->setDelegateEnable(false);
    delegate_datetime->setDelegateColumn(6);
    ui->Industrial_TableView->setItemDelegateForColumn(6, delegate_datetime);
    delegates.append(delegate_datetime);

    // 第8列：产品组成按钮
    DbDelegate *delegate_composition = new DbDelegate(ui->Industrial_TableView);
    delegate_composition->setDelegateType("QPushButton");
    delegate_composition->setDelegateColumn(8);
    ui->Industrial_TableView->setItemDelegateForColumn(8, delegate_composition);
    connect(delegate_composition, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_composition);

    // 第9列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->Industrial_TableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(9);
    ui->Industrial_TableView->setItemDelegateForColumn(9, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第10列：产品详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->Industrial_TableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(10);
    ui->Industrial_TableView->setItemDelegateForColumn(10, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第12列：操作按钮
    DbDelegate *delegate_operation = new DbDelegate(ui->Industrial_TableView);
    delegate_operation->setDelegateType("QPushButton");
    delegate_operation->setDelegateColumn(12);
    ui->Industrial_TableView->setItemDelegateForColumn(12, delegate_operation);
    connect(delegate_operation, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_operation);
}

void Composition_Industrial::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex);
    int column = index.column();
    int row = index.row();

    QString productId = model->item(row, 2)->text();
    QString productName = model->item(row, 3)->text();

    switch (column) {
    case 8:
    {
        Industrial_ProductComposition *dialog = new Industrial_ProductComposition(productId, productName, this);
        dialog->show();
    }
    break;
    case 9:
    {
        Industrial_ProjectApplication *dialog = new Industrial_ProjectApplication(productId, productName, this);
        dialog->show();
    }
    break;
    case 10:
    {
        Industrial_ProductDetail *dialog = new Industrial_ProductDetail(productId, productName, this);
        dialog->show();
    }
    break;
    case 12:
    {
        Industrial_EditDialog *dialog = new Industrial_EditDialog(productId, productName, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "产品信息已更新:" + productId);
            ui->Industrial_TableView->viewport()->update();
        }
    }
    break;
    }
}

void Composition_Industrial::onValueChanged(const QString &value)
{
    QModelIndex index = ui->Industrial_TableView->currentIndex();
    if (index.column() == 0) {
        Q_UNUSED(value);
        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Composition_Industrial::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Composition_Industrial::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    // 去除author字段
    QString sql = "SELECT product_id, product_name, image_path, company, "
                  "create_time, industrial_model, description, current_version "
                  "FROM industrial_main_table " + whereClause + " ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        showErrorMessage("查询错误", "查询产品数据失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        // 列定义：0-选择, 1-序号, 2-产品ID, 3-工控机名称, 4-产品图片, 5-定制公司,
        // 6-创建时间, 7-工控机型号, 8-产品组成, 9-应用项目, 10-产品详情, 11-产品描述, 12-操作
        model->setItem(row, 0, new QStandardItem(checkBoxUnchecked));
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        QString productId = query.value("product_id").toString();
        model->setItem(row, 2, new QStandardItem(productId));

        QString productName = query.value("product_name").toString();
        model->setItem(row, 3, new QStandardItem(productName));

        // 第4列：产品图片路径 - 将数据库中的相对路径转换为绝对路径
        QString dbImagePath = query.value("image_path").toString();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            imagePath = QApplication::applicationDirPath() + dbImagePath;
            if (!QFile::exists(imagePath)) {
                imagePath = "";
            }
        }

        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(productId, productName);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
        model->setItem(row, 4, imageItem);

        model->setItem(row, 5, new QStandardItem(query.value("company").toString()));

        QDateTime createTime = query.value("create_time").toDateTime();
        model->setItem(row, 6, new QStandardItem(createTime.toString("yyyy-MM-dd HH:mm:ss")));

        model->setItem(row, 7, new QStandardItem(query.value("industrial_model").toString()));
        model->setItem(row, 8, new QStandardItem("查看"));
        model->setItem(row, 9, new QStandardItem("查看"));
        model->setItem(row, 10, new QStandardItem("详细内容"));
        model->setItem(row, 11, new QStandardItem(query.value("description").toString()));
        model->setItem(row, 12, new QStandardItem("编辑"));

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

QString Composition_Industrial::findImageFromOtherLocations(const QString &productId, const QString &productName)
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
    }

    return "";
}

void Composition_Industrial::setItemAlignment(int row)
{
    for (int col = 0; col < model->columnCount(); ++col) {
        QStandardItem *item = model->item(row, col);
        if (item) {
            if (col == 1 || col == 2) {
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col >= 3 && col <= 11 && col != 4 && col != 8 && col != 9 && col != 10 && col != 12) {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }
        }
    }
}

void Composition_Industrial::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Composition_Industrial::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    ui->searchConditionCombo->setCurrentIndex(0);
    loadDataFromDatabase();
}

void Composition_Industrial::onAddButtonClicked()
{
    Industrial_EditDialog *dialog = new Industrial_EditDialog("", "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        loadDataFromDatabase();
    }
}

void Composition_Industrial::onDeleteButtonClicked()
{
    deleteSelectedProducts();
}

void Composition_Industrial::onSelectAllClicked(bool checked)
{
    QString value = checked ? checkBoxChecked : checkBoxUnchecked;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item) {
            item->setText(value);
        }
    }

    int selectedCount = checked ? model->rowCount() : 0;
    ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
}

void Composition_Industrial::onSubTableSearchClicked()
{
    QString condition = buildSubTableSearchCondition();

    if (!checkDatabaseConnection()) {
        return;
    }

    QString testSql;
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    QString field = ui->subTableFieldCombo->currentData().toString();

    if (searchType == "composition") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM industrial_composition_table WHERE "
                              "(component_name LIKE '%%1%' OR supplier LIKE '%%1%' OR component_id LIKE '%%1%' "
                              "OR component_type LIKE '%%1%' OR description LIKE '%%1%') AND status = 1").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM industrial_composition_table WHERE %1 LIKE '%%2%' AND status = 1").arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM industrial_project_table WHERE "
                              "(project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                              "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT product_id) FROM industrial_project_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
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

void Composition_Industrial::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    ui->subTableSearchTypeCombo->setCurrentIndex(0);
    updateSubTableFields();
    loadDataFromDatabase();
}

void Composition_Industrial::deleteSelectedProducts()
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
        for (const QString &productId : selectedIds) {
            QSqlQuery query(db);

            // 删除产品组成记录
            QString deleteCompositionSql = "DELETE FROM industrial_composition_table WHERE product_id = ?";
            query.prepare(deleteCompositionSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除产品组成记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除应用项目记录
            QString deleteProjectSql = "DELETE FROM industrial_project_table WHERE product_id = ?";
            query.prepare(deleteProjectSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除应用项目记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除产品详情记录
            QString deleteDetailSql = "DELETE FROM industrial_detail_table WHERE product_id = ?";
            query.prepare(deleteDetailSql);
            query.addBindValue(productId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除产品详情记录失败 (产品ID: %1): %2").arg(productId).arg(query.lastError().text());
                break;
            }

            // 删除主表记录
            QString deleteMainSql = "DELETE FROM industrial_main_table WHERE product_id = ?";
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
            loadDataFromDatabase();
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

void Composition_Industrial::refreshTable()
{
    loadDataFromDatabase();
}

QString Composition_Industrial::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    return QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
}

int Composition_Industrial::getSelectedCount()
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

QList<QString> Composition_Industrial::getSelectedProductIds()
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

bool Composition_Industrial::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Composition_Industrial::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Composition_Industrial::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

// ========== 导入导出功能 ==========

void Composition_Industrial::onImportExcelClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择Excel文件",
                                                    QApplication::applicationDirPath(),
                                                    "Excel文件 (*.xlsx *.xls)");
    if (fileName.isEmpty()) {
        return;
    }

    if (importFromExcel(fileName)) {
        showInfoMessage("导入成功", "Excel数据导入成功！");
        loadDataFromDatabase();
    }
}

void Composition_Industrial::onExportExcelClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存Excel文件",
                                                    QApplication::applicationDirPath() + "/便携式工控机数据导出.xlsx",
                                                    "Excel文件 (*.xlsx)");
    if (fileName.isEmpty()) {
        return;
    }

    if (exportToExcel(fileName)) {
        showInfoMessage("导出成功", QString("数据已成功导出到:\n%1").arg(fileName));
    }
}

void Composition_Industrial::onDownloadTemplateClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存模板文件",
                                                    QApplication::applicationDirPath() + "/便携式工控机导入模板.xlsx",
                                                    "Excel文件 (*.xlsx)");
    if (fileName.isEmpty()) {
        return;
    }

    if (createTemplateFile(fileName)) {
        showInfoMessage("下载成功", QString("模板文件已保存到:\n%1").arg(fileName));
    } else {
        showErrorMessage("下载失败", "创建模板文件失败！");
    }
}

bool Composition_Industrial::importFromExcel(const QString &fileName)
{
    QXlsx::Document xlsx(fileName);
    if (!xlsx.isLoadPackage()) {
        showErrorMessage("导入错误", "无法打开Excel文件！");
        return false;
    }

    QString errorMsg;
    if (!validateImportData(xlsx, errorMsg)) {
        showErrorMessage("数据验证失败", errorMsg);
        return false;
    }

    if (!checkDatabaseConnection()) {
        return false;
    }

    if (!db.transaction()) {
        showErrorMessage("数据库错误", "无法开始事务: " + db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    int importedCount = 0;
    bool success = true;

    try {
        success = importMainTableData(xlsx, db, query, importedCount);

        if (success && xlsx.selectSheet("产品组成")) {
            int compCount = 0;
            success = importCompositionData(xlsx, db, query, compCount);
        }

        if (success && xlsx.selectSheet("应用项目")) {
            int projCount = 0;
            success = importProjectData(xlsx, db, query, projCount);
        }

        if (success && xlsx.selectSheet("产品详情")) {
            int detailCount = 0;
            success = importDetailData(xlsx, db, query, detailCount);
        }

    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("导入过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            qDebug() << "成功导入" << importedCount << "条产品记录";
            return true;
        } else {
            db.rollback();
            showErrorMessage("导入失败", "提交事务失败: " + db.lastError().text());
            return false;
        }
    } else {
        db.rollback();
        if (!errorMsg.isEmpty()) {
            showErrorMessage("导入失败", errorMsg);
        }
        return false;
    }
}

bool Composition_Industrial::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    xlsx.selectSheet("产品基本信息");
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return false;

    int row = 2;
    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) break;

        QString productName = safeReadString(sheet, row, 2);
        QString imagePath = safeReadString(sheet, row, 3);
        QString company = safeReadString(sheet, row, 4);
        QString createTime = safeReadString(sheet, row, 5);
        QString industrialModel = safeReadString(sheet, row, 6);
        QString description = safeReadString(sheet, row, 7);
        QString currentVersion = safeReadString(sheet, row, 8);

        if (currentVersion.isEmpty()) currentVersion = "V1.0";
        if (createTime.isEmpty()) createTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

        QString sql = "INSERT OR REPLACE INTO industrial_main_table "
                      "(product_id, product_name, image_path, company, create_time, industrial_model, description, current_version, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1)";

        query.prepare(sql);
        query.addBindValue(productId);
        query.addBindValue(productName);
        query.addBindValue(imagePath);
        query.addBindValue(company);
        query.addBindValue(createTime);
        query.addBindValue(industrialModel);
        query.addBindValue(description);
        query.addBindValue(currentVersion);

        if (!query.exec()) {
            qDebug() << "导入主表数据失败:" << query.lastError().text();
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Composition_Industrial::importCompositionData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return true;

    int row = 2;
    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) break;

        QString componentId = safeReadString(sheet, row, 2);
        QString componentName = safeReadString(sheet, row, 3);
        QString modelSpec = safeReadString(sheet, row, 4);
        int quantity = safeReadInt(sheet, row, 5);
        QString unit = safeReadString(sheet, row, 6);
        QString description = safeReadString(sheet, row, 7);
        QString supplier = safeReadString(sheet, row, 8);
        double price = safeReadDouble(sheet, row, 9);
        QString componentType = safeReadString(sheet, row, 10);

        if (componentId.isEmpty()) {
            componentId = getNextComponentId(productId);
        }

        QString sql = "INSERT OR REPLACE INTO industrial_composition_table "
                      "(product_id, component_id, component_name, model_spec, quantity, unit, description, supplier, price, component_type, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";

        query.prepare(sql);
        query.addBindValue(productId);
        query.addBindValue(componentId);
        query.addBindValue(componentName);
        query.addBindValue(modelSpec);
        query.addBindValue(quantity);
        query.addBindValue(unit);
        query.addBindValue(description);
        query.addBindValue(supplier);
        query.addBindValue(price);
        query.addBindValue(componentType);

        if (!query.exec()) {
            qDebug() << "导入组成数据失败:" << query.lastError().text();
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Composition_Industrial::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return true;

    int row = 2;
    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) break;

        QString projectId = safeReadString(sheet, row, 2);
        QString projectName = safeReadString(sheet, row, 3);
        QString projectCode = safeReadString(sheet, row, 4);
        QString projectDescription = safeReadString(sheet, row, 5);
        QString customerName = safeReadString(sheet, row, 6);
        QString projectLocation = safeReadString(sheet, row, 7);
        QDate startDate = safeReadDate(sheet, row, 8);
        QDate endDate = safeReadDate(sheet, row, 9);
        double budget = safeReadDouble(sheet, row, 10);
        QString status = safeReadString(sheet, row, 11);
        QString remarks = safeReadString(sheet, row, 12);

        if (projectId.isEmpty()) {
            projectId = getNextProjectId(productId);
        }
        if (status.isEmpty()) status = "进行中";

        QString sql = "INSERT OR REPLACE INTO industrial_project_table "
                      "(product_id, project_id, project_name, project_code, project_description, customer_name, "
                      "project_location, start_date, end_date, budget, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        query.prepare(sql);
        query.addBindValue(productId);
        query.addBindValue(projectId);
        query.addBindValue(projectName);
        query.addBindValue(projectCode);
        query.addBindValue(projectDescription);
        query.addBindValue(customerName);
        query.addBindValue(projectLocation);
        query.addBindValue(startDate.isValid() ? startDate.toString("yyyy-MM-dd") : QVariant());
        query.addBindValue(endDate.isValid() ? endDate.toString("yyyy-MM-dd") : QVariant());
        query.addBindValue(budget);
        query.addBindValue(status);
        query.addBindValue(remarks);

        if (!query.exec()) {
            qDebug() << "导入项目数据失败:" << query.lastError().text();
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Composition_Industrial::importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return true;

    int row = 2;
    while (true) {
        QString productId = safeReadString(sheet, row, 1);
        if (productId.isEmpty()) break;

        QString hardwareConfig = safeReadString(sheet, row, 2);
        QString softwareConfig = safeReadString(sheet, row, 3);
        QString interfaceTypes = safeReadString(sheet, row, 4);
        QString protectionLevel = safeReadString(sheet, row, 5);
        QString operatingTemperature = safeReadString(sheet, row, 6);
        QString operatingHumidity = safeReadString(sheet, row, 7);
        QString powerRequirements = safeReadString(sheet, row, 8);
        QString weightDimensions = safeReadString(sheet, row, 9);
        QString technicalParameters = safeReadString(sheet, row, 10);
        QString designFeatures = safeReadString(sheet, row, 11);
        QString applicationScenarios = safeReadString(sheet, row, 12);
        QString maintenanceInfo = safeReadString(sheet, row, 13);
        QString installationGuide = safeReadString(sheet, row, 14);
        QString operationManual = safeReadString(sheet, row, 15);

        QString sql = "INSERT OR REPLACE INTO industrial_detail_table "
                      "(product_id, hardware_config, software_config, interface_types, protection_level, "
                      "operating_temperature, operating_humidity, power_requirements, weight_dimensions, "
                      "technical_parameters, design_features, application_scenarios, maintenance_info, "
                      "installation_guide, operation_manual) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        query.prepare(sql);
        query.addBindValue(productId);
        query.addBindValue(hardwareConfig);
        query.addBindValue(softwareConfig);
        query.addBindValue(interfaceTypes);
        query.addBindValue(protectionLevel);
        query.addBindValue(operatingTemperature);
        query.addBindValue(operatingHumidity);
        query.addBindValue(powerRequirements);
        query.addBindValue(weightDimensions);
        query.addBindValue(technicalParameters);
        query.addBindValue(designFeatures);
        query.addBindValue(applicationScenarios);
        query.addBindValue(maintenanceInfo);
        query.addBindValue(installationGuide);
        query.addBindValue(operationManual);

        if (!query.exec()) {
            qDebug() << "导入详情数据失败:" << query.lastError().text();
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Composition_Industrial::exportToExcel(const QString &fileName)
{
    QXlsx::Document xlsx;
    int exportedCount = 0;

    // 导出主表数据
    exportMainTableData(xlsx, exportedCount);

    // 导出产品组成数据
    xlsx.addSheet("产品组成");
    exportCompositionData(xlsx, exportedCount);

    // 导出应用项目数据
    xlsx.addSheet("应用项目");
    exportProjectData(xlsx, exportedCount);

    // 导出产品详情数据
    xlsx.addSheet("产品详情");
    exportDetailData(xlsx, exportedCount);

    if (xlsx.saveAs(fileName)) {
        qDebug() << "成功导出数据到:" << fileName;
        return true;
    } else {
        showErrorMessage("导出失败", "保存Excel文件失败！");
        return false;
    }
}

void Composition_Industrial::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("产品基本信息");

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    // 表头（去除作者字段）
    QStringList headers = {"产品ID", "产品名称", "图片路径", "定制公司", "创建时间",
                           "工控机型号", "产品描述", "当前版本"};
    for (int col = 0; col < headers.size(); ++col) {
        xlsx.write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT product_id, product_name, image_path, company, create_time, "
                  "industrial_model, description, current_version FROM industrial_main_table WHERE status = 1";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("product_id").toString());
            xlsx.write(row, 2, query.value("product_name").toString());
            xlsx.write(row, 3, query.value("image_path").toString());
            xlsx.write(row, 4, query.value("company").toString());
            xlsx.write(row, 5, query.value("create_time").toDateTime().toString("yyyy-MM-dd HH:mm:ss"));
            xlsx.write(row, 6, query.value("industrial_model").toString());
            xlsx.write(row, 7, query.value("description").toString());
            xlsx.write(row, 8, query.value("current_version").toString());
            row++;
            exportedCount++;
        }
    }
}

void Composition_Industrial::exportCompositionData(QXlsx::Document &xlsx, int &exportedCount)
{
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    QStringList headers = {"产品ID", "组件ID", "组件名称", "型号规格", "数量",
                           "单位", "描述", "供应商", "价格", "组件类型"};
    for (int col = 0; col < headers.size(); ++col) {
        xlsx.write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT product_id, component_id, component_name, model_spec, quantity, "
                  "unit, description, supplier, price, component_type FROM industrial_composition_table WHERE status = 1";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("product_id").toString());
            xlsx.write(row, 2, query.value("component_id").toString());
            xlsx.write(row, 3, query.value("component_name").toString());
            xlsx.write(row, 4, query.value("model_spec").toString());
            xlsx.write(row, 5, query.value("quantity").toInt());
            xlsx.write(row, 6, query.value("unit").toString());
            xlsx.write(row, 7, query.value("description").toString());
            xlsx.write(row, 8, query.value("supplier").toString());
            xlsx.write(row, 9, query.value("price").toDouble());
            xlsx.write(row, 10, query.value("component_type").toString());
            row++;
            exportedCount++;
        }
    }
}

void Composition_Industrial::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    QStringList headers = {"产品ID", "项目ID", "项目名称", "项目编号", "项目描述",
                           "客户名称", "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        xlsx.write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT product_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, status, remarks FROM industrial_project_table";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("product_id").toString());
            xlsx.write(row, 2, query.value("project_id").toString());
            xlsx.write(row, 3, query.value("project_name").toString());
            xlsx.write(row, 4, query.value("project_code").toString());
            xlsx.write(row, 5, query.value("project_description").toString());
            xlsx.write(row, 6, query.value("customer_name").toString());
            xlsx.write(row, 7, query.value("project_location").toString());
            xlsx.write(row, 8, query.value("start_date").toDate().toString("yyyy-MM-dd"));
            xlsx.write(row, 9, query.value("end_date").toDate().toString("yyyy-MM-dd"));
            xlsx.write(row, 10, query.value("budget").toDouble());
            xlsx.write(row, 11, query.value("status").toString());
            xlsx.write(row, 12, query.value("remarks").toString());
            row++;
            exportedCount++;
        }
    }
}

void Composition_Industrial::exportDetailData(QXlsx::Document &xlsx, int &exportedCount)
{
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    QStringList headers = {"产品ID", "硬件配置", "软件配置", "接口类型", "防护等级",
                           "工作温度", "工作湿度", "电源要求", "重量尺寸", "技术参数",
                           "设计特点", "应用场景", "维护信息", "安装指南", "操作手册"};
    for (int col = 0; col < headers.size(); ++col) {
        xlsx.write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT product_id, hardware_config, software_config, interface_types, protection_level, "
                  "operating_temperature, operating_humidity, power_requirements, weight_dimensions, "
                  "technical_parameters, design_features, application_scenarios, maintenance_info, "
                  "installation_guide, operation_manual FROM industrial_detail_table";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("product_id").toString());
            xlsx.write(row, 2, query.value("hardware_config").toString());
            xlsx.write(row, 3, query.value("software_config").toString());
            xlsx.write(row, 4, query.value("interface_types").toString());
            xlsx.write(row, 5, query.value("protection_level").toString());
            xlsx.write(row, 6, query.value("operating_temperature").toString());
            xlsx.write(row, 7, query.value("operating_humidity").toString());
            xlsx.write(row, 8, query.value("power_requirements").toString());
            xlsx.write(row, 9, query.value("weight_dimensions").toString());
            xlsx.write(row, 10, query.value("technical_parameters").toString());
            xlsx.write(row, 11, query.value("design_features").toString());
            xlsx.write(row, 12, query.value("application_scenarios").toString());
            xlsx.write(row, 13, query.value("maintenance_info").toString());
            xlsx.write(row, 14, query.value("installation_guide").toString());
            xlsx.write(row, 15, query.value("operation_manual").toString());
            row++;
            exportedCount++;
        }
    }
}

bool Composition_Industrial::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(79, 129, 189));
    headerFormat.setFontColor(Qt::white);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format exampleFormat;
    exampleFormat.setFillPattern(QXlsx::Format::PatternSolid);
    exampleFormat.setPatternBackgroundColor(QColor(255, 255, 200));
    exampleFormat.setBorderStyle(QXlsx::Format::BorderThin);

    // 1. 产品基本信息表（去除作者字段）
    xlsx.addSheet("产品基本信息");
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList mainHeaders = {"产品ID", "产品名称", "图片路径", "定制公司", "创建时间",
                               "工控机型号", "产品描述", "当前版本"};
    for (int col = 0; col < mainHeaders.size(); ++col) {
        if (mainSheet) {
            mainSheet->write(1, col + 1, mainHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 示例数据
    if (mainSheet) {
        mainSheet->write(2, 1, "IID10001", exampleFormat);
        mainSheet->write(2, 2, "便携式工控机示例", exampleFormat);
        mainSheet->write(2, 3, "/images/industrial1.jpg", exampleFormat);
        mainSheet->write(2, 4, "示例公司", exampleFormat);
        mainSheet->write(2, 5, QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), exampleFormat);
        mainSheet->write(2, 6, "IPC-5000", exampleFormat);
        mainSheet->write(2, 7, "这是一个示例产品描述", exampleFormat);
        mainSheet->write(2, 8, "V1.0", exampleFormat);
    }

    // 2. 产品组成表
    xlsx.addSheet("产品组成");
    QXlsx::Worksheet *compSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList compHeaders = {"产品ID", "组件ID", "组件名称", "型号规格", "数量",
                               "单位", "描述", "供应商", "价格", "组件类型"};
    for (int col = 0; col < compHeaders.size(); ++col) {
        if (compSheet) {
            compSheet->write(1, col + 1, compHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    if (compSheet) {
        compSheet->write(2, 1, "IID10001", exampleFormat);
        compSheet->write(2, 2, "COMP001", exampleFormat);
        compSheet->write(2, 3, "CPU", exampleFormat);
        compSheet->write(2, 4, "Intel Core i7-1185G7", exampleFormat);
        compSheet->write(2, 5, 1, exampleFormat);
        compSheet->write(2, 6, "个", exampleFormat);
        compSheet->write(2, 7, "四核八线程处理器", exampleFormat);
        compSheet->write(2, 8, "Intel", exampleFormat);
        compSheet->write(2, 9, 0.0, exampleFormat);
        compSheet->write(2, 10, "处理器", exampleFormat);
    }

    // 3. 应用项目表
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

    if (projSheet) {
        projSheet->write(2, 1, "IID10001", exampleFormat);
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

    // 4. 产品详情表
    xlsx.addSheet("产品详情");
    QXlsx::Worksheet *detailSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());

    QStringList detailHeaders = {"产品ID", "硬件配置", "软件配置", "接口类型", "防护等级",
                                 "工作温度", "工作湿度", "电源要求", "重量尺寸", "技术参数",
                                 "设计特点", "应用场景", "维护信息", "安装指南", "操作手册"};
    for (int col = 0; col < detailHeaders.size(); ++col) {
        if (detailSheet) {
            detailSheet->write(1, col + 1, detailHeaders[col], headerFormat);
        }
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    if (detailSheet) {
        detailSheet->write(2, 1, "IID10001", exampleFormat);
        detailSheet->write(2, 2, "处理器：Intel Core i7\n内存：32GB DDR4", exampleFormat);
        detailSheet->write(2, 3, "操作系统：Windows 10 IoT", exampleFormat);
        detailSheet->write(2, 4, "USB 3.0×4, Ethernet×2", exampleFormat);
        detailSheet->write(2, 5, "IP65", exampleFormat);
        detailSheet->write(2, 6, "-10℃~50℃", exampleFormat);
        detailSheet->write(2, 7, "20%~80% RH", exampleFormat);
        detailSheet->write(2, 8, "AC 100-240V", exampleFormat);
        detailSheet->write(2, 9, "重量：3.5kg", exampleFormat);
        detailSheet->write(2, 10, "详细技术参数", exampleFormat);
        detailSheet->write(2, 11, "模块化设计", exampleFormat);
        detailSheet->write(2, 12, "工业自动化", exampleFormat);
        detailSheet->write(2, 13, "定期检查", exampleFormat);
        detailSheet->write(2, 14, "安装步骤", exampleFormat);
        detailSheet->write(2, 15, "操作说明", exampleFormat);
    }

    if (xlsx.saveAs(fileName)) {
        qDebug() << "模板文件创建成功:" << fileName;
        return true;
    } else {
        return false;
    }
}

bool Composition_Industrial::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    if (!xlsx.selectSheet("产品基本信息")) {
        errorMsg = "Excel文件中缺少'产品基本信息'工作表！";
        return false;
    }

    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QString firstProductId = safeReadString(mainSheet, 2, 1);
    if (firstProductId.isEmpty()) {
        errorMsg = "产品基本信息表中没有数据！";
        return false;
    }

    if (!firstProductId.startsWith("IID")) {
        errorMsg = "产品ID格式不正确，应以IID开头！";
        return false;
    }

    return true;
}

QVariant Composition_Industrial::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    return sheet->read(row, col);
}

QString Composition_Industrial::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Composition_Industrial::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    int result = value.toInt(&ok);
    return ok ? result : 1;
}

double Composition_Industrial::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    double result = value.toDouble(&ok);
    return ok ? result : 0.0;
}

QDate Composition_Industrial::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);

    if (value.canConvert<QDate>()) {
        return value.toDate();
    }

    QString dateStr = value.toString().trimmed();
    if (!dateStr.isEmpty()) {
        QDate date = QDate::fromString(dateStr, "yyyy-MM-dd");
        if (date.isValid()) return date;

        date = QDate::fromString(dateStr, "yyyy/MM/dd");
        if (date.isValid()) return date;
    }

    return QDate();
}

QString Composition_Industrial::generateNewProductId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("IID%1").arg(timestamp);
}

QString Composition_Industrial::getNextComponentId(const QString &productId)
{
    if (!checkDatabaseConnection()) return "COMP001";

    QSqlQuery query(db);
    QString sql = QString("SELECT MAX(CAST(SUBSTR(component_id, 5) AS INTEGER)) FROM industrial_composition_table WHERE product_id = '%1'").arg(productId);

    if (query.exec(sql) && query.next()) {
        int maxId = query.value(0).toInt();
        return QString("COMP%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "COMP001";
}

QString Composition_Industrial::getNextProjectId(const QString &productId)
{
    if (!checkDatabaseConnection()) return "PROJ001";

    QSqlQuery query(db);
    QString sql = QString("SELECT MAX(CAST(SUBSTR(project_id, 5) AS INTEGER)) FROM industrial_project_table WHERE product_id = '%1'").arg(productId);

    if (query.exec(sql) && query.next()) {
        int maxId = query.value(0).toInt();
        return QString("PROJ%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "PROJ001";
}
