#include "Frm_ProjectList.h"
#include "ui_Frm_ProjectList.h"
#include "ProjectEditDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>
#include <QDate>
#include <QPainter>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QInputDialog>
#include <QProgressDialog>
#include <QApplication>
#include <QStyledItemDelegate>

// QXlsx
#include "xlsxdocument.h"
#include "xlsxformat.h"
#include "xlsxcellrange.h"
#include "xlsxworksheet.h"

using namespace QXlsx;

// 进度条代理
class ProgressBarDelegate : public QStyledItemDelegate {
public:
    ProgressBarDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        int progress = index.data(Qt::UserRole).toInt();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        QRect rect = option.rect.adjusted(4, 6, -4, -6);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(230, 230, 230));
        painter->drawRoundedRect(rect, 4, 4);
        QRect pRect = rect; pRect.setWidth(rect.width() * progress / 100);
        QColor c = progress >= 100 ? QColor(76, 175, 80) : progress >= 70 ? QColor(33, 150, 243) : progress >= 40 ? QColor(255, 193, 7) : QColor(255, 152, 0);
        painter->setBrush(c);
        painter->drawRoundedRect(pRect, 4, 4);
        painter->setPen(progress > 50 ? Qt::white : Qt::black);
        painter->drawText(rect, Qt::AlignCenter, QString("%1%").arg(progress));
        painter->restore();
    }
};

// 状态代理
class StatusDelegate : public QStyledItemDelegate {
public:
    StatusDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QString status = index.data().toString();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (option.state & QStyle::State_Selected) painter->fillRect(option.rect, option.palette.highlight());
        QColor bg, fg; QString icon;
        if (status == "进行中") { bg = QColor(232, 245, 233); fg = QColor(56, 142, 60); icon = "🟢"; }
        else if (status == "已完成") { bg = QColor(227, 242, 253); fg = QColor(25, 118, 210); icon = "🔵"; }
        else if (status == "已暂停") { bg = QColor(255, 243, 224); fg = QColor(245, 124, 0); icon = "🟡"; }
        else if (status == "已逾期") { bg = QColor(255, 235, 238); fg = QColor(211, 47, 47); icon = "🔴"; }
        else { bg = QColor(245, 245, 245); fg = QColor(97, 97, 97); icon = "⚪"; }
        QRect rect = option.rect.adjusted(4, 3, -4, -3);
        painter->setBrush(bg); painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 4, 4);
        painter->setPen(fg);
        painter->drawText(rect, Qt::AlignCenter, icon + " " + status);
        painter->restore();
    }
};

// 优先级代理
class PriorityDelegate : public QStyledItemDelegate {
public:
    PriorityDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QString p = index.data().toString();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (option.state & QStyle::State_Selected) painter->fillRect(option.rect, option.palette.highlight());
        QColor bg, fg; QString icon;
        if (p == "紧急") { bg = QColor(255, 235, 238); fg = QColor(211, 47, 47); icon = "🔴"; }
        else if (p == "高") { bg = QColor(255, 243, 224); fg = QColor(230, 81, 0); icon = "🟠"; }
        else if (p == "普通") { bg = QColor(232, 245, 233); fg = QColor(56, 142, 60); icon = "🟢"; }
        else { bg = QColor(227, 242, 253); fg = QColor(25, 118, 210); icon = "🔵"; }
        QRect rect = option.rect.adjusted(6, 4, -6, -4);
        painter->setBrush(bg); painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 3, 3);
        painter->setPen(fg);
        painter->drawText(rect, Qt::AlignCenter, icon + p);
        painter->restore();
    }
};

// ProjectSortFilterModel
ProjectSortFilterModel::ProjectSortFilterModel(QObject *parent) : QSortFilterProxyModel(parent) {}
void ProjectSortFilterModel::setStatusFilter(const QString &s) { m_statusFilter = s; invalidateFilter(); }
void ProjectSortFilterModel::setSourceFilter(const QString &s) { m_sourceFilter = s; invalidateFilter(); }
void ProjectSortFilterModel::setCustomerFilter(const QString &s) { m_customerFilter = s; invalidateFilter(); }
void ProjectSortFilterModel::setKeywordFilter(const QString &s) { m_keywordFilter = s; invalidateFilter(); }
void ProjectSortFilterModel::clearFilters() { m_statusFilter.clear(); m_sourceFilter.clear(); m_customerFilter.clear(); m_keywordFilter.clear(); invalidateFilter(); }

bool ProjectSortFilterModel::filterAcceptsRow(int row, const QModelIndex &parent) const {
    QAbstractItemModel *m = sourceModel();
    if (!m) return true;
    if (!m_statusFilter.isEmpty() && m->data(m->index(row, 11, parent)).toString() != m_statusFilter) return false;
    if (!m_sourceFilter.isEmpty() && m->data(m->index(row, 14, parent)).toString() != m_sourceFilter) return false;
    if (!m_customerFilter.isEmpty() && !m->data(m->index(row, 4, parent)).toString().contains(m_customerFilter, Qt::CaseInsensitive)) return false;
    if (!m_keywordFilter.isEmpty()) {
        QString n = m->data(m->index(row, 2, parent)).toString();
        QString c = m->data(m->index(row, 3, parent)).toString();
        QString cu = m->data(m->index(row, 4, parent)).toString();
        QString mg = m->data(m->index(row, 13, parent)).toString();
        if (!n.contains(m_keywordFilter, Qt::CaseInsensitive) && !c.contains(m_keywordFilter, Qt::CaseInsensitive) && !cu.contains(m_keywordFilter, Qt::CaseInsensitive) && !mg.contains(m_keywordFilter, Qt::CaseInsensitive)) return false;
    }
    return true;
}

