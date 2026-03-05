#include "Board_JiGuang.h"
#include "ui_Board_JiGuang.h"
#include "App_DBTableList.h"
#include "Board_JiGuang_ProjectApplication.h"
#include "Board_JiGuang_DeviceDetail.h"
#include "Board_JiGuang_EditDialog.h"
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

Board_JiGuang::Board_JiGuang(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Board_JiGuang),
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
    connect(ui->importButton, &QPushButton::clicked, this, &Board_JiGuang::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Board_JiGuang::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Board_JiGuang::onDownloadTemplateClicked);
}

Board_JiGuang::~Board_JiGuang()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    delete model;
    delete ui;
}

void Board_JiGuang::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(60);
    ui->tableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Board_JiGuang::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Board_JiGuang::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Board_JiGuang::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Board_JiGuang::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Board_JiGuang::onDeleteButtonClicked);

    // 设置搜索条件下拉框
    ui->searchConditionCombo->addItem("型号ID", "board_id");
    ui->searchConditionCombo->addItem("通道类型", "channel_type");
    ui->searchConditionCombo->addItem("总线类型", "bus_type");
    ui->searchConditionCombo->addItem("板卡类型", "board_type");
    ui->searchConditionCombo->addItem("连接器", "connector_type");
    ui->searchConditionCombo->addItem("功能描述", "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Board_JiGuang::onSelectAllClicked);
}

void Board_JiGuang::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Board_JiGuang::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Board_JiGuang::onSubTableResetClicked);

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

void Board_JiGuang::updateSubTableFields()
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

