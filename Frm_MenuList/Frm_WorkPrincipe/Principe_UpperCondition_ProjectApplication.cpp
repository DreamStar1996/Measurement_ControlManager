#include "Principe_UpperCondition_ProjectApplication.h"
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

Principe_UpperCondition_ProjectApplication::Principe_UpperCondition_ProjectApplication(const QString &deviceId, 
                                                                                         const QString &upperModel,
                                                                                         QWidget *parent)
    : QDialog(parent), m_deviceId(deviceId), m_upperModel(upperModel)
{
    db = QSqlDatabase::database();
    setupUI();
    setWindowTitle(QString("应用项目管理 - %1 (%2)").arg(deviceId).arg(upperModel));
    loadProjects();
}

Principe_UpperCondition_ProjectApplication::~Principe_UpperCondition_ProjectApplication() {}

void Principe_UpperCondition_ProjectApplication::setupUI()
{
    setMinimumSize(950, 650);
    resize(1000, 700);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    QGroupBox *deviceGroup = new QGroupBox("设备信息");
    QHBoxLayout *deviceLayout = new QHBoxLayout(deviceGroup);
    deviceLayout->addWidget(new QLabel(QString("<b>型号ID:</b> %1").arg(m_deviceId)));
    deviceLayout->addWidget(new QLabel(QString("<b>上位机型号:</b> %1").arg(m_upperModel)));
    deviceLayout->addStretch();
    mainLayout->addWidget(deviceGroup);
    
    QGroupBox *searchGroup = new QGroupBox("搜索条件");
    QHBoxLayout *searchLayout = new QHBoxLayout(searchGroup);
    searchLayout->addWidget(new QLabel("关键字:"));
    editSearch = new QLineEdit(); editSearch->setPlaceholderText("项目名称/编号/客户"); editSearch->setMinimumWidth(200);
    searchLayout->addWidget(editSearch);
    searchLayout->addWidget(new QLabel("状态:"));
    comboStatus = new QComboBox();
    comboStatus->addItems({"全部", "进行中", "已完成", "已暂停", "已取消"});
    searchLayout->addWidget(comboStatus);
    btnSearch = new QPushButton("🔍 搜索");
    connect(btnSearch, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onSearchClicked);
    searchLayout->addWidget(btnSearch);
    btnReset = new QPushButton("重置");
    connect(btnReset, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onResetClicked);
    searchLayout->addWidget(btnReset);
    searchLayout->addStretch();
    mainLayout->addWidget(searchGroup);
    
    QHBoxLayout *toolLayout = new QHBoxLayout();
    btnAdd = new QPushButton("➕ 新增项目");
    btnAdd->setStyleSheet("background: #27ae60; color: white; font-weight: bold; padding: 8px 15px;");
    connect(btnAdd, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onAddProjectClicked);
    toolLayout->addWidget(btnAdd);
    btnEdit = new QPushButton("✏️ 编辑");
    connect(btnEdit, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onEditProjectClicked);
    toolLayout->addWidget(btnEdit);
    btnDelete = new QPushButton("🗑️ 删除");
    connect(btnDelete, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onDeleteProjectClicked);
    toolLayout->addWidget(btnDelete);
    toolLayout->addSpacing(30);
    btnRefresh = new QPushButton("🔄 刷新");
    connect(btnRefresh, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onRefreshClicked);
    toolLayout->addWidget(btnRefresh);
    btnExport = new QPushButton("📥 导出Excel");
    connect(btnExport, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onExportClicked);
    toolLayout->addWidget(btnExport);
    toolLayout->addStretch();
    mainLayout->addLayout(toolLayout);
    
    projectTable = new QTableWidget();
    projectTable->setColumnCount(11);
    projectTable->setHorizontalHeaderLabels({"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"});
    projectTable->horizontalHeader()->setStretchLastSection(true);
    projectTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projectTable->setAlternatingRowColors(true);
    projectTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projectTable->setContextMenuPolicy(Qt::CustomContextMenu);
    projectTable->verticalHeader()->setVisible(false);
    projectTable->setColumnWidth(0, 50); projectTable->setColumnWidth(1, 120); projectTable->setColumnWidth(2, 180);
    projectTable->setColumnWidth(3, 120); projectTable->setColumnWidth(4, 200); projectTable->setColumnWidth(5, 120);
    connect(projectTable, &QTableWidget::cellDoubleClicked, this, &Principe_UpperCondition_ProjectApplication::onTableDoubleClicked);
    connect(projectTable, &QTableWidget::customContextMenuRequested, this, &Principe_UpperCondition_ProjectApplication::onTableRightClicked);
    mainLayout->addWidget(projectTable);
    
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();
    btnClose = new QPushButton("关闭"); btnClose->setMinimumWidth(100);
    connect(btnClose, &QPushButton::clicked, this, &Principe_UpperCondition_ProjectApplication::onCloseClicked);
    bottomLayout->addWidget(btnClose);
    mainLayout->addLayout(bottomLayout);
    
    contextMenu = new QMenu(this);
    connect(contextMenu->addAction("✏️ 编辑项目"), &QAction::triggered, this, &Principe_UpperCondition_ProjectApplication::onEditProjectClicked);
    connect(contextMenu->addAction("🗑️ 删除项目"), &QAction::triggered, this, &Principe_UpperCondition_ProjectApplication::onDeleteProjectClicked);
}

