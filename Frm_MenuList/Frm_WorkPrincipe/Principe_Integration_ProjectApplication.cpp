#include "Principe_Integration_ProjectApplication.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QLabel>
#include <QDate>

#include "xlsxdocument.h"
#include "xlsxformat.h"

Principe_Integration_ProjectApplication::Principe_Integration_ProjectApplication(const QString &deviceId,
                                                                                   const QString &brand,
                                                                                   QWidget *parent)
    : QDialog(parent)
    , m_deviceId(deviceId)
    , m_brand(brand)
{
    db = QSqlDatabase::database();
    setupUI();
    setWindowTitle(QString("应用项目管理 - %1 (%2)").arg(deviceId).arg(brand));
    loadProjects();
}

Principe_Integration_ProjectApplication::~Principe_Integration_ProjectApplication()
{
}

void Principe_Integration_ProjectApplication::setupUI()
{
    setMinimumSize(950, 650);
    resize(1000, 700);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    // ==================== 设备信息 ====================
    QGroupBox *deviceGroup = new QGroupBox("设备信息");
    QHBoxLayout *deviceLayout = new QHBoxLayout(deviceGroup);
    deviceLayout->addWidget(new QLabel(QString("<b>型号ID:</b> %1").arg(m_deviceId)));
    deviceLayout->addWidget(new QLabel(QString("<b>品牌厂家:</b> %1").arg(m_brand)));
    deviceLayout->addStretch();
    mainLayout->addWidget(deviceGroup);
    
    // ==================== 搜索区域 ====================
    QGroupBox *searchGroup = new QGroupBox("搜索条件");
    QHBoxLayout *searchLayout = new QHBoxLayout(searchGroup);
    
    searchLayout->addWidget(new QLabel("关键字:"));
    editSearch = new QLineEdit();
    editSearch->setPlaceholderText("项目名称/编号/客户");
    editSearch->setMinimumWidth(200);
    searchLayout->addWidget(editSearch);
    
    searchLayout->addWidget(new QLabel("状态:"));
    comboStatus = new QComboBox();
    comboStatus->addItems({"全部", "进行中", "已完成", "已暂停", "已取消"});
    comboStatus->setMinimumWidth(100);
    searchLayout->addWidget(comboStatus);
    
    btnSearch = new QPushButton("🔍 搜索");
    connect(btnSearch, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onSearchClicked);
    searchLayout->addWidget(btnSearch);
    
    btnReset = new QPushButton("重置");
    connect(btnReset, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onResetClicked);
    searchLayout->addWidget(btnReset);
    
    searchLayout->addStretch();
    mainLayout->addWidget(searchGroup);
    
    // ==================== 工具栏 ====================
    QHBoxLayout *toolLayout = new QHBoxLayout();
    
    btnAdd = new QPushButton("➕ 新增项目");
    btnAdd->setStyleSheet("QPushButton { background: #27ae60; color: white; font-weight: bold; padding: 8px 15px; }"
                         "QPushButton:hover { background: #219a52; }");
    connect(btnAdd, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onAddProjectClicked);
    toolLayout->addWidget(btnAdd);
    
    btnEdit = new QPushButton("✏️ 编辑");
    connect(btnEdit, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onEditProjectClicked);
    toolLayout->addWidget(btnEdit);
    
    btnDelete = new QPushButton("🗑️ 删除");
    btnDelete->setStyleSheet("QPushButton:hover { background: #e74c3c; color: white; }");
    connect(btnDelete, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onDeleteProjectClicked);
    toolLayout->addWidget(btnDelete);
    
    toolLayout->addSpacing(30);
    
    btnRefresh = new QPushButton("🔄 刷新");
    connect(btnRefresh, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onRefreshClicked);
    toolLayout->addWidget(btnRefresh);
    
    btnExport = new QPushButton("📥 导出Excel");
    connect(btnExport, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onExportClicked);
    toolLayout->addWidget(btnExport);
    
    toolLayout->addStretch();
    mainLayout->addLayout(toolLayout);
    
    // ==================== 表格 ====================
    projectTable = new QTableWidget();
    projectTable->setColumnCount(11);
    projectTable->setHorizontalHeaderLabels({
        "序号", "项目ID", "项目名称", "项目编号", "项目描述",
        "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"
    });
    
    projectTable->horizontalHeader()->setStretchLastSection(true);
    projectTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projectTable->setSelectionMode(QAbstractItemView::SingleSelection);
    projectTable->setAlternatingRowColors(true);
    projectTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projectTable->setContextMenuPolicy(Qt::CustomContextMenu);
    projectTable->verticalHeader()->setDefaultSectionSize(35);
    projectTable->verticalHeader()->setVisible(false);
    
    projectTable->setColumnWidth(0, 50);
    projectTable->setColumnWidth(1, 120);
    projectTable->setColumnWidth(2, 180);
    projectTable->setColumnWidth(3, 120);
    projectTable->setColumnWidth(4, 200);
    projectTable->setColumnWidth(5, 120);
    projectTable->setColumnWidth(6, 100);
    projectTable->setColumnWidth(7, 100);
    projectTable->setColumnWidth(8, 100);
    projectTable->setColumnWidth(9, 80);
    
    connect(projectTable, &QTableWidget::cellDoubleClicked, 
            this, &Principe_Integration_ProjectApplication::onTableDoubleClicked);
    connect(projectTable, &QTableWidget::customContextMenuRequested, 
            this, &Principe_Integration_ProjectApplication::onTableRightClicked);
    
    mainLayout->addWidget(projectTable);
    
    // ==================== 底部按钮 ====================
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();
    
    btnClose = new QPushButton("关闭");
    btnClose->setMinimumWidth(100);
    connect(btnClose, &QPushButton::clicked, this, &Principe_Integration_ProjectApplication::onCloseClicked);
    bottomLayout->addWidget(btnClose);
    
    mainLayout->addLayout(bottomLayout);
    
    // ==================== 右键菜单 ====================
    contextMenu = new QMenu(this);
    QAction *actEdit = contextMenu->addAction("✏️ 编辑项目");
    QAction *actDelete = contextMenu->addAction("🗑️ 删除项目");
    contextMenu->addSeparator();
    QAction *actChangeStatus = contextMenu->addAction("🔄 更改状态");
    
    connect(actEdit, &QAction::triggered, this, &Principe_Integration_ProjectApplication::onEditProjectClicked);
    connect(actDelete, &QAction::triggered, this, &Principe_Integration_ProjectApplication::onDeleteProjectClicked);
}