QString Board_JiGuang::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "project") {
        // 应用项目搜索
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND board_id IN ("
                "SELECT DISTINCT board_id FROM board_jiguang_project_table "
                "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND board_id IN ("
                "SELECT DISTINCT board_id FROM board_jiguang_project_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Board_JiGuang::initDatabase()
{
    db = App_DBBase::getDatabase("Board_JiGuang");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "极光板卡数据库连接成功";
    }
}

void Board_JiGuang::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getBoardJiGuangColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getBoardJiGuangColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Board_JiGuang::initDelegate()
{
    // 列定义：
    // 0-选择, 1-序号, 2-型号ID, 3-通道类型, 4-通道数, 5-总线类型, 
    // 6-板卡类型, 7-连接器, 8-成本, 9-板卡图片, 10-应用项目, 11-设备详情, 12-功能描述, 13-操作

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

    // 第2-8,12列：文本委托（禁用编辑）
    for (int col : {2, 3, 4, 5, 6, 7, 8, 12}) {
        DbDelegate *delegate_text = new DbDelegate(ui->tableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->tableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第9列：图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->tableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(9);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->tableView->setItemDelegateForColumn(9, delegate_image);
    delegates.append(delegate_image);

    // 第10列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->tableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(10);
    ui->tableView->setItemDelegateForColumn(10, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第11列：设备详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->tableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(11);
    ui->tableView->setItemDelegateForColumn(11, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第13列：操作按钮
    DbDelegate *delegate_operation = new DbDelegate(ui->tableView);
    delegate_operation->setDelegateType("QPushButton");
    delegate_operation->setDelegateColumn(13);
    ui->tableView->setItemDelegateForColumn(13, delegate_operation);
    connect(delegate_operation, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_operation);
}

void Board_JiGuang::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex);
    int column = index.column();
    int row = index.row();

    QString boardId = model->item(row, 2)->text();
    QString channelType = model->item(row, 3)->text();

    switch (column) {
    case 10:
    {
        Board_JiGuang_ProjectApplication *dialog = new Board_JiGuang_ProjectApplication(boardId, channelType, this);
        dialog->show();
    }
    break;
    case 11:
    {
        Board_JiGuang_DeviceDetail *dialog = new Board_JiGuang_DeviceDetail(boardId, channelType, this);
        dialog->show();
    }
    break;
    case 13:
    {
        Board_JiGuang_EditDialog *dialog = new Board_JiGuang_EditDialog(boardId, channelType, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "板卡信息已更新:" + boardId);
            ui->tableView->viewport()->update();
        }
    }
    break;
    }
}

void Board_JiGuang::onValueChanged(const QString &value)
{
    QModelIndex index = ui->tableView->currentIndex();
    if (index.column() == 0) {
        Q_UNUSED(value);
        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Board_JiGuang::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Board_JiGuang::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = "SELECT board_id, channel_type, channel_count, bus_type, board_type, "
                  "connector_type, cost, image_path1, description "
                  "FROM board_jiguang_main_table " + whereClause + " ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        showErrorMessage("查询错误", "查询板卡数据失败: " + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        // 列定义：0-选择, 1-序号, 2-型号ID, 3-通道类型, 4-通道数, 5-总线类型,
        // 6-板卡类型, 7-连接器, 8-成本, 9-板卡图片, 10-应用项目, 11-设备详情, 12-功能描述, 13-操作
        model->setItem(row, 0, new QStandardItem(checkBoxUnchecked));
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        QString boardId = query.value("board_id").toString();
        model->setItem(row, 2, new QStandardItem(boardId));

        model->setItem(row, 3, new QStandardItem(query.value("channel_type").toString()));
        model->setItem(row, 4, new QStandardItem(QString::number(query.value("channel_count").toInt())));
        model->setItem(row, 5, new QStandardItem(query.value("bus_type").toString()));
        model->setItem(row, 6, new QStandardItem(query.value("board_type").toString()));
        model->setItem(row, 7, new QStandardItem(query.value("connector_type").toString()));
        model->setItem(row, 8, new QStandardItem(QString::number(query.value("cost").toDouble(), 'f', 2)));

        // 第9列：板卡图片路径 - 将数据库中的相对路径转换为绝对路径
        QString dbImagePath = query.value("image_path1").toString();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            imagePath = QApplication::applicationDirPath() + dbImagePath;
            if (!QFile::exists(imagePath)) {
                imagePath = "";
            }
        }

        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(boardId);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? "暂无图片" : "图片路径: " + imagePath);
        model->setItem(row, 9, imageItem);

        model->setItem(row, 10, new QStandardItem("查看"));
        model->setItem(row, 11, new QStandardItem("详细内容"));
        model->setItem(row, 12, new QStandardItem(query.value("description").toString()));
        model->setItem(row, 13, new QStandardItem("编辑"));

        setItemAlignment(row);
        row++;
    }

    if (row == 0) {
        showInfoMessage("数据提示", "数据库中没有板卡数据，请先添加板卡信息");
    }

    // 更新选中计数
    ui->selectedCountLabel->setText("已选中: 0 项");
    ui->selectAllCheckBox->setChecked(false);
}

QString Board_JiGuang::findImageFromOtherLocations(const QString &boardId)
{
    // 首先尝试从 images 目录查找
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按板卡ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(boardId, Qt::CaseInsensitive) == 0) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按板卡ID包含匹配
        for (const QString &file : files) {
            if (file.contains(boardId, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }
    }

    return "";
}

void Board_JiGuang::setItemAlignment(int row)
{
    for (int col = 0; col < model->columnCount(); ++col) {
        QStandardItem *item = model->item(row, col);
        if (item) {
            if (col == 1 || col == 2 || col == 4 || col == 8) {
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col >= 3 && col <= 12 && col != 9 && col != 10 && col != 11 && col != 13) {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }
        }
    }
}

void Board_JiGuang::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Board_JiGuang::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    ui->searchConditionCombo->setCurrentIndex(0);
    loadDataFromDatabase();
}

void Board_JiGuang::onAddButtonClicked()
{
    Board_JiGuang_EditDialog *dialog = new Board_JiGuang_EditDialog("", "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        loadDataFromDatabase();
    }
}