bool ProjectSortFilterModel::lessThan(const QModelIndex &l, const QModelIndex &r) const {
    int c = l.column();
    if (c == 0 || c == 8 || c == 9 || c == 10) return sourceModel()->data(l).toDouble() < sourceModel()->data(r).toDouble();
    if (c == 6 || c == 7) return QDate::fromString(sourceModel()->data(l).toString(), "yyyy-MM-dd") < QDate::fromString(sourceModel()->data(r).toString(), "yyyy-MM-dd");
    return sourceModel()->data(l).toString() < sourceModel()->data(r).toString();
}

// Frm_ProjectList
Frm_ProjectList::Frm_ProjectList(QWidget *parent) : QWidget(parent), ui(new Ui::Frm_ProjectList), projectModel(nullptr), proxyModel(nullptr), contextMenu(nullptr), autoRefreshTimer(nullptr), currentRow(-1) {
    ui->setupUi(this);
    initDatabase(); initForm(); initTableView(); initFilters(); initContextMenu(); initConnections();
    loadAllProjects();
}

Frm_ProjectList::~Frm_ProjectList() {
    if (autoRefreshTimer) { autoRefreshTimer->stop(); delete autoRefreshTimer; }
    delete projectModel; delete proxyModel; delete contextMenu; delete ui;
}

void Frm_ProjectList::initDatabase() {
    db = App_DBBase::getDatabase("ProjectList");
    if (!db.open()) qDebug() << "数据库连接失败:" << db.lastError().text();
    else qDebug() << "项目清单数据库连接成功";
}

void Frm_ProjectList::initForm() {
    setWindowTitle("项目清单管理");
    QDate today = QDate::currentDate();
    ui->startDateFrom->setDate(today.addYears(-1)); ui->startDateTo->setDate(today);
    ui->endDateFrom->setDate(today); ui->endDateTo->setDate(today.addYears(1));
    autoRefreshTimer = new QTimer(this); autoRefreshTimer->setInterval(60000);
}

void Frm_ProjectList::initTableView() {
    projectModel = new QStandardItemModel(this);
    projectModel->setHorizontalHeaderLabels({"序号", "项目ID", "项目名称", "项目编号", "客户名称", "地点", "开始日期", "结束日期", "预算(万)", "合同(万)", "进度", "状态", "优先级", "经理", "来源", "备注"});
    proxyModel = new ProjectSortFilterModel(this);
    proxyModel->setSourceModel(projectModel);
    ui->projectTableView->setModel(proxyModel);
    ui->projectTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->projectTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->projectTableView->setAlternatingRowColors(true);
    ui->projectTableView->setSortingEnabled(true);
    ui->projectTableView->horizontalHeader()->setStretchLastSection(true);
    ui->projectTableView->verticalHeader()->setDefaultSectionSize(36);
    ui->projectTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    int w[] = {45, 90, 180, 100, 120, 80, 85, 85, 70, 70, 85, 70, 60, 70, 80};
    for (int i = 0; i < 15; i++) ui->projectTableView->setColumnWidth(i, w[i]);
    ui->projectTableView->setItemDelegateForColumn(10, new ProgressBarDelegate(this));
    ui->projectTableView->setItemDelegateForColumn(11, new StatusDelegate(this));
    ui->projectTableView->setItemDelegateForColumn(12, new PriorityDelegate(this));
}

void Frm_ProjectList::initFilters() {
    ui->statusCombo->addItem("全部状态", ""); ui->statusCombo->addItem("🟢 进行中", "进行中"); ui->statusCombo->addItem("🔵 已完成", "已完成"); ui->statusCombo->addItem("🟡 已暂停", "已暂停"); ui->statusCombo->addItem("🔴 已逾期", "已逾期"); ui->statusCombo->addItem("⚪ 未开始", "未开始");
    ui->sourceCombo->addItem("全部来源", ""); ui->sourceCombo->addItem("本地项目", "本地项目"); ui->sourceCombo->addItem("极光板卡", "极光板卡"); ui->sourceCombo->addItem("凯瑞板卡", "凯瑞板卡"); ui->sourceCombo->addItem("机柜产品", "机柜产品"); ui->sourceCombo->addItem("工控机产品", "工控机产品"); ui->sourceCombo->addItem("集成产品", "集成产品");
    ui->priorityCombo->addItem("全部", ""); ui->priorityCombo->addItem("🔴 紧急", "紧急"); ui->priorityCombo->addItem("🟠 高", "高"); ui->priorityCombo->addItem("🟢 普通", "普通"); ui->priorityCombo->addItem("🔵 低", "低");
    ui->customerCombo->addItem("全部客户", ""); loadCustomerList();
}

void Frm_ProjectList::initContextMenu() {
    contextMenu = new QMenu(this);
    connect(contextMenu->addAction("📋 查看详情"), &QAction::triggered, this, &Frm_ProjectList::onViewProjectDetail);
    connect(contextMenu->addAction("✏️ 编辑项目"), &QAction::triggered, this, &Frm_ProjectList::onEditProjectClicked);
    contextMenu->addSeparator();
    connect(contextMenu->addAction("📊 更新进度"), &QAction::triggered, this, &Frm_ProjectList::onUpdateProgress);
    connect(contextMenu->addAction("🔄 更新状态"), &QAction::triggered, this, &Frm_ProjectList::onUpdateStatus);
    contextMenu->addSeparator();
    connect(contextMenu->addAction("🗑️ 删除"), &QAction::triggered, this, &Frm_ProjectList::onDeleteProjectClicked);
}