void Principe_Integration_ProjectApplication::loadProjects()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    
    projectTable->setRowCount(0);
    
    QString sql = "SELECT project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, status, remarks "
                  "FROM principe_integration_project_table WHERE device_id = ?";
    
    QString keyword = editSearch->text().trimmed();
    QString status = comboStatus->currentText();
    
    if (!keyword.isEmpty()) {
        sql += " AND (project_name LIKE ? OR project_code LIKE ? OR customer_name LIKE ?)";
    }
    if (status != "全部") {
        sql += " AND status = ?";
    }
    sql += " ORDER BY start_date DESC";
    
    QSqlQuery query(db);
    query.prepare(sql);
    query.addBindValue(m_deviceId);
    
    if (!keyword.isEmpty()) {
        QString likeKeyword = "%" + keyword + "%";
        query.addBindValue(likeKeyword);
        query.addBindValue(likeKeyword);
        query.addBindValue(likeKeyword);
    }
    if (status != "全部") {
        query.addBindValue(status);
    }
    
    if (query.exec()) {
        int rowNum = 0;
        while (query.next()) {
            int row = projectTable->rowCount();
            projectTable->insertRow(row);
            
            // 序号
            QTableWidgetItem *numItem = new QTableWidgetItem(QString::number(++rowNum));
            numItem->setTextAlignment(Qt::AlignCenter);
            projectTable->setItem(row, 0, numItem);
            
            // 其他数据
            for (int col = 0; col < 10; col++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(col).toString());
                if (col == 0 || col == 6 || col == 7 || col == 8) {
                    item->setTextAlignment(Qt::AlignCenter);
                }
                projectTable->setItem(row, col + 1, item);
                
                // 状态列颜色
                if (col == 8) {
                    QString st = query.value(col).toString();
                    if (st == "进行中") {
                        item->setBackground(QColor("#ddf4ff"));
                        item->setForeground(QColor("#0969da"));
                    } else if (st == "已完成") {
                        item->setBackground(QColor("#dafbe1"));
                        item->setForeground(QColor("#1a7f37"));
                    } else if (st == "已暂停") {
                        item->setBackground(QColor("#fff5d0"));
                        item->setForeground(QColor("#9a6700"));
                    } else if (st == "已取消") {
                        item->setBackground(QColor("#ffebe9"));
                        item->setForeground(QColor("#cf222e"));
                    }
                }
            }
        }
    }
}

