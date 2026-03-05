#include "Board_KaiRui.h"
#include "ui_Board_KaiRui.h"
#include "App_DBTableList.h"
#include "Board_KaiRui_ProjectApplication.h"
#include "Board_KaiRui_DeviceDetail.h"
#include "Board_KaiRui_EditDialog.h"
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

Board_KaiRui::Board_KaiRui(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Board_KaiRui),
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
    connect(ui->importButton, &QPushButton::clicked, this, &Board_KaiRui::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Board_KaiRui::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Board_KaiRui::onDownloadTemplateClicked);
}

Board_KaiRui::~Board_KaiRui()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    delete model;
    delete ui;
}

void Board_KaiRui::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(60);
    ui->tableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Board_KaiRui::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Board_KaiRui::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Board_KaiRui::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Board_KaiRui::onAddButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Board_KaiRui::onDeleteButtonClicked);

    // 设置搜索条件下拉框
    ui->searchConditionCombo->addItem("型号ID", "board_id");
    ui->searchConditionCombo->addItem("通道类型", "channel_type");
    ui->searchConditionCombo->addItem("总线类型", "bus_type");
    ui->searchConditionCombo->addItem("板卡类型", "board_type");
    ui->searchConditionCombo->addItem("连接器", "connector_type");
    ui->searchConditionCombo->addItem("功能描述", "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Board_KaiRui::onSelectAllClicked);
}

void Board_KaiRui::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Board_KaiRui::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Board_KaiRui::onSubTableResetClicked);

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

void Board_KaiRui::updateSubTableFields()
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

QString Board_KaiRui::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    QString field = ui->searchConditionCombo->currentData().toString();
    QString condition = QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
    return condition;
}

QString Board_KaiRui::buildSubTableSearchCondition()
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
                "SELECT DISTINCT board_id FROM board_kairui_project_table "
                "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND board_id IN ("
                "SELECT DISTINCT board_id FROM board_kairui_project_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Board_KaiRui::initDatabase()
{
    db = App_DBBase::getDatabase("Board_KaiRui");
    if (!db.open()) {
        showErrorMessage("数据库错误", "数据库连接失败: " + db.lastError().text());
    } else {
        qDebug() << "凯瑞板卡数据库连接成功";
    }
}

void Board_KaiRui::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = App_DBTableList::getBoardKaiRuiColumnNames();
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    QList<int> widths = App_DBTableList::getBoardKaiRuiColumnWidths();
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Board_KaiRui::initDelegate()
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

void Board_KaiRui::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex);
    int column = index.column();
    int row = index.row();

    QString boardId = model->item(row, 2)->text();
    QString channelType = model->item(row, 3)->text();

    switch (column) {
    case 10:
    {
        Board_KaiRui_ProjectApplication *dialog = new Board_KaiRui_ProjectApplication(boardId, channelType, this);
        dialog->show();
    }
    break;
    case 11:
    {
        Board_KaiRui_DeviceDetail *dialog = new Board_KaiRui_DeviceDetail(boardId, channelType, this);
        dialog->show();
    }
    break;
    case 13:
    {
        Board_KaiRui_EditDialog *dialog = new Board_KaiRui_EditDialog(boardId, channelType, model, row, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage("操作成功", "板卡信息已更新:" + boardId);
            ui->tableView->viewport()->update();
        }
    }
    break;
    }
}

void Board_KaiRui::onValueChanged(const QString &value)
{
    QModelIndex index = ui->tableView->currentIndex();
    if (index.column() == 0) {
        Q_UNUSED(value);
        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString("已选中: %1 项").arg(selectedCount));
    }
}

void Board_KaiRui::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Board_KaiRui::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = "SELECT board_id, channel_type, channel_count, bus_type, board_type, "
                  "connector_type, cost, image_path1, description "
                  "FROM board_kairui_main_table " + whereClause + " ORDER BY create_time DESC";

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

QString Board_KaiRui::findImageFromOtherLocations(const QString &boardId)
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

void Board_KaiRui::setItemAlignment(int row)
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

void Board_KaiRui::onSearchButtonClicked()
{
    QString condition = buildSearchCondition();
    loadDataFromDatabase(condition);
}

void Board_KaiRui::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    ui->searchConditionCombo->setCurrentIndex(0);
    loadDataFromDatabase();
}

void Board_KaiRui::onAddButtonClicked()
{
    Board_KaiRui_EditDialog *dialog = new Board_KaiRui_EditDialog("", "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        loadDataFromDatabase();
    }
}