void Board_JiGuang::onDeleteButtonClicked()
{
    deleteSelectedBoards();
}

void Board_JiGuang::onSelectAllClicked(bool checked)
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

void Board_JiGuang::onSubTableSearchClicked()
{
    QString condition = buildSubTableSearchCondition();

    if (!checkDatabaseConnection()) {
        return;
    }

    QString testSql;
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    QString field = ui->subTableFieldCombo->currentData().toString();

    if (searchType == "project") {
        if (field == "all") {
            testSql = QString("SELECT COUNT(DISTINCT board_id) FROM board_jiguang_project_table WHERE "
                              "(project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                              "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT board_id) FROM board_jiguang_project_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
        }
    }

    if (!testSql.isEmpty()) {
        QSqlQuery testQuery(db);
        if (testQuery.exec(testSql) && testQuery.next()) {
            int count = testQuery.value(0).toInt();
            if (count == 0) {
                showInfoMessage("检索结果", "未找到匹配的板卡数据");
            }
        } else {
            showErrorMessage("查询错误", "子表查询失败: " + testQuery.lastError().text());
        }
    }

    loadDataFromDatabase(condition);
}

void Board_JiGuang::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    ui->subTableSearchTypeCombo->setCurrentIndex(0);
    updateSubTableFields();
    loadDataFromDatabase();
}

void Board_JiGuang::deleteSelectedBoards()
{
    QList<QString> selectedIds = getSelectedBoardIds();
    if (selectedIds.isEmpty()) {
        showInfoMessage("删除板卡", "请先选择要删除的板卡！");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "确认删除",
                                  QString("确定要永久删除选中的 %1 个板卡吗？此操作不可恢复！").arg(selectedIds.size()),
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
        for (const QString &boardId : selectedIds) {
            QSqlQuery query(db);

            // 删除应用项目记录
            QString deleteProjectSql = "DELETE FROM board_jiguang_project_table WHERE board_id = ?";
            query.prepare(deleteProjectSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除应用项目记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }

            // 删除设备详情记录
            QString deleteDetailSql = "DELETE FROM board_jiguang_detail_table WHERE board_id = ?";
            query.prepare(deleteDetailSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除设备详情记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }

            // 删除更改记录
            QString deleteChangeSql = "DELETE FROM board_jiguang_change_record_table WHERE board_id = ?";
            query.prepare(deleteChangeSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除更改记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }

            // 删除主表记录
            QString deleteMainSql = "DELETE FROM board_jiguang_main_table WHERE board_id = ?";
            query.prepare(deleteMainSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除主表记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }
        }
    } catch (const std::exception& e) {
        success = false;
        errorMsg = QString("删除过程中发生异常: %1").arg(e.what());
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage("删除成功", QString("成功永久删除 %1 个板卡").arg(selectedIds.size()));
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

void Board_JiGuang::refreshTable()
{
    loadDataFromDatabase();
}

QString Board_JiGuang::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    return QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
}

int Board_JiGuang::getSelectedCount()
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

QList<QString> Board_JiGuang::getSelectedBoardIds()
{
    QList<QString> selectedIds;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item && item->text() == checkBoxChecked) {
            QString boardId = model->item(row, 2)->text();
            selectedIds.append(boardId);
        }
    }
    return selectedIds;
}

bool Board_JiGuang::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开，无法执行操作: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Board_JiGuang::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
    qDebug() << title << ":" << message;
}

void Board_JiGuang::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
    qDebug() << title << ":" << message;
}

void Board_JiGuang::onImportExcelClicked()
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

void Board_JiGuang::onExportExcelClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存Excel文件",
                                                    QApplication::applicationDirPath() + "/极光板卡数据导出.xlsx",
                                                    "Excel文件 (*.xlsx)");
    if (fileName.isEmpty()) {
        return;
    }

    if (exportToExcel(fileName)) {
        showInfoMessage("导出成功", QString("数据已成功导出到:\n%1").arg(fileName));
    }
}