void Principe_Integration_ProjectApplication::onSearchClicked()
{
    loadProjects();
}

void Principe_Integration_ProjectApplication::onResetClicked()
{
    editSearch->clear();
    comboStatus->setCurrentIndex(0);
    loadProjects();
}

void Principe_Integration_ProjectApplication::onAddProjectClicked()
{
    bool ok;
    QString projectName = QInputDialog::getText(this, "新增应用项目", "项目名称*:", 
                                                 QLineEdit::Normal, "", &ok);
    if (!ok || projectName.trimmed().isEmpty()) return;
    
    QString projectCode = QInputDialog::getText(this, "新增应用项目", "项目编号:", 
                                                 QLineEdit::Normal, "", &ok);
    if (!ok) return;
    
    QString customerName = QInputDialog::getText(this, "新增应用项目", "客户名称:", 
                                                  QLineEdit::Normal, "", &ok);
    if (!ok) return;
    
    QString projectLocation = QInputDialog::getText(this, "新增应用项目", "项目地点:", 
                                                     QLineEdit::Normal, "", &ok);
    if (!ok) return;
    
    QString projectId = generateProjectId();
    
    QSqlQuery query(db);
    query.prepare("INSERT INTO principe_integration_project_table "
                 "(project_id, device_id, project_name, project_code, customer_name, "
                 "project_location, start_date, status, create_time) "
                 "VALUES (?, ?, ?, ?, ?, ?, date('now'), '进行中', datetime('now'))");
    query.addBindValue(projectId);
    query.addBindValue(m_deviceId);
    query.addBindValue(projectName.trimmed());
    query.addBindValue(projectCode.trimmed());
    query.addBindValue(customerName.trimmed());
    query.addBindValue(projectLocation.trimmed());
    
    if (query.exec()) {
        QMessageBox::information(this, "成功", QString("项目添加成功！\n项目ID: %1").arg(projectId));
        loadProjects();
    } else {
        QMessageBox::warning(this, "添加失败", "项目添加失败: " + query.lastError().text());
    }
}

void Principe_Integration_ProjectApplication::onEditProjectClicked()
{
    int row = projectTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "提示", "请先选择一个项目");
        return;
    }
    
    QString projectId = projectTable->item(row, 1)->text();
    QString currentName = projectTable->item(row, 2)->text();
    
    bool ok;
    QString newName = QInputDialog::getText(this, "编辑项目", "项目名称:", 
                                            QLineEdit::Normal, currentName, &ok);
    if (!ok || newName.trimmed().isEmpty()) return;
    
    QSqlQuery query(db);
    query.prepare("UPDATE principe_integration_project_table SET project_name = ?, update_time = datetime('now') WHERE project_id = ?");
    query.addBindValue(newName.trimmed());
    query.addBindValue(projectId);
    
    if (query.exec()) {
        QMessageBox::information(this, "成功", "项目信息更新成功！");
        loadProjects();
    } else {
        QMessageBox::warning(this, "更新失败", "项目更新失败: " + query.lastError().text());
    }
}

void Principe_Integration_ProjectApplication::onDeleteProjectClicked()
{
    int row = projectTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "提示", "请先选择一个项目");
        return;
    }
    
    QString projectId = projectTable->item(row, 1)->text();
    QString projectName = projectTable->item(row, 2)->text();
    
    if (QMessageBox::question(this, "确认删除", 
        QString("确定要删除项目 \"%1\" 吗？\n\n此操作不可恢复！").arg(projectName),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return;
    }
    
    QSqlQuery query(db);
    query.prepare("DELETE FROM principe_integration_project_table WHERE project_id = ?");
    query.addBindValue(projectId);
    
    if (query.exec()) {
        QMessageBox::information(this, "成功", "项目删除成功！");
        loadProjects();
    } else {
        QMessageBox::warning(this, "删除失败", "项目删除失败: " + query.lastError().text());
    }
}