void Board_KaiRui::onDeleteButtonClicked()
{
    deleteSelectedBoards();
}

void Board_KaiRui::onSelectAllClicked(bool checked)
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

void Board_KaiRui::onSubTableSearchClicked()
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
            testSql = QString("SELECT COUNT(DISTINCT board_id) FROM board_kairui_project_table WHERE "
                              "(project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' "
                              "OR customer_name LIKE '%%1%' OR remarks LIKE '%%1%')").arg(keyword);
        } else {
            testSql = QString("SELECT COUNT(DISTINCT board_id) FROM board_kairui_project_table WHERE %1 LIKE '%%2%'").arg(field).arg(keyword);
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

void Board_KaiRui::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    ui->subTableSearchTypeCombo->setCurrentIndex(0);
    updateSubTableFields();
    loadDataFromDatabase();
}

void Board_KaiRui::deleteSelectedBoards()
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
            QString deleteProjectSql = "DELETE FROM board_kairui_project_table WHERE board_id = ?";
            query.prepare(deleteProjectSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除应用项目记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }

            // 删除设备详情记录
            QString deleteDetailSql = "DELETE FROM board_kairui_detail_table WHERE board_id = ?";
            query.prepare(deleteDetailSql);
            query.addBindValue(boardId);
            if (!query.exec()) {
                success = false;
                errorMsg = QString("删除设备详情记录失败 (板卡ID: %1): %2").arg(boardId).arg(query.lastError().text());
                break;
            }

            // 删除主表记录
            QString deleteMainSql = "DELETE FROM board_kairui_main_table WHERE board_id = ?";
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

void Board_KaiRui::refreshTable()
{
    loadDataFromDatabase();
}

int Board_KaiRui::getSelectedCount()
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

QList<QString> Board_KaiRui::getSelectedBoardIds()
{
    QList<QString> selectedIds;
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *item = model->item(row, 0);
        if (item && item->text() == checkBoxChecked) {
            QStandardItem *idItem = model->item(row, 2);
            if (idItem) {
                selectedIds.append(idItem->text());
            }
        }
    }
    return selectedIds;
}

bool Board_KaiRui::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage("数据库错误", "数据库连接已断开: " + db.lastError().text());
            return false;
        }
    }
    return true;
}

void Board_KaiRui::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Board_KaiRui::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

QString Board_KaiRui::generateNewBoardId()
{
    if (!checkDatabaseConnection()) {
        return "KR001";
    }

    QSqlQuery query(db);
    QString sql = "SELECT board_id FROM board_kairui_main_table WHERE board_id LIKE 'KR%' ORDER BY board_id DESC LIMIT 1";

    if (query.exec(sql) && query.next()) {
        QString lastId = query.value(0).toString();
        // 提取数字部分并加1
        QString numStr = lastId.mid(2);
        int num = numStr.toInt() + 1;
        return QString("KR%1").arg(num, 3, 10, QChar('0'));
    }

    return "KR001";
}

QString Board_KaiRui::getNextProjectId(const QString &boardId)
{
    if (!checkDatabaseConnection()) {
        return boardId + "_P001";
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id FROM board_kairui_project_table WHERE board_id = '%1' ORDER BY project_id DESC LIMIT 1").arg(boardId);

    if (query.exec(sql) && query.next()) {
        QString lastId = query.value(0).toString();
        // 提取数字部分并加1
        int lastIndex = lastId.lastIndexOf("_P");
        if (lastIndex != -1) {
            QString numStr = lastId.mid(lastIndex + 2);
            int num = numStr.toInt() + 1;
            return QString("%1_P%2").arg(boardId).arg(num, 3, 10, QChar('0'));
        }
    }

    return boardId + "_P001";
}

// ==================== 导入导出功能 ====================

void Board_KaiRui::onImportExcelClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择Excel文件", "",
                                                    "Excel Files (*.xlsx *.xls);;All Files (*)");
    if (fileName.isEmpty()) {
        return;
    }

    if (importFromExcel(fileName)) {
        showInfoMessage("导入成功", "数据已成功导入！");
        loadDataFromDatabase();
    }
}

void Board_KaiRui::onExportExcelClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存Excel文件",
                                                    QString("凯瑞板卡数据_%1.xlsx").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")),
                                                    "Excel Files (*.xlsx);;All Files (*)");
    if (fileName.isEmpty()) {
        return;
    }

    if (exportToExcel(fileName)) {
        showInfoMessage("导出成功", QString("数据已导出到:\n%1").arg(fileName));
    }
}