void Frm_ProjectList::initConnections() {
    connect(ui->searchBtn, &QPushButton::clicked, this, &Frm_ProjectList::onSearchClicked);
    connect(ui->resetBtn, &QPushButton::clicked, this, &Frm_ProjectList::onResetClicked);
    connect(ui->keywordEdit, &QLineEdit::returnPressed, this, &Frm_ProjectList::onSearchClicked);
    connect(ui->statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Frm_ProjectList::onStatusFilterChanged);
    connect(ui->sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &Frm_ProjectList::onSourceFilterChanged);
    connect(ui->addBtn, &QPushButton::clicked, this, &Frm_ProjectList::onAddProjectClicked);
    connect(ui->editBtn, &QPushButton::clicked, this, &Frm_ProjectList::onEditProjectClicked);
    connect(ui->deleteBtn, &QPushButton::clicked, this, &Frm_ProjectList::onDeleteProjectClicked);
    connect(ui->refreshBtn, &QPushButton::clicked, this, &Frm_ProjectList::onRefreshClicked);
    connect(ui->syncBtn, &QPushButton::clicked, this, &Frm_ProjectList::onSyncDataClicked);
    connect(ui->exportExcelBtn, &QPushButton::clicked, this, &Frm_ProjectList::onExportExcelClicked);
    connect(ui->exportPdfBtn, &QPushButton::clicked, this, &Frm_ProjectList::onExportPDFClicked);
    connect(ui->printBtn, &QPushButton::clicked, this, &Frm_ProjectList::onPrintClicked);
    connect(ui->statisticsBtn, &QPushButton::clicked, this, &Frm_ProjectList::onShowStatistics);
    connect(ui->ganttBtn, &QPushButton::clicked, this, &Frm_ProjectList::onShowGanttChart);
    connect(ui->projectTableView, &QTableView::doubleClicked, this, &Frm_ProjectList::onTableDoubleClicked);
    connect(ui->projectTableView, &QTableView::customContextMenuRequested, this, &Frm_ProjectList::onTableRightClicked);
    connect(ui->projectTableView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &Frm_ProjectList::onTableSelectionChanged);
    connect(ui->autoRefreshCheck, &QCheckBox::toggled, this, &Frm_ProjectList::onAutoRefreshToggled);
    connect(autoRefreshTimer, &QTimer::timeout, this, &Frm_ProjectList::onAutoRefresh);
}