void Principe_UpperCondition_ProjectApplication::loadProjects()
{
    if (!db.isOpen()) return;
    projectTable->setRowCount(0);
    QString sql = "SELECT project_id, project_name, project_code, project_description, customer_name, project_location, start_date, end_date, status, remarks FROM principe_uppercondition_project_table WHERE device_id = ?";
    QString kw = editSearch->text().trimmed(), st = comboStatus->currentText();
    if (!kw.isEmpty()) sql += " AND (project_name LIKE ? OR project_code LIKE ? OR customer_name LIKE ?)";
    if (st != "全部") sql += " AND status = ?";
    sql += " ORDER BY start_date DESC";
    
    QSqlQuery query(db);
    query.prepare(sql);
    query.addBindValue(m_deviceId);
    if (!kw.isEmpty()) { QString lk = "%" + kw + "%"; query.addBindValue(lk); query.addBindValue(lk); query.addBindValue(lk); }
    if (st != "全部") query.addBindValue(st);
    
    if (query.exec()) {
        int num = 0;
        while (query.next()) {
            int row = projectTable->rowCount();
            projectTable->insertRow(row);
            QTableWidgetItem *numItem = new QTableWidgetItem(QString::number(++num));
            numItem->setTextAlignment(Qt::AlignCenter);
            projectTable->setItem(row, 0, numItem);
            for (int c = 0; c < 10; c++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(c).toString());
                if (c == 0 || c == 6 || c == 7 || c == 8) item->setTextAlignment(Qt::AlignCenter);
                projectTable->setItem(row, c + 1, item);
                if (c == 8) {
                    QString s = query.value(c).toString();
                    if (s == "进行中") { item->setBackground(QColor("#ddf4ff")); item->setForeground(QColor("#0969da")); }
                    else if (s == "已完成") { item->setBackground(QColor("#dafbe1")); item->setForeground(QColor("#1a7f37")); }
                    else if (s == "已暂停") { item->setBackground(QColor("#fff5d0")); item->setForeground(QColor("#9a6700")); }
                    else if (s == "已取消") { item->setBackground(QColor("#ffebe9")); item->setForeground(QColor("#cf222e")); }
                }
            }
        }
    }
}

void Principe_UpperCondition_ProjectApplication::onSearchClicked() { loadProjects(); }
void Principe_UpperCondition_ProjectApplication::onResetClicked() { editSearch->clear(); comboStatus->setCurrentIndex(0); loadProjects(); }