void Board_KaiRui::onDownloadTemplateClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存模板文件",
                                                    "凯瑞板卡导入模板.xlsx",
                                                    "Excel Files (*.xlsx);;All Files (*)");
    if (fileName.isEmpty()) {
        return;
    }

    if (createTemplateFile(fileName)) {
        showInfoMessage("下载成功", QString("模板文件已保存到:\n%1").arg(fileName));
    }
}

bool Board_KaiRui::importFromExcel(const QString &fileName)
{
    QXlsx::Document xlsx(fileName);
    if (!xlsx.load()) {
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
        showErrorMessage("数据库错误", "无法开始事务");
        return false;
    }

    QSqlQuery query(db);
    int totalImported = 0;
    bool success = true;

    // 导入主表数据
    int mainCount = 0;
    if (!importMainTableData(xlsx, db, query, mainCount)) {
        success = false;
    }
    totalImported += mainCount;

    // 导入项目数据
    if (success) {
        int projectCount = 0;
        if (!importProjectData(xlsx, db, query, projectCount)) {
            success = false;
        }
        totalImported += projectCount;
    }

    // 导入详情数据
    if (success) {
        int detailCount = 0;
        if (!importDetailData(xlsx, db, query, detailCount)) {
            success = false;
        }
        totalImported += detailCount;
    }

    if (success) {
        if (db.commit()) {
            return true;
        } else {
            showErrorMessage("导入错误", "提交事务失败: " + db.lastError().text());
            db.rollback();
            return false;
        }
    } else {
        db.rollback();
        return false;
    }
}

bool Board_KaiRui::exportToExcel(const QString &fileName)
{
    QXlsx::Document xlsx;
    int totalExported = 0;

    // 导出主表数据
    int mainCount = 0;
    exportMainTableData(xlsx, mainCount);
    totalExported += mainCount;

    // 导出项目数据
    int projectCount = 0;
    exportProjectData(xlsx, projectCount);
    totalExported += projectCount;

    // 导出详情数据
    int detailCount = 0;
    exportDetailData(xlsx, detailCount);
    totalExported += detailCount;

    if (xlsx.saveAs(fileName)) {
        return true;
    } else {
        showErrorMessage("导出错误", "无法保存Excel文件！");
        return false;
    }
}

bool Board_KaiRui::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    // 主表数据模板
    xlsx.addSheet("主表数据");
    xlsx.selectSheet("主表数据");
    QStringList mainHeaders = {"型号ID", "通道类型", "通道数", "总线类型", "板卡类型", 
                               "连接器", "成本", "功能描述", "图片路径1", "图片路径2", "图片路径3", "图片路径4"};
    for (int i = 0; i < mainHeaders.size(); ++i) {
        xlsx.write(1, i + 1, mainHeaders[i]);
    }
    // 添加示例数据
    xlsx.write(2, 1, "KR001");
    xlsx.write(2, 2, "AI");
    xlsx.write(2, 3, 16);
    xlsx.write(2, 4, "PCIe");
    xlsx.write(2, 5, "数据采集卡");
    xlsx.write(2, 6, "DB37");
    xlsx.write(2, 7, 2500.00);
    xlsx.write(2, 8, "16通道模拟量输入采集卡");

    // 应用项目模板
    xlsx.addSheet("应用项目");
    xlsx.selectSheet("应用项目");
    QStringList projectHeaders = {"板卡ID", "项目ID", "项目名称", "项目编号", "项目描述", 
                                  "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"};
    for (int i = 0; i < projectHeaders.size(); ++i) {
        xlsx.write(1, i + 1, projectHeaders[i]);
    }

    // 设备详情模板
    xlsx.addSheet("设备详情");
    xlsx.selectSheet("设备详情");
    QStringList detailHeaders = {"板卡ID", "技术参数", "设计特点", "应用领域", "接口说明", 
                                 "电气特性", "环境参数", "当前版本"};
    for (int i = 0; i < detailHeaders.size(); ++i) {
        xlsx.write(1, i + 1, detailHeaders[i]);
    }

    return xlsx.saveAs(fileName);
}

bool Board_KaiRui::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    // 检查必要的Sheet是否存在
    QStringList sheets = xlsx.sheetNames();
    if (!sheets.contains("主表数据")) {
        errorMsg = "缺少【主表数据】工作表";
        return false;
    }
    return true;
}