void Board_JiGuang::onDownloadTemplateClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存模板文件",
                                                    QApplication::applicationDirPath() + "/极光板卡导入模板.xlsx",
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

bool Board_JiGuang::importFromExcel(const QString &fileName)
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

    // 导入主表数据
    if (success) {
        success = importMainTableData(xlsx, db, query, importedCount);
    }

    // 导入应用项目数据
    if (success && xlsx.selectSheet("应用项目")) {
        int projectCount = 0;
        success = importProjectData(xlsx, db, query, projectCount);
        importedCount += projectCount;
    }

    // 导入设备详情数据
    if (success && xlsx.selectSheet("设备详情")) {
        int detailCount = 0;
        success = importDetailData(xlsx, db, query, detailCount);
        importedCount += detailCount;
    }

    if (success) {
        if (db.commit()) {
            qDebug() << "成功导入" << importedCount << "条数据";
            return true;
        } else {
            db.rollback();
            showErrorMessage("导入失败", "提交事务失败: " + db.lastError().text());
            return false;
        }
    } else {
        db.rollback();
        return false;
    }
}

bool Board_JiGuang::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    if (!xlsx.selectSheet("板卡基本信息")) {
        showErrorMessage("导入错误", "找不到'板卡基本信息'工作表！");
        return false;
    }

    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return false;

    int row = 2; // 从第2行开始（第1行是表头）
    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) break;

        QString channelType = safeReadString(sheet, row, 2);
        int channelCount = safeReadInt(sheet, row, 3);
        QString busType = safeReadString(sheet, row, 4);
        QString boardType = safeReadString(sheet, row, 5);
        QString connectorType = safeReadString(sheet, row, 6);
        double cost = safeReadDouble(sheet, row, 7);
        QString imagePath1 = safeReadString(sheet, row, 8);
        QString imagePath2 = safeReadString(sheet, row, 9);
        QString imagePath3 = safeReadString(sheet, row, 10);
        QString imagePath4 = safeReadString(sheet, row, 11);
        QString description = safeReadString(sheet, row, 12);

        QString sql = "INSERT OR REPLACE INTO board_jiguang_main_table "
                      "(board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, "
                      "image_path1, image_path2, image_path3, image_path4, description, status) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";

        query.prepare(sql);
        query.addBindValue(boardId);
        query.addBindValue(channelType);
        query.addBindValue(channelCount);
        query.addBindValue(busType);
        query.addBindValue(boardType);
        query.addBindValue(connectorType);
        query.addBindValue(cost);
        query.addBindValue(imagePath1);
        query.addBindValue(imagePath2);
        query.addBindValue(imagePath3);
        query.addBindValue(imagePath4);
        query.addBindValue(description);

        if (!query.exec()) {
            showErrorMessage("导入失败", QString("导入主表第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Board_JiGuang::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return true; // 没有应用项目表也算成功

    int row = 2;
    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) break;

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

        if (status.isEmpty()) status = "进行中";

        QString sql = "INSERT OR REPLACE INTO board_jiguang_project_table "
                      "(board_id, project_id, project_name, project_code, project_description, customer_name, "
                      "project_location, start_date, end_date, budget, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        query.prepare(sql);
        query.addBindValue(boardId);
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
            showErrorMessage("导入失败", QString("导入应用项目第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Board_JiGuang::importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return true;

    int row = 2;
    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) break;

        QString inputRange = safeReadString(sheet, row, 2);
        QString outputRange = safeReadString(sheet, row, 3);
        QString resolution = safeReadString(sheet, row, 4);
        QString samplingRate = safeReadString(sheet, row, 5);
        QString accuracy = safeReadString(sheet, row, 6);
        QString inputImpedance = safeReadString(sheet, row, 7);
        QString outputImpedance = safeReadString(sheet, row, 8);
        QString isolationVoltage = safeReadString(sheet, row, 9);
        QString powerSupply = safeReadString(sheet, row, 10);
        QString powerConsumption = safeReadString(sheet, row, 11);
        QString dimensions = safeReadString(sheet, row, 12);
        QString weight = safeReadString(sheet, row, 13);
        QString operatingTemperature = safeReadString(sheet, row, 14);
        QString driverSupport = safeReadString(sheet, row, 15);
        QString sdkSupport = safeReadString(sheet, row, 16);

        QString sql = "INSERT OR REPLACE INTO board_jiguang_detail_table "
                      "(board_id, input_range, output_range, resolution, sampling_rate, accuracy, "
                      "input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption, "
                      "dimensions, weight, operating_temperature, driver_support, sdk_support) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

        query.prepare(sql);
        query.addBindValue(boardId);
        query.addBindValue(inputRange);
        query.addBindValue(outputRange);
        query.addBindValue(resolution);
        query.addBindValue(samplingRate);
        query.addBindValue(accuracy);
        query.addBindValue(inputImpedance);
        query.addBindValue(outputImpedance);
        query.addBindValue(isolationVoltage);
        query.addBindValue(powerSupply);
        query.addBindValue(powerConsumption);
        query.addBindValue(dimensions);
        query.addBindValue(weight);
        query.addBindValue(operatingTemperature);
        query.addBindValue(driverSupport);
        query.addBindValue(sdkSupport);

        if (!query.exec()) {
            showErrorMessage("导入失败", QString("导入设备详情第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Board_JiGuang::exportToExcel(const QString &fileName)
{
    QXlsx::Document xlsx;

    // 设置表头格式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(11);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);

    int exportedCount = 0;

    // 导出主表数据
    exportMainTableData(xlsx, exportedCount);

    // 导出应用项目数据
    exportProjectData(xlsx, exportedCount);

    // 导出设备详情数据
    exportDetailData(xlsx, exportedCount);

    if (xlsx.saveAs(fileName)) {
        qDebug() << "成功导出" << exportedCount << "条数据到:" << fileName;
        return true;
    } else {
        showErrorMessage("导出失败", "保存Excel文件失败！");
        return false;
    }
}

void Board_JiGuang::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("板卡基本信息");

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {"型号ID", "通道类型", "通道数", "总线类型", "板卡类型", "连接器", "成本",
                           "图片路径1", "图片路径2", "图片路径3", "图片路径4", "功能描述"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i], headerFormat);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, "
                  "image_path1, image_path2, image_path3, image_path4, description "
                  "FROM board_jiguang_main_table WHERE status = 1 ORDER BY board_id";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("board_id").toString());
            xlsx.write(row, 2, query.value("channel_type").toString());
            xlsx.write(row, 3, query.value("channel_count").toInt());
            xlsx.write(row, 4, query.value("bus_type").toString());
            xlsx.write(row, 5, query.value("board_type").toString());
            xlsx.write(row, 6, query.value("connector_type").toString());
            xlsx.write(row, 7, query.value("cost").toDouble());
            xlsx.write(row, 8, query.value("image_path1").toString());
            xlsx.write(row, 9, query.value("image_path2").toString());
            xlsx.write(row, 10, query.value("image_path3").toString());
            xlsx.write(row, 11, query.value("image_path4").toString());
            xlsx.write(row, 12, query.value("description").toString());
            exportedCount++;
            row++;
        }
    }
}

void Board_JiGuang::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("应用项目");

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {"板卡ID", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称",
                           "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i], headerFormat);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT board_id, project_id, project_name, project_code, project_description, customer_name, "
                  "project_location, start_date, end_date, budget, status, remarks "
                  "FROM board_jiguang_project_table ORDER BY board_id, project_id";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("board_id").toString());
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
            exportedCount++;
            row++;
        }
    }
}