void Principe_UpperCondition_ProjectApplication::onAddProjectClicked()
{
    bool ok;
    QString name = QInputDialog::getText(this, "新增应用项目", "项目名称*:", QLineEdit::Normal, "", &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    QString code = QInputDialog::getText(this, "新增应用项目", "项目编号:", QLineEdit::Normal, "", &ok);
    QString customer = QInputDialog::getText(this, "新增应用项目", "客户名称:", QLineEdit::Normal, "", &ok);
    QString location = QInputDialog::getText(this, "新增应用项目", "项目地点:", QLineEdit::Normal, "", &ok);
    
    QString pid = generateProjectId();
    QSqlQuery query(db);
    query.prepare("INSERT INTO principe_uppercondition_project_table (project_id, device_id, project_name, project_code, customer_name, project_location, start_date, status, create_time) VALUES (?, ?, ?, ?, ?, ?, date('now'), '进行中', datetime('now'))");
    query.addBindValue(pid); query.addBindValue(m_deviceId); query.addBindValue(name.trimmed());
    query.addBindValue(code.trimmed()); query.addBindValue(customer.trimmed()); query.addBindValue(location.trimmed());
    if (query.exec()) { QMessageBox::information(this, "成功", QString("项目添加成功！\n项目ID: %1").arg(pid)); loadProjects(); }
    else QMessageBox::warning(this, "添加失败", query.lastError().text());
}

void Principe_UpperCondition_ProjectApplication::onEditProjectClicked()
{
    int row = projectTable->currentRow();
    if (row < 0) { QMessageBox::information(this, "提示", "请先选择一个项目"); return; }
    QString pid = projectTable->item(row, 1)->text();
    QString curName = projectTable->item(row, 2)->text();
    bool ok;
    QString newName = QInputDialog::getText(this, "编辑项目", "项目名称:", QLineEdit::Normal, curName, &ok);
    if (!ok || newName.trimmed().isEmpty()) return;
    QSqlQuery query(db);
    query.prepare("UPDATE principe_uppercondition_project_table SET project_name = ?, update_time = datetime('now') WHERE project_id = ?");
    query.addBindValue(newName.trimmed()); query.addBindValue(pid);
    if (query.exec()) { QMessageBox::information(this, "成功", "项目信息更新成功！"); loadProjects(); }
    else QMessageBox::warning(this, "更新失败", query.lastError().text());
}

void Principe_UpperCondition_ProjectApplication::onDeleteProjectClicked()
{
    int row = projectTable->currentRow();
    if (row < 0) { QMessageBox::information(this, "提示", "请先选择一个项目"); return; }
    QString pid = projectTable->item(row, 1)->text();
    QString name = projectTable->item(row, 2)->text();
    if (QMessageBox::question(this, "确认删除", QString("确定要删除项目 \"%1\" 吗？").arg(name), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    QSqlQuery query(db);
    query.prepare("DELETE FROM principe_uppercondition_project_table WHERE project_id = ?");
    query.addBindValue(pid);
    if (query.exec()) { QMessageBox::information(this, "成功", "项目删除成功！"); loadProjects(); }
    else QMessageBox::warning(this, "删除失败", query.lastError().text());
}

void Principe_UpperCondition_ProjectApplication::onRefreshClicked() { loadProjects(); }

void Principe_UpperCondition_ProjectApplication::onExportClicked()
{
    QString fn = QFileDialog::getSaveFileName(this, "导出应用项目", QDir::homePath() + QString("/应用项目_%1_%2.xlsx").arg(m_deviceId).arg(QDate::currentDate().toString("yyyyMMdd")), "Excel (*.xlsx)");
    if (fn.isEmpty()) return;
    QXlsx::Document xlsx;
    QXlsx::Format titleFmt; titleFmt.setFontSize(16); titleFmt.setFontBold(true); titleFmt.setFontColor(QColor("#2c5aa0"));
    xlsx.write(1, 1, QString("应用项目列表 - %1").arg(m_deviceId), titleFmt);
    xlsx.mergeCells("A1:K1");
    QXlsx::Format hdrFmt; hdrFmt.setFontBold(true); hdrFmt.setPatternBackgroundColor(QColor("#2c5aa0")); hdrFmt.setFontColor(Qt::white); hdrFmt.setBorderStyle(QXlsx::Format::BorderThin);
    QStringList hdrs = {"序号", "项目ID", "项目名称", "项目编号", "项目描述", "客户名称", "项目地点", "开始日期", "结束日期", "状态", "备注"};
    for (int c = 0; c < hdrs.size(); c++) xlsx.write(3, c + 1, hdrs[c], hdrFmt);
    QXlsx::Format dataFmt; dataFmt.setBorderStyle(QXlsx::Format::BorderThin);
    for (int r = 0; r < projectTable->rowCount(); r++)
        for (int c = 0; c < projectTable->columnCount(); c++)
            xlsx.write(r + 4, c + 1, projectTable->item(r, c) ? projectTable->item(r, c)->text() : "", dataFmt);
    xlsx.saveAs(fn);
    QMessageBox::information(this, "成功", "导出完成: " + fn);
}

void Principe_UpperCondition_ProjectApplication::onTableDoubleClicked(int, int) { onEditProjectClicked(); }
void Principe_UpperCondition_ProjectApplication::onTableRightClicked(const QPoint &pos) { if (projectTable->itemAt(pos)) contextMenu->exec(projectTable->viewport()->mapToGlobal(pos)); }
void Principe_UpperCondition_ProjectApplication::onCloseClicked() { accept(); }

QString Principe_UpperCondition_ProjectApplication::generateProjectId()
{
    QSqlQuery query(db);
    query.exec(QString("SELECT COUNT(*) FROM principe_uppercondition_project_table WHERE device_id = '%1'").arg(m_deviceId));
    int cnt = query.next() ? query.value(0).toInt() : 0;
    return QString("%1_PRJ%2").arg(m_deviceId).arg(cnt + 1, 3, 10, QChar('0'));
}