void Principe_Integration_ProjectApplication::onRefreshClicked()
{
    loadProjects();
}

void Principe_Integration_ProjectApplication::onExportClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出应用项目",
        QDir::homePath() + QString("/应用项目_%1_%2.xlsx").arg(m_deviceId).arg(QDate::currentDate().toString("yyyyMMdd")),
        "Excel文件 (*.xlsx)");
    
    if (fileName.isEmpty()) return;
    
    QXlsx::Document xlsx;
    
    // 标题
    QXlsx::Format titleFormat;
    titleFormat.setFontSize(16);
    titleFormat.setFontBold(true);
    titleFormat.setFontColor(QColor("#2c5aa0"));
    titleFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    xlsx.write(1, 1, QString("应用项目列表 - %1").arg(m_deviceId), titleFormat);
    xlsx.mergeCells("A1:K1");
    
    // 生成时间
    QXlsx::Format timeFormat;
    timeFormat.setFontSize(10);
    timeFormat.setFontColor(QColor("#666666"));
    xlsx.write(2, 1, QString("导出时间: %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")), timeFormat);
    xlsx.mergeCells("A2:K2");
    
    // 表头
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(11);
    headerFormat.setPatternBackgroundColor(QColor("#2c5aa0"));
    headerFormat.setFontColor(Qt::white);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    
    QStringList headers = {"序号", "项目ID", "项目名称", "项目编号", "项目描述",
                          "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"};
    for (int col = 0; col < headers.size(); col++) {
        xlsx.write(4, col + 1, headers[col], headerFormat);
    }
    
    // 数据
    QXlsx::Format dataFormat;
    dataFormat.setBorderStyle(QXlsx::Format::BorderThin);
    dataFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    
    for (int row = 0; row < projectTable->rowCount(); row++) {
        for (int col = 0; col < projectTable->columnCount(); col++) {
            QTableWidgetItem *item = projectTable->item(row, col);
            xlsx.write(row + 5, col + 1, item ? item->text() : "", dataFormat);
        }
    }
    
    // 列宽
    xlsx.setColumnWidth(1, 8);
    xlsx.setColumnWidth(2, 15);
    xlsx.setColumnWidth(3, 25);
    xlsx.setColumnWidth(4, 15);
    xlsx.setColumnWidth(5, 30);
    xlsx.setColumnWidth(6, 15);
    xlsx.setColumnWidth(7, 12);
    xlsx.setColumnWidth(8, 12);
    xlsx.setColumnWidth(9, 12);
    xlsx.setColumnWidth(10, 10);
    xlsx.setColumnWidth(11, 20);
    
    if (xlsx.saveAs(fileName)) {
        QMessageBox::information(this, "导出成功", "项目列表已导出到:\n" + fileName);
    } else {
        QMessageBox::warning(this, "导出失败", "文件导出失败，请检查文件路径和权限");
    }
}

void Principe_Integration_ProjectApplication::onTableDoubleClicked(int row, int col)
{
    Q_UNUSED(row);
    Q_UNUSED(col);
    onEditProjectClicked();
}

void Principe_Integration_ProjectApplication::onTableRightClicked(const QPoint &pos)
{
    if (projectTable->itemAt(pos)) {
        contextMenu->exec(projectTable->viewport()->mapToGlobal(pos));
    }
}

void Principe_Integration_ProjectApplication::onCloseClicked()
{
    accept();
}

QString Principe_Integration_ProjectApplication::generateProjectId()
{
    QSqlQuery query(db);
    query.exec(QString("SELECT COUNT(*) FROM principe_integration_project_table WHERE device_id = '%1'").arg(m_deviceId));
    
    int count = 0;
    if (query.next()) {
        count = query.value(0).toInt();
    }
    
    return QString("%1_PRJ%2").arg(m_deviceId).arg(count + 1, 3, 10, QChar('0'));
}