void Board_JiGuang::exportDetailData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("设备详情");

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {"板卡ID", "输入范围", "输出范围", "分辨率", "采样率", "精度",
                           "输入阻抗", "输出阻抗", "隔离电压", "供电要求", "功耗",
                           "尺寸", "重量", "工作温度", "驱动支持", "SDK支持"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i], headerFormat);
    }

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    QString sql = "SELECT board_id, input_range, output_range, resolution, sampling_rate, accuracy, "
                  "input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption, "
                  "dimensions, weight, operating_temperature, driver_support, sdk_support "
                  "FROM board_jiguang_detail_table ORDER BY board_id";

    if (query.exec(sql)) {
        int row = 2;
        while (query.next()) {
            xlsx.write(row, 1, query.value("board_id").toString());
            xlsx.write(row, 2, query.value("input_range").toString());
            xlsx.write(row, 3, query.value("output_range").toString());
            xlsx.write(row, 4, query.value("resolution").toString());
            xlsx.write(row, 5, query.value("sampling_rate").toString());
            xlsx.write(row, 6, query.value("accuracy").toString());
            xlsx.write(row, 7, query.value("input_impedance").toString());
            xlsx.write(row, 8, query.value("output_impedance").toString());
            xlsx.write(row, 9, query.value("isolation_voltage").toString());
            xlsx.write(row, 10, query.value("power_supply").toString());
            xlsx.write(row, 11, query.value("power_consumption").toString());
            xlsx.write(row, 12, query.value("dimensions").toString());
            xlsx.write(row, 13, query.value("weight").toString());
            xlsx.write(row, 14, query.value("operating_temperature").toString());
            xlsx.write(row, 15, query.value("driver_support").toString());
            xlsx.write(row, 16, query.value("sdk_support").toString());
            exportedCount++;
            row++;
        }
    }
}