bool Board_KaiRui::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    xlsx.selectSheet("主表数据");
    QXlsx::Worksheet *sheet = xlsx.currentWorksheet();
    if (!sheet) {
        return false;
    }

    importedCount = 0;
    int row = 2; // 从第2行开始（跳过表头）

    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) {
            break;
        }

        QString sql = "INSERT OR REPLACE INTO board_kairui_main_table "
                      "(board_id, channel_type, channel_count, bus_type, board_type, "
                      "connector_type, cost, description, image_path1, image_path2, image_path3, image_path4, "
                      "status, create_time) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1, datetime('now'))";
        
        query.prepare(sql);
        query.addBindValue(boardId);
        query.addBindValue(safeReadString(sheet, row, 2));
        query.addBindValue(safeReadInt(sheet, row, 3));
        query.addBindValue(safeReadString(sheet, row, 4));
        query.addBindValue(safeReadString(sheet, row, 5));
        query.addBindValue(safeReadString(sheet, row, 6));
        query.addBindValue(safeReadDouble(sheet, row, 7));
        query.addBindValue(safeReadString(sheet, row, 8));
        query.addBindValue(safeReadString(sheet, row, 9));
        query.addBindValue(safeReadString(sheet, row, 10));
        query.addBindValue(safeReadString(sheet, row, 11));
        query.addBindValue(safeReadString(sheet, row, 12));

        if (!query.exec()) {
            showErrorMessage("导入错误", QString("导入主表第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Board_KaiRui::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    if (!xlsx.selectSheet("应用项目")) {
        return true; // 没有此Sheet不算错误
    }

    QXlsx::Worksheet *sheet = xlsx.currentWorksheet();
    if (!sheet) {
        return true;
    }

    importedCount = 0;
    int row = 2;

    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) {
            break;
        }

        QString sql = "INSERT INTO board_kairui_project_table "
                      "(board_id, project_id, project_name, project_code, project_description, "
                      "customer_name, project_location, start_date, end_date, status, remarks) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
        
        query.prepare(sql);
        query.addBindValue(boardId);
        query.addBindValue(safeReadString(sheet, row, 2));
        query.addBindValue(safeReadString(sheet, row, 3));
        query.addBindValue(safeReadString(sheet, row, 4));
        query.addBindValue(safeReadString(sheet, row, 5));
        query.addBindValue(safeReadString(sheet, row, 6));
        query.addBindValue(safeReadString(sheet, row, 7));
        query.addBindValue(safeReadDate(sheet, row, 8));
        query.addBindValue(safeReadDate(sheet, row, 9));
        query.addBindValue(safeReadString(sheet, row, 10));
        query.addBindValue(safeReadString(sheet, row, 11));

        if (!query.exec()) {
            showErrorMessage("导入错误", QString("导入项目第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

bool Board_KaiRui::importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    if (!xlsx.selectSheet("设备详情")) {
        return true;
    }

    QXlsx::Worksheet *sheet = xlsx.currentWorksheet();
    if (!sheet) {
        return true;
    }

    importedCount = 0;
    int row = 2;

    while (true) {
        QString boardId = safeReadString(sheet, row, 1);
        if (boardId.isEmpty()) {
            break;
        }

        QString sql = "INSERT OR REPLACE INTO board_kairui_detail_table "
                      "(board_id, technical_params, design_features, application_field, "
                      "interface_description, electrical_characteristics, environmental_params, current_version) "
                      "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
        
        query.prepare(sql);
        query.addBindValue(boardId);
        query.addBindValue(safeReadString(sheet, row, 2));
        query.addBindValue(safeReadString(sheet, row, 3));
        query.addBindValue(safeReadString(sheet, row, 4));
        query.addBindValue(safeReadString(sheet, row, 5));
        query.addBindValue(safeReadString(sheet, row, 6));
        query.addBindValue(safeReadString(sheet, row, 7));
        query.addBindValue(safeReadString(sheet, row, 8));

        if (!query.exec()) {
            showErrorMessage("导入错误", QString("导入详情第%1行失败: %2").arg(row).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    return true;
}

void Board_KaiRui::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("主表数据");
    xlsx.selectSheet("主表数据");

    // 写入表头
    QStringList headers = {"型号ID", "通道类型", "通道数", "总线类型", "板卡类型", 
                           "连接器", "成本", "功能描述", "图片路径1", "图片路径2", "图片路径3", "图片路径4"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i]);
    }

    if (!checkDatabaseConnection()) {
        exportedCount = 0;
        return;
    }

    QSqlQuery query(db);
    QString sql = "SELECT board_id, channel_type, channel_count, bus_type, board_type, "
                  "connector_type, cost, description, image_path1, image_path2, image_path3, image_path4 "
                  "FROM board_kairui_main_table WHERE status = 1 ORDER BY create_time DESC";

    if (!query.exec(sql)) {
        exportedCount = 0;
        return;
    }

    int row = 2;
    while (query.next()) {
        xlsx.write(row, 1, query.value("board_id").toString());
        xlsx.write(row, 2, query.value("channel_type").toString());
        xlsx.write(row, 3, query.value("channel_count").toInt());
        xlsx.write(row, 4, query.value("bus_type").toString());
        xlsx.write(row, 5, query.value("board_type").toString());
        xlsx.write(row, 6, query.value("connector_type").toString());
        xlsx.write(row, 7, query.value("cost").toDouble());
        xlsx.write(row, 8, query.value("description").toString());
        xlsx.write(row, 9, query.value("image_path1").toString());
        xlsx.write(row, 10, query.value("image_path2").toString());
        xlsx.write(row, 11, query.value("image_path3").toString());
        xlsx.write(row, 12, query.value("image_path4").toString());
        row++;
    }

    exportedCount = row - 2;
}

void Board_KaiRui::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("应用项目");
    xlsx.selectSheet("应用项目");

    QStringList headers = {"板卡ID", "项目ID", "项目名称", "项目编号", "项目描述", 
                           "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i]);
    }

    if (!checkDatabaseConnection()) {
        exportedCount = 0;
        return;
    }

    QSqlQuery query(db);
    QString sql = "SELECT board_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, status, remarks "
                  "FROM board_kairui_project_table ORDER BY board_id, project_id";

    if (!query.exec(sql)) {
        exportedCount = 0;
        return;
    }

    int row = 2;
    while (query.next()) {
        xlsx.write(row, 1, query.value("board_id").toString());
        xlsx.write(row, 2, query.value("project_id").toString());
        xlsx.write(row, 3, query.value("project_name").toString());
        xlsx.write(row, 4, query.value("project_code").toString());
        xlsx.write(row, 5, query.value("project_description").toString());
        xlsx.write(row, 6, query.value("customer_name").toString());
        xlsx.write(row, 7, query.value("project_location").toString());
        xlsx.write(row, 8, query.value("start_date").toString());
        xlsx.write(row, 9, query.value("end_date").toString());
        xlsx.write(row, 10, query.value("status").toString());
        xlsx.write(row, 11, query.value("remarks").toString());
        row++;
    }

    exportedCount = row - 2;
}

void Board_KaiRui::exportDetailData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet("设备详情");
    xlsx.selectSheet("设备详情");

    QStringList headers = {"板卡ID", "技术参数", "设计特点", "应用领域", "接口说明", 
                           "电气特性", "环境参数", "当前版本"};
    for (int i = 0; i < headers.size(); ++i) {
        xlsx.write(1, i + 1, headers[i]);
    }

    if (!checkDatabaseConnection()) {
        exportedCount = 0;
        return;
    }

    QSqlQuery query(db);
    QString sql = "SELECT board_id, technical_params, design_features, application_field, "
                  "interface_description, electrical_characteristics, environmental_params, current_version "
                  "FROM board_kairui_detail_table ORDER BY board_id";

    if (!query.exec(sql)) {
        exportedCount = 0;
        return;
    }

    int row = 2;
    while (query.next()) {
        xlsx.write(row, 1, query.value("board_id").toString());
        xlsx.write(row, 2, query.value("technical_params").toString());
        xlsx.write(row, 3, query.value("design_features").toString());
        xlsx.write(row, 4, query.value("application_field").toString());
        xlsx.write(row, 5, query.value("interface_description").toString());
        xlsx.write(row, 6, query.value("electrical_characteristics").toString());
        xlsx.write(row, 7, query.value("environmental_params").toString());
        xlsx.write(row, 8, query.value("current_version").toString());
        row++;
    }

    exportedCount = row - 2;
}

QVariant Board_KaiRui::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    auto cell = sheet->cellAt(row, col);
    if (!cell) return QVariant();
    return cell->value();
}

QString Board_KaiRui::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Board_KaiRui::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toInt();
}

double Board_KaiRui::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toDouble();
}

QDate Board_KaiRui::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    if (value.type() == QVariant::DateTime) {
        return value.toDateTime().date();
    } else if (value.type() == QVariant::Date) {
        return value.toDate();
    } else {
        return QDate::fromString(value.toString(), "yyyy-MM-dd");
    }
}