void Frm_ProjectList::loadAllProjects() {
    projectModel->removeRows(0, projectModel->rowCount());
    ui->statusLabel->setText("正在加载..."); QApplication::processEvents();
    if (!db.isOpen()) { showMessage("错误", "数据库未连接", true); ui->statusLabel->setText("数据库未连接"); return; }
    QSqlQuery q(db);
    if (!q.exec("SELECT id,project_id,project_name,project_code,customer_name,project_location,start_date,end_date,budget,contract_amount,progress,status,priority,project_manager,source_type,remarks FROM project_main_table ORDER BY start_date DESC")) { showMessage("错误", q.lastError().text(), true); return; }
    while (q.next()) {
        ProjectInfo p; p.id = q.value(0).toInt(); p.projectId = q.value(1).toString(); p.projectName = q.value(2).toString(); p.projectCode = q.value(3).toString(); p.customerName = q.value(4).toString(); p.projectLocation = q.value(5).toString(); p.startDate = q.value(6).toDate().toString("yyyy-MM-dd"); p.endDate = q.value(7).toDate().toString("yyyy-MM-dd"); p.budget = q.value(8).toDouble(); p.contractAmount = q.value(9).toDouble(); p.progress = q.value(10).toInt(); p.status = q.value(11).toString(); p.priority = q.value(12).toString(); p.projectManager = q.value(13).toString(); p.sourceType = q.value(14).toString().isEmpty() ? "本地项目" : q.value(14).toString(); p.remarks = q.value(15).toString();
        addProjectToModel(p);
    }
    updateStatistics(); highlightOverdueProjects();
    ui->countLabel->setText(QString("共 %1 条记录").arg(projectModel->rowCount()));
    ui->lastUpdateLabel->setText(QString("最后更新: %1").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
    ui->statusLabel->setText("就绪");
}

void Frm_ProjectList::loadCustomerList() {
    if (!db.isOpen()) return;
    QSqlQuery q(db); q.exec("SELECT DISTINCT customer_name FROM project_main_table WHERE customer_name IS NOT NULL AND customer_name!='' ORDER BY customer_name");
    while (q.next()) ui->customerCombo->addItem(q.value(0).toString());
}

void Frm_ProjectList::addProjectToModel(const ProjectInfo &p) {
    int row = projectModel->rowCount(); projectModel->insertRow(row);
    auto set = [&](int c, const QString &t, Qt::Alignment a = Qt::AlignLeft | Qt::AlignVCenter) { QStandardItem *i = new QStandardItem(t); i->setTextAlignment(a); projectModel->setItem(row, c, i); };
    set(0, QString::number(row + 1), Qt::AlignCenter); set(1, p.projectId); set(2, p.projectName); set(3, p.projectCode); set(4, p.customerName); set(5, p.projectLocation, Qt::AlignCenter); set(6, p.startDate, Qt::AlignCenter); set(7, p.endDate, Qt::AlignCenter); set(8, QString::number(p.budget / 10000, 'f', 2), Qt::AlignRight | Qt::AlignVCenter); set(9, QString::number(p.contractAmount / 10000, 'f', 2), Qt::AlignRight | Qt::AlignVCenter);
    QStandardItem *pi = new QStandardItem(); pi->setData(p.progress, Qt::UserRole); pi->setText(QString("%1%").arg(p.progress)); projectModel->setItem(row, 10, pi);
    set(11, p.status, Qt::AlignCenter); set(12, p.priority, Qt::AlignCenter); set(13, p.projectManager, Qt::AlignCenter); set(14, p.sourceType); set(15, p.remarks);
}

void Frm_ProjectList::updateStatistics() {
    int total = projectModel->rowCount(), ongoing = 0, completed = 0, paused = 0, attention = 0; double budget = 0, contract = 0;
    for (int r = 0; r < total; ++r) {
        QString s = projectModel->item(r, 11)->text();
        if (s == "进行中") ongoing++; else if (s == "已完成") completed++; else if (s == "已暂停") paused++; else if (s == "已逾期") attention++;
        int d = calculateDaysRemaining(projectModel->item(r, 7)->text());
        if (d >= 0 && d <= 7 && s == "进行中") attention++;
        budget += projectModel->item(r, 8)->text().toDouble(); contract += projectModel->item(r, 9)->text().toDouble();
    }
    ui->statsTotalValue->setText(QString::number(total)); ui->statsOngoingValue->setText(QString::number(ongoing)); ui->statsCompletedValue->setText(QString::number(completed)); ui->statsPausedValue->setText(QString::number(paused)); ui->statsOverdueValue->setText(QString::number(attention)); ui->statsBudgetValue->setText(QString("¥%1").arg(budget, 0, 'f', 1)); ui->statsContractValue->setText(QString("¥%1").arg(contract, 0, 'f', 1));
}

int Frm_ProjectList::calculateDaysRemaining(const QString &d) { QDate e = QDate::fromString(d, "yyyy-MM-dd"); return e.isValid() ? QDate::currentDate().daysTo(e) : 999; }

void Frm_ProjectList::highlightOverdueProjects() {
    for (int r = 0; r < projectModel->rowCount(); ++r) {
        QString s = projectModel->item(r, 11)->text(); int d = calculateDaysRemaining(projectModel->item(r, 7)->text());
        QColor bg = Qt::white;
        if (d < 0 && s != "已完成") bg = QColor(255, 235, 238);
        else if (d <= 7 && d >= 0 && s == "进行中") bg = QColor(255, 243, 224);
        if (bg != Qt::white) for (int c = 0; c < projectModel->columnCount(); ++c) if (projectModel->item(r, c)) projectModel->item(r, c)->setBackground(bg);
    }
}

void Frm_ProjectList::onSearchClicked() { proxyModel->setKeywordFilter(ui->keywordEdit->text().trimmed()); proxyModel->setStatusFilter(ui->statusCombo->currentData().toString()); proxyModel->setSourceFilter(ui->sourceCombo->currentData().toString()); ui->countLabel->setText(QString("显示 %1 / 共 %2 条").arg(proxyModel->rowCount()).arg(projectModel->rowCount())); }
void Frm_ProjectList::onResetClicked() { ui->keywordEdit->clear(); ui->statusCombo->setCurrentIndex(0); ui->sourceCombo->setCurrentIndex(0); ui->priorityCombo->setCurrentIndex(0); ui->customerCombo->setCurrentIndex(0); proxyModel->clearFilters(); ui->countLabel->setText(QString("共 %1 条记录").arg(projectModel->rowCount())); }
void Frm_ProjectList::onStatusFilterChanged(int) { onSearchClicked(); }
void Frm_ProjectList::onSourceFilterChanged(int) { onSearchClicked(); }
void Frm_ProjectList::onRefreshClicked() { loadAllProjects(); }
void Frm_ProjectList::onAutoRefresh() { loadAllProjects(); }
void Frm_ProjectList::onAutoRefreshToggled(bool c) { c ? autoRefreshTimer->start() : autoRefreshTimer->stop(); }
void Frm_ProjectList::onTableSelectionChanged() { bool h = ui->projectTableView->currentIndex().isValid(); ui->editBtn->setEnabled(h); ui->deleteBtn->setEnabled(h); }
void Frm_ProjectList::onTableDoubleClicked(const QModelIndex &) { onEditProjectClicked(); }
void Frm_ProjectList::onTableRightClicked(const QPoint &pos) { if (ui->projectTableView->indexAt(pos).isValid()) contextMenu->exec(ui->projectTableView->viewport()->mapToGlobal(pos)); }

void Frm_ProjectList::onAddProjectClicked() {
    ProjectEditDialog dlg(this, ProjectEditDialog::AddMode);
    dlg.setDatabase(db);
    if (dlg.exec() == QDialog::Accepted) {
        ProjectInfo p = dlg.getProjectData();
        if (insertProject(p)) { showMessage("成功", "项目添加成功！"); loadAllProjects(); }
        else showMessage("错误", "添加失败！", true);
    }
}

void Frm_ProjectList::onEditProjectClicked() {
    QModelIndex idx = proxyModel->mapToSource(ui->projectTableView->currentIndex());
    if (!idx.isValid()) return;
    ProjectInfo p = getProjectFromDatabase(projectModel->item(idx.row(), 1)->text());
    ProjectEditDialog dlg(this, ProjectEditDialog::EditMode);
    dlg.setDatabase(db);
    dlg.setProjectData(p);
    if (dlg.exec() == QDialog::Accepted) {
        ProjectInfo np = dlg.getProjectData();
        np.projectId = p.projectId;
        if (updateProject(np)) { showMessage("成功", "项目更新成功！"); loadAllProjects(); }
        else showMessage("错误", "更新失败！", true);
    }
}

void Frm_ProjectList::onDeleteProjectClicked() {
    QModelIndex idx = proxyModel->mapToSource(ui->projectTableView->currentIndex());
    if (!idx.isValid()) return;
    QString id = projectModel->item(idx.row(), 1)->text();
    QString name = projectModel->item(idx.row(), 2)->text();
    if (!confirmAction("确认删除", QString("确定要删除项目【%1】吗？").arg(name))) return;
    if (deleteProject(id)) { showMessage("成功", "已删除"); loadAllProjects(); }
}

void Frm_ProjectList::onViewProjectDetail() {
    QModelIndex idx = proxyModel->mapToSource(ui->projectTableView->currentIndex());
    if (!idx.isValid()) return;
    int r = idx.row();
    QString html = QString("<h3>%1</h3><table><tr><td><b>ID:</b></td><td>%2</td><td><b>编号:</b></td><td>%3</td></tr><tr><td><b>客户:</b></td><td>%4</td><td><b>地点:</b></td><td>%5</td></tr><tr><td><b>日期:</b></td><td colspan='3'>%6 至 %7</td></tr><tr><td><b>预算:</b></td><td>¥%8万</td><td><b>合同:</b></td><td>¥%9万</td></tr><tr><td><b>进度:</b></td><td>%10</td><td><b>状态:</b></td><td>%11</td></tr><tr><td><b>经理:</b></td><td>%12</td><td><b>来源:</b></td><td>%13</td></tr></table>").arg(projectModel->item(r, 2)->text()).arg(projectModel->item(r, 1)->text()).arg(projectModel->item(r, 3)->text()).arg(projectModel->item(r, 4)->text()).arg(projectModel->item(r, 5)->text()).arg(projectModel->item(r, 6)->text()).arg(projectModel->item(r, 7)->text()).arg(projectModel->item(r, 8)->text()).arg(projectModel->item(r, 9)->text()).arg(projectModel->item(r, 10)->text()).arg(projectModel->item(r, 11)->text()).arg(projectModel->item(r, 13)->text()).arg(projectModel->item(r, 14)->text());
    QMessageBox msg(this); msg.setWindowTitle("项目详情"); msg.setTextFormat(Qt::RichText); msg.setText(html); msg.exec();
}

void Frm_ProjectList::onViewSourceDetail() { showMessage("关联设备", "请在对应模块查看详情"); }

void Frm_ProjectList::onUpdateProgress() {
    QModelIndex idx = proxyModel->mapToSource(ui->projectTableView->currentIndex());
    if (!idx.isValid()) return;
    int r = idx.row(); QString id = projectModel->item(r, 1)->text(); int cur = projectModel->item(r, 10)->data(Qt::UserRole).toInt();
    bool ok; int nv = QInputDialog::getInt(this, "更新进度", "进度 (0-100):", cur, 0, 100, 5, &ok);
    if (!ok) return;
    QString ns = projectModel->item(r, 11)->text();
    if (nv >= 100 && confirmAction("确认", "设为已完成？")) ns = "已完成";
    QSqlQuery q(db); q.prepare("UPDATE project_main_table SET progress=?,status=? WHERE project_id=?"); q.addBindValue(nv); q.addBindValue(ns); q.addBindValue(id);
    if (q.exec()) { showMessage("成功", "进度已更新"); loadAllProjects(); }
}

void Frm_ProjectList::onUpdateStatus() {
    QModelIndex idx = proxyModel->mapToSource(ui->projectTableView->currentIndex());
    if (!idx.isValid()) return;
    QString id = projectModel->item(idx.row(), 1)->text(); QString cur = projectModel->item(idx.row(), 11)->text();
    QStringList list = {"未开始", "进行中", "已暂停", "已完成", "已逾期"};
    bool ok; QString ns = QInputDialog::getItem(this, "更新状态", "状态:", list, list.indexOf(cur), false, &ok);
    if (!ok || ns == cur) return;
    QSqlQuery q(db); q.prepare("UPDATE project_main_table SET status=? WHERE project_id=?"); q.addBindValue(ns); q.addBindValue(id);
    if (q.exec()) { showMessage("成功", "状态已更新"); loadAllProjects(); }
}

void Frm_ProjectList::onSyncDataClicked() {
    QProgressDialog prog("同步中...", "取消", 0, 6, this); prog.setWindowModality(Qt::WindowModal);
    syncFromJiGuang(); prog.setValue(1); syncFromKaiRui(); prog.setValue(2); syncFromCabinet(); prog.setValue(3); syncFromIndustrial(); prog.setValue(4); syncFromIntegration(); prog.setValue(5); syncFromUpperLower(); prog.setValue(6);
    loadAllProjects(); showMessage("完成", "数据同步完成");
}

void Frm_ProjectList::syncFromJiGuang() { QSqlQuery q(db); if (!q.exec("SELECT p.*,m.channel_type FROM board_jiguang_project_table p LEFT JOIN board_jiguang_main_table m ON p.board_id=m.board_id")) return; while (q.next()) { ProjectInfo p; p.projectId = "JG-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.customerName = q.value("customer_name").toString(); p.sourceType = "极光板卡"; p.sourceId = q.value("board_id").toString(); insertProject(p); } }
void Frm_ProjectList::syncFromKaiRui() { QSqlQuery q(db); if (!q.exec("SELECT p.*,m.channel_type FROM board_kairui_project_table p LEFT JOIN board_kairui_main_table m ON p.board_id=m.board_id")) return; while (q.next()) { ProjectInfo p; p.projectId = "KR-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.customerName = q.value("customer_name").toString(); p.sourceType = "凯瑞板卡"; insertProject(p); } }
void Frm_ProjectList::syncFromCabinet() { QSqlQuery q(db); if (!q.exec("SELECT p.* FROM cabinet_project_table p")) return; while (q.next()) { ProjectInfo p; p.projectId = "CB-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.sourceType = "机柜产品"; insertProject(p); } }
void Frm_ProjectList::syncFromIndustrial() { QSqlQuery q(db); if (!q.exec("SELECT p.* FROM industrial_project_table p")) return; while (q.next()) { ProjectInfo p; p.projectId = "ID-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.sourceType = "工控机产品"; insertProject(p); } }
void Frm_ProjectList::syncFromIntegration() { QSqlQuery q(db); if (!q.exec("SELECT p.* FROM integration_project_table p")) return; while (q.next()) { ProjectInfo p; p.projectId = "IG-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.sourceType = "集成产品"; insertProject(p); } }
void Frm_ProjectList::syncFromUpperLower() { QSqlQuery q(db); if (!q.exec("SELECT p.* FROM upperlower_project_table p")) return; while (q.next()) { ProjectInfo p; p.projectId = "UL-" + q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.sourceType = "上下位机原理"; insertProject(p); } }

bool Frm_ProjectList::insertProject(const ProjectInfo &p) {
    QSqlQuery chk(db); chk.prepare("SELECT COUNT(*) FROM project_main_table WHERE project_id=?"); chk.addBindValue(p.projectId);
    if (chk.exec() && chk.next() && chk.value(0).toInt() > 0) return true;
    QSqlQuery q(db); q.prepare("INSERT INTO project_main_table (project_id,project_name,project_code,project_description,customer_name,contact_person,contact_phone,project_location,start_date,end_date,budget,contract_amount,progress,status,priority,category_name,source_type,source_id,source_name,project_manager,team_members,tags,remarks) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
    q.addBindValue(p.projectId); q.addBindValue(p.projectName); q.addBindValue(p.projectCode); q.addBindValue(p.projectDescription); q.addBindValue(p.customerName); q.addBindValue(p.contactPerson); q.addBindValue(p.contactPhone); q.addBindValue(p.projectLocation); q.addBindValue(p.startDate); q.addBindValue(p.endDate); q.addBindValue(p.budget); q.addBindValue(p.contractAmount); q.addBindValue(p.progress); q.addBindValue(p.status.isEmpty() ? "未开始" : p.status); q.addBindValue(p.priority.isEmpty() ? "普通" : p.priority); q.addBindValue(p.categoryName); q.addBindValue(p.sourceType); q.addBindValue(p.sourceId); q.addBindValue(p.sourceName); q.addBindValue(p.projectManager); q.addBindValue(p.teamMembers); q.addBindValue(p.tags); q.addBindValue(p.remarks);
    return q.exec();
}

bool Frm_ProjectList::updateProject(const ProjectInfo &p) {
    QSqlQuery q(db); q.prepare("UPDATE project_main_table SET project_name=?,project_code=?,project_description=?,customer_name=?,contact_person=?,contact_phone=?,project_location=?,start_date=?,end_date=?,budget=?,contract_amount=?,progress=?,status=?,priority=?,category_name=?,source_type=?,source_id=?,source_name=?,project_manager=?,team_members=?,tags=?,remarks=?,update_time=CURRENT_TIMESTAMP WHERE project_id=?");
    q.addBindValue(p.projectName); q.addBindValue(p.projectCode); q.addBindValue(p.projectDescription); q.addBindValue(p.customerName); q.addBindValue(p.contactPerson); q.addBindValue(p.contactPhone); q.addBindValue(p.projectLocation); q.addBindValue(p.startDate); q.addBindValue(p.endDate); q.addBindValue(p.budget); q.addBindValue(p.contractAmount); q.addBindValue(p.progress); q.addBindValue(p.status); q.addBindValue(p.priority); q.addBindValue(p.categoryName); q.addBindValue(p.sourceType); q.addBindValue(p.sourceId); q.addBindValue(p.sourceName); q.addBindValue(p.projectManager); q.addBindValue(p.teamMembers); q.addBindValue(p.tags); q.addBindValue(p.remarks); q.addBindValue(p.projectId);
    return q.exec();
}

bool Frm_ProjectList::deleteProject(const QString &id) {
    QSqlQuery q(db); q.prepare("DELETE FROM project_progress_log WHERE project_id=?"); q.addBindValue(id); q.exec();
    q.prepare("DELETE FROM project_member_table WHERE project_id=?"); q.addBindValue(id); q.exec();
    q.prepare("DELETE FROM project_main_table WHERE project_id=?"); q.addBindValue(id); return q.exec();
}

QString Frm_ProjectList::generateProjectId() {
    QSqlQuery q(db); q.exec("SELECT MAX(CAST(SUBSTR(project_id,8) AS INTEGER)) FROM project_main_table WHERE project_id LIKE 'PRJ" + QString::number(QDate::currentDate().year()) + "%'");
    int m = q.next() ? q.value(0).toInt() : 0;
    return QString("PRJ%1%2").arg(QDate::currentDate().year()).arg(m + 1, 3, 10, QChar('0'));
}

void Frm_ProjectList::onExportExcelClicked() { 
    QString fn = QFileDialog::getSaveFileName(this, "导出Excel", 
        QString("项目清单_%1.xlsx").arg(QDate::currentDate().toString("yyyyMMdd")), 
        "Excel文件 (*.xlsx)"); 
    if (fn.isEmpty()) return; 
    if (exportToExcel(fn)) showMessage("成功", "Excel已导出到:\n" + fn); 
    else showMessage("失败", "Excel导出失败", true);
}
void Frm_ProjectList::onExportPDFClicked() { QString fn = QFileDialog::getSaveFileName(this, "导出PDF", "项目清单.pdf", "PDF (*.pdf)"); if (fn.isEmpty()) return; if (exportToPDF(fn)) showMessage("成功", "PDF已导出"); }
void Frm_ProjectList::onPrintClicked() { QPrinter printer; QPrintDialog dlg(&printer, this); if (dlg.exec() == QDialog::Accepted) { QTextDocument doc; doc.setHtml(generateReportHTML()); doc.print(&printer); } }
void Frm_ProjectList::onShowStatistics() { QMessageBox msg(this); msg.setWindowTitle("统计分析"); msg.setTextFormat(Qt::RichText); msg.setText(generateStatisticsHTML()); msg.exec(); }
void Frm_ProjectList::onShowGanttChart() { showMessage("甘特图", "功能开发中"); }

bool Frm_ProjectList::exportToExcel(const QString &fileName) { 
    QXlsx::Document xlsx;
    
    // 标题格式
    QXlsx::Format titleFormat;
    titleFormat.setFontSize(16);
    titleFormat.setFontBold(true);
    titleFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    titleFormat.setFontColor(QColor("#2c5aa0"));
    
    // 表头格式
    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(11);
    headerFormat.setFontColor(Qt::white);
    headerFormat.setPatternBackgroundColor(QColor("#2c5aa0"));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    headerFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    headerFormat.setBorderStyle(QXlsx::Format::BorderThin);
    
    // 数据格式
    QXlsx::Format dataFormat;
    dataFormat.setFontSize(10);
    dataFormat.setBorderStyle(QXlsx::Format::BorderThin);
    dataFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    
    // 数字格式（右对齐）
    QXlsx::Format numFormat = dataFormat;
    numFormat.setHorizontalAlignment(QXlsx::Format::AlignRight);
    
    // 居中格式
    QXlsx::Format centerFormat = dataFormat;
    centerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    
    // 标题
    xlsx.mergeCells("A1:P1");
    xlsx.write("A1", "项目清单报告", titleFormat);
    xlsx.setRowHeight(1, 30);
    
    // 生成时间
    QXlsx::Format timeFormat;
    timeFormat.setFontSize(10);
    timeFormat.setFontColor(QColor("#666666"));
    timeFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    xlsx.mergeCells("A2:P2");
    xlsx.write("A2", QString("生成时间: %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")), timeFormat);
    
    // 表头
    QStringList headers = {"序号", "项目ID", "项目名称", "项目编号", "客户名称", "项目地点", 
                          "开始日期", "结束日期", "预算(万)", "合同额(万)", "进度(%)", 
                          "状态", "优先级", "项目经理", "数据来源", "备注"};
    for (int c = 0; c < headers.size(); ++c) {
        xlsx.write(4, c + 1, headers[c], headerFormat);
    }
    xlsx.setRowHeight(4, 25);
    
    // 设置列宽
    xlsx.setColumnWidth(1, 6);    // 序号
    xlsx.setColumnWidth(2, 12);   // 项目ID
    xlsx.setColumnWidth(3, 25);   // 项目名称
    xlsx.setColumnWidth(4, 12);   // 项目编号
    xlsx.setColumnWidth(5, 15);   // 客户名称
    xlsx.setColumnWidth(6, 10);   // 项目地点
    xlsx.setColumnWidth(7, 12);   // 开始日期
    xlsx.setColumnWidth(8, 12);   // 结束日期
    xlsx.setColumnWidth(9, 10);   // 预算
    xlsx.setColumnWidth(10, 10);  // 合同额
    xlsx.setColumnWidth(11, 8);   // 进度
    xlsx.setColumnWidth(12, 8);   // 状态
    xlsx.setColumnWidth(13, 8);   // 优先级
    xlsx.setColumnWidth(14, 10);  // 项目经理
    xlsx.setColumnWidth(15, 10);  // 数据来源
    xlsx.setColumnWidth(16, 20);  // 备注
    
    // 写入数据
    int rowCount = proxyModel->rowCount();
    for (int i = 0; i < rowCount; ++i) {
        int r = proxyModel->mapToSource(proxyModel->index(i, 0)).row();
        int excelRow = i + 5;
        
        xlsx.write(excelRow, 1, i + 1, centerFormat);                                  // 序号
        xlsx.write(excelRow, 2, projectModel->item(r, 1)->text(), dataFormat);         // 项目ID
        xlsx.write(excelRow, 3, projectModel->item(r, 2)->text(), dataFormat);         // 项目名称
        xlsx.write(excelRow, 4, projectModel->item(r, 3)->text(), dataFormat);         // 项目编号
        xlsx.write(excelRow, 5, projectModel->item(r, 4)->text(), dataFormat);         // 客户名称
        xlsx.write(excelRow, 6, projectModel->item(r, 5)->text(), dataFormat);         // 项目地点
        xlsx.write(excelRow, 7, projectModel->item(r, 6)->text(), centerFormat);       // 开始日期
        xlsx.write(excelRow, 8, projectModel->item(r, 7)->text(), centerFormat);       // 结束日期
        xlsx.write(excelRow, 9, projectModel->item(r, 8)->text().toDouble(), numFormat);  // 预算
        xlsx.write(excelRow, 10, projectModel->item(r, 9)->text().toDouble(), numFormat); // 合同额
        xlsx.write(excelRow, 11, projectModel->item(r, 10)->data(Qt::UserRole).toInt(), centerFormat); // 进度
        xlsx.write(excelRow, 12, projectModel->item(r, 11)->text(), centerFormat);     // 状态
        xlsx.write(excelRow, 13, projectModel->item(r, 12)->text(), centerFormat);     // 优先级
        xlsx.write(excelRow, 14, projectModel->item(r, 13)->text(), dataFormat);       // 项目经理
        xlsx.write(excelRow, 15, projectModel->item(r, 14)->text(), dataFormat);       // 数据来源
        xlsx.write(excelRow, 16, projectModel->item(r, 15)->text(), dataFormat);       // 备注
        
        xlsx.setRowHeight(excelRow, 20);
    }
    
    // 统计信息
    int statsRow = rowCount + 7;
    QXlsx::Format statsHeaderFormat;
    statsHeaderFormat.setFontBold(true);
    statsHeaderFormat.setFontSize(12);
    statsHeaderFormat.setPatternBackgroundColor(QColor("#e8f4fc"));
    statsHeaderFormat.setBorderStyle(QXlsx::Format::BorderThin);
    
    xlsx.mergeCells(QString("A%1:D%1").arg(statsRow));
    xlsx.write(statsRow, 1, "统计信息", statsHeaderFormat);
    
    int ongoing = 0, completed = 0, paused = 0, overdue = 0;
    double totalBudget = 0, totalContract = 0;
    for (int r = 0; r < projectModel->rowCount(); ++r) {
        QString s = projectModel->item(r, 11)->text();
        if (s == "进行中") ongoing++;
        else if (s == "已完成") completed++;
        else if (s == "已暂停") paused++;
        else if (s == "已逾期") overdue++;
        totalBudget += projectModel->item(r, 8)->text().toDouble();
        totalContract += projectModel->item(r, 9)->text().toDouble();
    }
    
    QXlsx::Format statsFormat;
    statsFormat.setFontSize(10);
    statsFormat.setBorderStyle(QXlsx::Format::BorderThin);
    
    xlsx.write(statsRow + 1, 1, "总项目数:", statsFormat);
    xlsx.write(statsRow + 1, 2, projectModel->rowCount(), statsFormat);
    xlsx.write(statsRow + 1, 3, "进行中:", statsFormat);
    xlsx.write(statsRow + 1, 4, ongoing, statsFormat);
    
    xlsx.write(statsRow + 2, 1, "已完成:", statsFormat);
    xlsx.write(statsRow + 2, 2, completed, statsFormat);
    xlsx.write(statsRow + 2, 3, "已暂停:", statsFormat);
    xlsx.write(statsRow + 2, 4, paused, statsFormat);
    
    xlsx.write(statsRow + 3, 1, "总预算(万):", statsFormat);
    xlsx.write(statsRow + 3, 2, totalBudget, statsFormat);
    xlsx.write(statsRow + 3, 3, "总合同(万):", statsFormat);
    xlsx.write(statsRow + 3, 4, totalContract, statsFormat);
    
    return xlsx.saveAs(fileName);
}
bool Frm_ProjectList::exportToPDF(const QString &fn) { QPrinter p; p.setOutputFormat(QPrinter::PdfFormat); p.setOutputFileName(fn); p.setPageSize(QPageSize(QPageSize::A4)); p.setPageOrientation(QPageLayout::Landscape); QTextDocument d; d.setHtml(generateReportHTML()); d.print(&p); return true; }

QString Frm_ProjectList::generateReportHTML() {
    QString html = "<style>table{width:100%;border-collapse:collapse;}th{background:#2c5aa0;color:white;padding:8px;}td{border:1px solid #ddd;padding:6px;}tr:nth-child(even){background:#f9f9f9;}</style><h1 style='text-align:center;color:#2c5aa0;'>项目清单报告</h1><p style='text-align:center;'>生成时间: " + QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm") + "</p><table><tr><th>序号</th><th>项目名称</th><th>客户</th><th>开始</th><th>结束</th><th>进度</th><th>状态</th></tr>";
    for (int i = 0; i < proxyModel->rowCount(); ++i) { int r = proxyModel->mapToSource(proxyModel->index(i, 0)).row(); html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>").arg(i+1).arg(projectModel->item(r,2)->text()).arg(projectModel->item(r,4)->text()).arg(projectModel->item(r,6)->text()).arg(projectModel->item(r,7)->text()).arg(projectModel->item(r,10)->text()).arg(projectModel->item(r,11)->text()); }
    return html + "</table>";
}

QString Frm_ProjectList::generateStatisticsHTML() {
    int total = projectModel->rowCount(), ongoing = 0, completed = 0, paused = 0; double budget = 0, contract = 0;
    for (int r = 0; r < total; ++r) { QString s = projectModel->item(r, 11)->text(); if (s == "进行中") ongoing++; else if (s == "已完成") completed++; else if (s == "已暂停") paused++; budget += projectModel->item(r, 8)->text().toDouble(); contract += projectModel->item(r, 9)->text().toDouble(); }
    return QString("<h2>📊 项目统计</h2><p>统计时间: %1</p><hr><b>总项目:</b> %2<br><b>🟢进行中:</b> %3<br><b>🔵已完成:</b> %4<br><b>🟡已暂停:</b> %5<br><hr><b>总预算:</b> ¥%6万<br><b>总合同:</b> ¥%7万").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm")).arg(total).arg(ongoing).arg(completed).arg(paused).arg(budget, 0, 'f', 2).arg(contract, 0, 'f', 2);
}

void Frm_ProjectList::showMessage(const QString &t, const QString &m, bool e) { e ? QMessageBox::warning(this, t, m) : QMessageBox::information(this, t, m); }
bool Frm_ProjectList::confirmAction(const QString &t, const QString &m) { return QMessageBox::question(this, t, m, QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes; }
ProjectInfo Frm_ProjectList::getProjectFromRow(int r) { ProjectInfo p; if (r < 0 || r >= projectModel->rowCount()) return p; p.projectId = projectModel->item(r, 1)->text(); p.projectName = projectModel->item(r, 2)->text(); return p; }

ProjectInfo Frm_ProjectList::getProjectFromDatabase(const QString &id) {
    ProjectInfo p; QSqlQuery q(db); q.prepare("SELECT * FROM project_main_table WHERE project_id=?"); q.addBindValue(id);
    if (q.exec() && q.next()) { p.id = q.value("id").toInt(); p.projectId = q.value("project_id").toString(); p.projectName = q.value("project_name").toString(); p.projectCode = q.value("project_code").toString(); p.projectDescription = q.value("project_description").toString(); p.customerName = q.value("customer_name").toString(); p.contactPerson = q.value("contact_person").toString(); p.contactPhone = q.value("contact_phone").toString(); p.projectLocation = q.value("project_location").toString(); p.startDate = q.value("start_date").toDate().toString("yyyy-MM-dd"); p.endDate = q.value("end_date").toDate().toString("yyyy-MM-dd"); p.status = q.value("status").toString(); p.progress = q.value("progress").toInt(); p.priority = q.value("priority").toString(); p.budget = q.value("budget").toDouble(); p.actualCost = q.value("actual_cost").toDouble(); p.contractAmount = q.value("contract_amount").toDouble(); p.paymentReceived = q.value("payment_received").toDouble(); p.categoryName = q.value("category_name").toString(); p.sourceType = q.value("source_type").toString(); p.sourceId = q.value("source_id").toString(); p.sourceName = q.value("source_name").toString(); p.projectManager = q.value("project_manager").toString(); p.teamMembers = q.value("team_members").toString(); p.tags = q.value("tags").toString(); p.remarks = q.value("remarks").toString(); }
    return p;
}