bool Board_JiGuang::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setPatternBackgroundColor(QColor(79, 129, 189));
    headerFormat.setFontColor(Qt::white);

    QXlsx::Format exampleFormat;
    exampleFormat.setFontColor(QColor(128, 128, 128));
    exampleFormat.setFontItalic(true);

    // 1. 板卡基本信息表
    xlsx.addSheet("板卡基本信息");
    QStringList mainHeaders = {"型号ID", "通道类型", "通道数", "总线类型", "板卡类型", "连接器", "成本",
                               "图片路径1", "图片路径2", "图片路径3", "图片路径4", "功能描述"};
    for (int col = 0; col < mainHeaders.size(); ++col) {
        xlsx.write(1, col + 1, mainHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    // 示例数据
    xlsx.write(2, 1, "BJG10001", exampleFormat);
    xlsx.write(2, 2, "AI", exampleFormat);
    xlsx.write(2, 3, 16, exampleFormat);
    xlsx.write(2, 4, "PCIe", exampleFormat);
    xlsx.write(2, 5, "数据采集卡", exampleFormat);
    xlsx.write(2, 6, "DB37", exampleFormat);
    xlsx.write(2, 7, 2500.00, exampleFormat);
    xlsx.write(2, 8, "/images/board1.jpg", exampleFormat);
    xlsx.write(2, 9, "/images/board1_2.jpg", exampleFormat);
    xlsx.write(2, 10, "", exampleFormat);
    xlsx.write(2, 11, "", exampleFormat);
    xlsx.write(2, 12, "16通道模拟量输入采集卡", exampleFormat);

    // 2. 应用项目表
    xlsx.addSheet("应用项目");
    QStringList projHeaders = {"板卡ID", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称",
                               "项目地点", "开始日期", "结束日期", "项目预算", "状态", "备注"};
    for (int col = 0; col < projHeaders.size(); ++col) {
        xlsx.write(1, col + 1, projHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    xlsx.write(2, 1, "BJG10001", exampleFormat);
    xlsx.write(2, 2, "PROJ001", exampleFormat);
    xlsx.write(2, 3, "示例项目", exampleFormat);
    xlsx.write(2, 4, "PROJ-2024-001", exampleFormat);
    xlsx.write(2, 5, "这是一个示例项目", exampleFormat);
    xlsx.write(2, 6, "示例客户", exampleFormat);
    xlsx.write(2, 7, "北京", exampleFormat);
    xlsx.write(2, 8, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
    xlsx.write(2, 9, QDate::currentDate().addDays(30).toString("yyyy-MM-dd"), exampleFormat);
    xlsx.write(2, 10, 100000.0, exampleFormat);
    xlsx.write(2, 11, "进行中", exampleFormat);
    xlsx.write(2, 12, "示例备注", exampleFormat);

    // 3. 设备详情表
    xlsx.addSheet("设备详情");
    QStringList detailHeaders = {"板卡ID", "输入范围", "输出范围", "分辨率", "采样率", "精度",
                                 "输入阻抗", "输出阻抗", "隔离电压", "供电要求", "功耗",
                                 "尺寸", "重量", "工作温度", "驱动支持", "SDK支持"};
    for (int col = 0; col < detailHeaders.size(); ++col) {
        xlsx.write(1, col + 1, detailHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    xlsx.write(2, 1, "BJG10001", exampleFormat);
    xlsx.write(2, 2, "±10V, ±5V", exampleFormat);
    xlsx.write(2, 3, "±10V", exampleFormat);
    xlsx.write(2, 4, "16bit", exampleFormat);
    xlsx.write(2, 5, "250KS/s", exampleFormat);
    xlsx.write(2, 6, "±0.01%", exampleFormat);
    xlsx.write(2, 7, "10MΩ", exampleFormat);
    xlsx.write(2, 8, "1Ω", exampleFormat);
    xlsx.write(2, 9, "1000V", exampleFormat);
    xlsx.write(2, 10, "+5V/+12V", exampleFormat);
    xlsx.write(2, 11, "5W", exampleFormat);
    xlsx.write(2, 12, "130×100mm", exampleFormat);
    xlsx.write(2, 13, "150g", exampleFormat);
    xlsx.write(2, 14, "-20℃~70℃", exampleFormat);
    xlsx.write(2, 15, "Windows/Linux", exampleFormat);
    xlsx.write(2, 16, "C/C++/Python", exampleFormat);

    if (xlsx.saveAs(fileName)) {
        qDebug() << "模板文件创建成功:" << fileName;
        return true;
    } else {
        return false;
    }
}

bool Board_JiGuang::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    if (!xlsx.selectSheet("板卡基本信息")) {
        errorMsg = "Excel文件中缺少'板卡基本信息'工作表！";
        return false;
    }

    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QString firstBoardId = safeReadString(mainSheet, 2, 1);
    if (firstBoardId.isEmpty()) {
        errorMsg = "板卡基本信息表中没有数据！";
        return false;
    }

    if (!firstBoardId.startsWith("BJG")) {
        errorMsg = "型号ID格式不正确，应以BJG开头！";
        return false;
    }

    return true;
}

QString Board_JiGuang::generateNewBoardId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("BJG%1").arg(timestamp);
}

QString Board_JiGuang::getNextProjectId(const QString &boardId)
{
    if (!checkDatabaseConnection()) return "PROJ001";

    QSqlQuery query(db);
    QString sql = QString("SELECT MAX(CAST(SUBSTR(project_id, 5) AS INTEGER)) FROM board_jiguang_project_table WHERE board_id = '%1'").arg(boardId);

    if (query.exec(sql) && query.next()) {
        int maxId = query.value(0).toInt();
        return QString("PROJ%1").arg(maxId + 1, 3, 10, QChar('0'));
    }

    return "PROJ001";
}

QVariant Board_JiGuang::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    return sheet->read(row, col);
}

QString Board_JiGuang::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Board_JiGuang::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    int result = value.toInt(&ok);
    return ok ? result : 0;
}

double Board_JiGuang::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    double result = value.toDouble(&ok);
    return ok ? result : 0.0;
}

QDate Board_JiGuang::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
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
