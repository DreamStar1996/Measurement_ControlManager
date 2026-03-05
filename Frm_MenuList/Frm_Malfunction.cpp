#include "Frm_Malfunction.h"
#include "ui_Frm_Malfunction.h"
#include "MalfunctionEditDialog.h"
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

// ==================== 自定义代理类 ====================

// 进度条代理 - GitHub风格
class IssueProgressDelegate : public QStyledItemDelegate {
public:
    IssueProgressDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        int progress = index.data(Qt::UserRole).toInt();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        
        QRect rect = option.rect.adjusted(4, 8, -4, -8);
        
        // 背景
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(234, 238, 242));
        painter->drawRoundedRect(rect, 3, 3);
        
        // 进度条
        if (progress > 0) {
            QRect pRect = rect;
            pRect.setWidth(rect.width() * progress / 100);
            QColor color;
            if (progress >= 100) color = QColor(46, 160, 67);      // 绿色-完成
            else if (progress >= 70) color = QColor(47, 129, 247);  // 蓝色
            else if (progress >= 40) color = QColor(210, 153, 34);  // 黄色
            else color = QColor(218, 54, 51);                        // 红色
            painter->setBrush(color);
            painter->drawRoundedRect(pRect, 3, 3);
        }
        
        // 文字
        painter->setPen(progress > 50 ? Qt::white : QColor(87, 96, 106));
        QFont font = painter->font();
        font.setPointSize(9);
        painter->setFont(font);
        painter->drawText(rect, Qt::AlignCenter, QString("%1%").arg(progress));
        
        painter->restore();
    }
};

// 状态代理 - GitHub Issue风格
class IssueStatusDelegate : public QStyledItemDelegate {
public:
    IssueStatusDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QString status = index.data().toString();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }
        
        QColor bgColor, fgColor;
        QString icon;
        
        // GitHub风格状态配色
        if (status == "待处理") {
            bgColor = QColor(234, 238, 242);
            fgColor = QColor(87, 96, 106);
            icon = "⚪";
        } else if (status == "处理中") {
            bgColor = QColor(221, 244, 255);
            fgColor = QColor(9, 105, 218);
            icon = "🔵";
        } else if (status == "待验证") {
            bgColor = QColor(255, 245, 208);
            fgColor = QColor(154, 103, 0);
            icon = "🟡";
        } else if (status == "已解决") {
            bgColor = QColor(218, 251, 225);
            fgColor = QColor(26, 127, 55);
            icon = "🟢";
        } else if (status == "已关闭") {
            bgColor = QColor(246, 232, 255);
            fgColor = QColor(130, 80, 223);
            icon = "🟣";
        } else if (status == "已拒绝") {
            bgColor = QColor(255, 235, 233);
            fgColor = QColor(207, 34, 46);
            icon = "🔴";
        } else {
            bgColor = QColor(245, 245, 245);
            fgColor = QColor(97, 97, 97);
            icon = "⚫";
        }
        
        QRect rect = option.rect.adjusted(6, 5, -6, -5);
        
        // 绘制圆角矩形背景
        painter->setBrush(bgColor);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 12, 12);
        
        // 绘制文字
        painter->setPen(fgColor);
        QFont font = painter->font();
        font.setPointSize(9);
        font.setBold(true);
        painter->setFont(font);
        painter->drawText(rect, Qt::AlignCenter, icon + " " + status);
        
        painter->restore();
    }
};

// 优先级代理 - 带颜色标签
class IssuePriorityDelegate : public QStyledItemDelegate {
public:
    IssuePriorityDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QString priority = index.data().toString();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }
        
        QColor bgColor, fgColor;
        QString icon;
        
        if (priority == "紧急") {
            bgColor = QColor(255, 235, 233);
            fgColor = QColor(207, 34, 46);
            icon = "🔴";
        } else if (priority == "高") {
            bgColor = QColor(255, 245, 208);
            fgColor = QColor(154, 103, 0);
            icon = "🟠";
        } else if (priority == "普通") {
            bgColor = QColor(218, 251, 225);
            fgColor = QColor(26, 127, 55);
            icon = "🟢";
        } else {
            bgColor = QColor(221, 244, 255);
            fgColor = QColor(9, 105, 218);
            icon = "🔵";
        }
        
        QRect rect = option.rect.adjusted(8, 6, -8, -6);
        
        painter->setBrush(bgColor);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 4, 4);
        
        painter->setPen(fgColor);
        QFont font = painter->font();
        font.setPointSize(9);
        font.setBold(true);
        painter->setFont(font);
        painter->drawText(rect, Qt::AlignCenter, icon + priority);
        
        painter->restore();
    }
};

// 严重程度代理
class IssueSeverityDelegate : public QStyledItemDelegate {
public:
    IssueSeverityDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QString severity = index.data().toString();
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        
        if (option.state & QStyle::State_Selected) {
            painter->fillRect(option.rect, option.palette.highlight());
        }
        
        QColor bgColor, fgColor;
        
        if (severity == "致命") {
            bgColor = QColor(139, 0, 0);
            fgColor = Qt::white;
        } else if (severity == "严重") {
            bgColor = QColor(207, 34, 46);
            fgColor = Qt::white;
        } else if (severity == "一般") {
            bgColor = QColor(210, 153, 34);
            fgColor = Qt::white;
        } else {
            bgColor = QColor(47, 129, 247);
            fgColor = Qt::white;
        }
        
        QRect rect = option.rect.adjusted(10, 7, -10, -7);
        
        painter->setBrush(bgColor);
        painter->setPen(Qt::NoPen);
        painter->drawRoundedRect(rect, 3, 3);
        
        painter->setPen(fgColor);
        QFont font = painter->font();
        font.setPointSize(9);
        painter->setFont(font);
        painter->drawText(rect, Qt::AlignCenter, severity);
        
        painter->restore();
    }
};

// ==================== MalfunctionSortFilterModel ====================

MalfunctionSortFilterModel::MalfunctionSortFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

void MalfunctionSortFilterModel::setStatusFilter(const QString &status)
{
    m_statusFilter = status;
    invalidateFilter();
}

void MalfunctionSortFilterModel::setPriorityFilter(const QString &priority)
{
    m_priorityFilter = priority;
    invalidateFilter();
}

void MalfunctionSortFilterModel::setAssigneeFilter(const QString &assignee)
{
    m_assigneeFilter = assignee;
    invalidateFilter();
}

void MalfunctionSortFilterModel::setCategoryFilter(const QString &category)
{
    m_categoryFilter = category;
    invalidateFilter();
}

void MalfunctionSortFilterModel::setKeywordFilter(const QString &keyword)
{
    m_keywordFilter = keyword;
    invalidateFilter();
}

void MalfunctionSortFilterModel::clearFilters()
{
    m_statusFilter.clear();
    m_priorityFilter.clear();
    m_assigneeFilter.clear();
    m_categoryFilter.clear();
    m_keywordFilter.clear();
    invalidateFilter();
}

bool MalfunctionSortFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    QAbstractItemModel *model = sourceModel();
    if (!model) return true;
    
    // 状态筛选 (列9)
    if (!m_statusFilter.isEmpty()) {
        QString status = model->data(model->index(sourceRow, 9, sourceParent)).toString();
        if (status != m_statusFilter) return false;
    }
    
    // 优先级筛选 (列6)
    if (!m_priorityFilter.isEmpty()) {
        QString priority = model->data(model->index(sourceRow, 6, sourceParent)).toString();
        if (priority != m_priorityFilter) return false;
    }
    
    // 责任人筛选 (列5)
    if (!m_assigneeFilter.isEmpty()) {
        QString assignee = model->data(model->index(sourceRow, 5, sourceParent)).toString();
        if (!assignee.contains(m_assigneeFilter, Qt::CaseInsensitive)) return false;
    }
    
    // 分类筛选 (列11)
    if (!m_categoryFilter.isEmpty()) {
        QString category = model->data(model->index(sourceRow, 11, sourceParent)).toString();
        if (category != m_categoryFilter) return false;
    }
    
    // 关键字搜索
    if (!m_keywordFilter.isEmpty()) {
        QString issueId = model->data(model->index(sourceRow, 1, sourceParent)).toString();
        QString title = model->data(model->index(sourceRow, 2, sourceParent)).toString();
        QString description = model->data(model->index(sourceRow, 3, sourceParent)).toString();
        QString reporter = model->data(model->index(sourceRow, 4, sourceParent)).toString();
        QString assignee = model->data(model->index(sourceRow, 5, sourceParent)).toString();
        
        if (!issueId.contains(m_keywordFilter, Qt::CaseInsensitive) &&
            !title.contains(m_keywordFilter, Qt::CaseInsensitive) &&
            !description.contains(m_keywordFilter, Qt::CaseInsensitive) &&
            !reporter.contains(m_keywordFilter, Qt::CaseInsensitive) &&
            !assignee.contains(m_keywordFilter, Qt::CaseInsensitive)) {
            return false;
        }
    }
    
    return true;
}

bool MalfunctionSortFilterModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    int column = left.column();
    
    // 序号列 - 数字排序
    if (column == 0) {
        return sourceModel()->data(left).toInt() < sourceModel()->data(right).toInt();
    }
    
    // 进度列 - 数字排序
    if (column == 10) {
        return sourceModel()->data(left, Qt::UserRole).toInt() < 
               sourceModel()->data(right, Qt::UserRole).toInt();
    }
    
    // 日期列 - 日期排序
    if (column == 7 || column == 8) {
        QDate leftDate = QDate::fromString(sourceModel()->data(left).toString(), "yyyy-MM-dd");
        QDate rightDate = QDate::fromString(sourceModel()->data(right).toString(), "yyyy-MM-dd");
        return leftDate < rightDate;
    }
    
    // 默认字符串排序
    return sourceModel()->data(left).toString() < sourceModel()->data(right).toString();
}

// ==================== Frm_Malfunction ====================

Frm_Malfunction::Frm_Malfunction(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Frm_Malfunction),
    issueModel(nullptr),
    proxyModel(nullptr),
    contextMenu(nullptr),
    autoRefreshTimer(nullptr),
    currentRow(-1)
{
    ui->setupUi(this);
    initDatabase();
    initForm();
    initTableView();
    initFilters();
    initContextMenu();
    initConnections();
    loadAllIssues();
}

Frm_Malfunction::~Frm_Malfunction()
{
    if (autoRefreshTimer) {
        autoRefreshTimer->stop();
        delete autoRefreshTimer;
    }
    delete issueModel;
    delete proxyModel;
    delete contextMenu;
    delete ui;
}

void Frm_Malfunction::initDatabase()
{
    db = App_DBBase::getDatabase("Malfunction");
    if (!db.open()) {
        qDebug() << "故障清单数据库连接失败:" << db.lastError().text();
    } else {
        qDebug() << "故障清单数据库连接成功";
    }
}

void Frm_Malfunction::initForm()
{
    setWindowTitle("故障/问题清单管理");
    
    QDate today = QDate::currentDate();
    ui->reportDateFrom->setDate(today.addMonths(-3));
    ui->reportDateTo->setDate(today);
    ui->dueDateFrom->setDate(today);
    ui->dueDateTo->setDate(today.addMonths(3));
    
    autoRefreshTimer = new QTimer(this);
    autoRefreshTimer->setInterval(60000);
}

void Frm_Malfunction::initTableView()
{
    issueModel = new QStandardItemModel(this);
    
    // 列: 序号, 问题ID, 标题, 描述, 报告人, 责任人, 优先级, 严重程度, 报告日期, 状态, 进度, 分类, 预期日期, 备注
    QStringList headers = {
        "序号", "问题ID", "标题", "描述摘要", "报告人", "责任人",
        "优先级", "严重程度", "报告日期", "状态", "进度", "分类", "截止日期", "备注"
    };
    issueModel->setHorizontalHeaderLabels(headers);
    
    proxyModel = new MalfunctionSortFilterModel(this);
    proxyModel->setSourceModel(issueModel);
    
    ui->issueTableView->setModel(proxyModel);
    ui->issueTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->issueTableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->issueTableView->setAlternatingRowColors(true);
    ui->issueTableView->setSortingEnabled(true);
    ui->issueTableView->horizontalHeader()->setStretchLastSection(true);
    ui->issueTableView->verticalHeader()->setDefaultSectionSize(40);
    ui->issueTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->issueTableView->setContextMenuPolicy(Qt::CustomContextMenu);
    
    // 设置列宽
    int widths[] = {45, 110, 200, 180, 80, 80, 70, 70, 90, 80, 80, 70, 90};
    for (int i = 0; i < 13; i++) {
        ui->issueTableView->setColumnWidth(i, widths[i]);
    }
    
    // 设置代理
    ui->issueTableView->setItemDelegateForColumn(6, new IssuePriorityDelegate(this));
    ui->issueTableView->setItemDelegateForColumn(7, new IssueSeverityDelegate(this));
    ui->issueTableView->setItemDelegateForColumn(9, new IssueStatusDelegate(this));
    ui->issueTableView->setItemDelegateForColumn(10, new IssueProgressDelegate(this));
}

void Frm_Malfunction::initFilters()
{
    // 状态筛选 - GitHub风格
    ui->statusCombo->addItem("全部状态", "");
    ui->statusCombo->addItem("⚪ 待处理", "待处理");
    ui->statusCombo->addItem("🔵 处理中", "处理中");
    ui->statusCombo->addItem("🟡 待验证", "待验证");
    ui->statusCombo->addItem("🟢 已解决", "已解决");
    ui->statusCombo->addItem("🟣 已关闭", "已关闭");
    ui->statusCombo->addItem("🔴 已拒绝", "已拒绝");
    
    // 优先级筛选
    ui->priorityCombo->addItem("全部优先级", "");
    ui->priorityCombo->addItem("🔴 紧急", "紧急");
    ui->priorityCombo->addItem("🟠 高", "高");
    ui->priorityCombo->addItem("🟢 普通", "普通");
    ui->priorityCombo->addItem("🔵 低", "低");
    
    // 分类筛选
    ui->categoryCombo->addItem("全部分类", "");
    ui->categoryCombo->addItem("🐛 Bug", "Bug");
    ui->categoryCombo->addItem("✨ 需求", "需求");
    ui->categoryCombo->addItem("🔧 优化", "优化");
    ui->categoryCombo->addItem("❓ 咨询", "咨询");
    ui->categoryCombo->addItem("📋 任务", "任务");
    
    // 责任人筛选
    ui->assigneeCombo->addItem("全部责任人", "");
    loadAssigneeList();
}

void Frm_Malfunction::initContextMenu()
{
    contextMenu = new QMenu(this);
    
    // 查看操作
    connect(contextMenu->addAction("📋 查看详情"), &QAction::triggered, 
            this, &Frm_Malfunction::onViewIssueDetail);
    connect(contextMenu->addAction("✏️ 编辑问题"), &QAction::triggered, 
            this, &Frm_Malfunction::onEditIssueClicked);
    connect(contextMenu->addAction("📜 查看时间线"), &QAction::triggered, 
            this, &Frm_Malfunction::onViewTimeline);
    
    contextMenu->addSeparator();
    
    // 状态操作
    connect(contextMenu->addAction("📊 更新进度"), &QAction::triggered, 
            this, &Frm_Malfunction::onUpdateProgress);
    connect(contextMenu->addAction("🔄 更新状态"), &QAction::triggered, 
            this, &Frm_Malfunction::onUpdateStatus);
    connect(contextMenu->addAction("👤 指派给..."), &QAction::triggered, 
            this, &Frm_Malfunction::onAssignTo);
    
    contextMenu->addSeparator();
    
    // 其他操作
    connect(contextMenu->addAction("💬 添加备注"), &QAction::triggered, 
            this, &Frm_Malfunction::onAddComment);
    
    contextMenu->addSeparator();
    
    // 删除操作
    connect(contextMenu->addAction("🗑️ 删除"), &QAction::triggered, 
            this, &Frm_Malfunction::onDeleteIssueClicked);
}

void Frm_Malfunction::initConnections()
{
    // 搜索筛选
    connect(ui->searchBtn, &QPushButton::clicked, this, &Frm_Malfunction::onSearchClicked);
    connect(ui->resetBtn, &QPushButton::clicked, this, &Frm_Malfunction::onResetClicked);
    connect(ui->keywordEdit, &QLineEdit::returnPressed, this, &Frm_Malfunction::onSearchClicked);
    connect(ui->statusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &Frm_Malfunction::onStatusFilterChanged);
    connect(ui->priorityCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &Frm_Malfunction::onPriorityFilterChanged);
    connect(ui->categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &Frm_Malfunction::onCategoryFilterChanged);
    
    // CRUD操作
    connect(ui->addBtn, &QPushButton::clicked, this, &Frm_Malfunction::onAddIssueClicked);
    connect(ui->editBtn, &QPushButton::clicked, this, &Frm_Malfunction::onEditIssueClicked);
    connect(ui->deleteBtn, &QPushButton::clicked, this, &Frm_Malfunction::onDeleteIssueClicked);
    connect(ui->refreshBtn, &QPushButton::clicked, this, &Frm_Malfunction::onRefreshClicked);
    connect(ui->batchAssignBtn, &QPushButton::clicked, this, &Frm_Malfunction::onBatchAssignClicked);
    connect(ui->batchCloseBtn, &QPushButton::clicked, this, &Frm_Malfunction::onBatchCloseClicked);
    
    // 导出功能
    connect(ui->exportExcelBtn, &QPushButton::clicked, this, &Frm_Malfunction::onExportExcelClicked);
    connect(ui->exportPdfBtn, &QPushButton::clicked, this, &Frm_Malfunction::onExportPDFClicked);
    connect(ui->printBtn, &QPushButton::clicked, this, &Frm_Malfunction::onPrintClicked);
    connect(ui->statisticsBtn, &QPushButton::clicked, this, &Frm_Malfunction::onShowStatistics);
    
    // 表格操作
    connect(ui->issueTableView, &QTableView::doubleClicked, 
            this, &Frm_Malfunction::onTableDoubleClicked);
    connect(ui->issueTableView, &QTableView::customContextMenuRequested, 
            this, &Frm_Malfunction::onTableRightClicked);
    connect(ui->issueTableView->selectionModel(), &QItemSelectionModel::selectionChanged, 
            this, &Frm_Malfunction::onTableSelectionChanged);
    
    // 自动刷新
    connect(ui->autoRefreshCheck, &QCheckBox::toggled, this, &Frm_Malfunction::onAutoRefreshToggled);
    connect(autoRefreshTimer, &QTimer::timeout, this, &Frm_Malfunction::onAutoRefresh);
}

void Frm_Malfunction::loadAllIssues()
{
    issueModel->removeRows(0, issueModel->rowCount());
    ui->statusLabel->setText("正在加载...");
    QApplication::processEvents();
    
    if (!db.isOpen()) {
        showMessage("错误", "数据库未连接", true);
        ui->statusLabel->setText("数据库未连接");
        return;
    }
    
    QSqlQuery query(db);
    QString sql = "SELECT id, issue_id, title, description, reporter, assignee, "
                  "priority, severity, report_date, status, progress, category, "
                  "due_date, remarks FROM malfunction_main_table "
                  "WHERE is_deleted = 0 ORDER BY report_date DESC, priority DESC";
    
    if (!query.exec(sql)) {
        showMessage("错误", "加载数据失败: " + query.lastError().text(), true);
        return;
    }
    
    while (query.next()) {
        MalfunctionInfo issue;
        issue.id = query.value(0).toInt();
        issue.issueId = query.value(1).toString();
        issue.title = query.value(2).toString();
        issue.description = query.value(3).toString();
        issue.reporter = query.value(4).toString();
        issue.assignee = query.value(5).toString();
        issue.priority = query.value(6).toString();
        issue.severity = query.value(7).toString();
        issue.reportDate = query.value(8).toDate().toString("yyyy-MM-dd");
        issue.status = query.value(9).toString();
        issue.progress = query.value(10).toInt();
        issue.category = query.value(11).toString();
        issue.dueDate = query.value(12).toDate().toString("yyyy-MM-dd");
        issue.remarks = query.value(13).toString();
        
        addIssueToModel(issue);
    }
    
    updateStatistics();
    highlightOverdueIssues();
    
    ui->countLabel->setText(QString("共 %1 条记录").arg(issueModel->rowCount()));
    ui->lastUpdateLabel->setText(QString("最后更新: %1").arg(
        QDateTime::currentDateTime().toString("HH:mm:ss")));
    ui->statusLabel->setText("就绪");
}

void Frm_Malfunction::loadAssigneeList()
{
    if (!db.isOpen()) return;
    
    QSqlQuery query(db);
    query.exec("SELECT DISTINCT assignee FROM malfunction_main_table "
               "WHERE assignee IS NOT NULL AND assignee != '' ORDER BY assignee");
    
    while (query.next()) {
        ui->assigneeCombo->addItem(query.value(0).toString());
    }
}

void Frm_Malfunction::loadModuleList()
{
    if (!db.isOpen()) return;
    
    QSqlQuery query(db);
    query.exec("SELECT DISTINCT module FROM malfunction_main_table "
               "WHERE module IS NOT NULL AND module != '' ORDER BY module");
    
    // 加载到模块下拉框（如果有的话）
}

void Frm_Malfunction::addIssueToModel(const MalfunctionInfo &issue)
{
    int row = issueModel->rowCount();
    issueModel->insertRow(row);
    
    auto setItem = [&](int col, const QString &text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
        QStandardItem *item = new QStandardItem(text);
        item->setTextAlignment(align);
        issueModel->setItem(row, col, item);
    };
    
    setItem(0, QString::number(row + 1), Qt::AlignCenter);
    setItem(1, issue.issueId);
    setItem(2, issue.title);
    
    // 描述截取摘要
    QString descSummary = issue.description;
    if (descSummary.length() > 50) {
        descSummary = descSummary.left(50) + "...";
    }
    setItem(3, descSummary);
    
    setItem(4, issue.reporter, Qt::AlignCenter);
    setItem(5, issue.assignee, Qt::AlignCenter);
    setItem(6, issue.priority, Qt::AlignCenter);
    setItem(7, issue.severity, Qt::AlignCenter);
    setItem(8, issue.reportDate, Qt::AlignCenter);
    setItem(9, issue.status, Qt::AlignCenter);
    
    // 进度列
    QStandardItem *progressItem = new QStandardItem();
    progressItem->setData(issue.progress, Qt::UserRole);
    progressItem->setText(QString("%1%").arg(issue.progress));
    progressItem->setTextAlignment(Qt::AlignCenter);
    issueModel->setItem(row, 10, progressItem);
    
    setItem(11, issue.category, Qt::AlignCenter);
    setItem(12, issue.dueDate, Qt::AlignCenter);
    setItem(13, issue.remarks);
}

void Frm_Malfunction::updateStatistics()
{
    int total = issueModel->rowCount();
    int pending = 0, processing = 0, verifying = 0, resolved = 0, closed = 0, rejected = 0;
    int urgent = 0, overdue = 0;
    
    for (int row = 0; row < total; ++row) {
        QString status = issueModel->item(row, 9)->text();
        QString priority = issueModel->item(row, 6)->text();
        int days = calculateDaysOverdue(issueModel->item(row, 12)->text());
        
        if (status == "待处理") pending++;
        else if (status == "处理中") processing++;
        else if (status == "待验证") verifying++;
        else if (status == "已解决") resolved++;
        else if (status == "已关闭") closed++;
        else if (status == "已拒绝") rejected++;
        
        if (priority == "紧急") urgent++;
        if (days < 0 && status != "已解决" && status != "已关闭" && status != "已拒绝") {
            overdue++;
        }
    }
    
    ui->statsTotalValue->setText(QString::number(total));
    ui->statsPendingValue->setText(QString::number(pending));
    ui->statsProcessingValue->setText(QString::number(processing));
    ui->statsResolvedValue->setText(QString::number(resolved + closed));
    ui->statsOverdueValue->setText(QString::number(overdue));
    ui->statsUrgentValue->setText(QString::number(urgent));
    
    // 计算解决率
    int resolvedTotal = resolved + closed;
    int percentage = total > 0 ? (resolvedTotal * 100 / total) : 0;
    ui->statsResolveRateValue->setText(QString("%1%").arg(percentage));
}

int Frm_Malfunction::calculateDaysOverdue(const QString &dueDate)
{
    QDate due = QDate::fromString(dueDate, "yyyy-MM-dd");
    if (!due.isValid()) return 999;
    return QDate::currentDate().daysTo(due);
}

void Frm_Malfunction::highlightOverdueIssues()
{
    for (int row = 0; row < issueModel->rowCount(); ++row) {
        QString status = issueModel->item(row, 9)->text();
        int days = calculateDaysOverdue(issueModel->item(row, 12)->text());
        
        QColor bgColor = Qt::white;
        
        // 已逾期 - 红色背景
        if (days < 0 && status != "已解决" && status != "已关闭" && status != "已拒绝") {
            bgColor = QColor(255, 235, 233);
        }
        // 即将到期 (3天内) - 黄色背景
        else if (days >= 0 && days <= 3 && status != "已解决" && status != "已关闭") {
            bgColor = QColor(255, 245, 208);
        }
        
        if (bgColor != Qt::white) {
            for (int col = 0; col < issueModel->columnCount(); ++col) {
                QStandardItem *item = issueModel->item(row, col);
                if (item) {
                    item->setBackground(bgColor);
                }
            }
        }
    }
}

// ==================== 搜索筛选槽函数 ====================

void Frm_Malfunction::onSearchClicked()
{
    proxyModel->setKeywordFilter(ui->keywordEdit->text().trimmed());
    proxyModel->setStatusFilter(ui->statusCombo->currentData().toString());
    proxyModel->setPriorityFilter(ui->priorityCombo->currentData().toString());
    proxyModel->setCategoryFilter(ui->categoryCombo->currentData().toString());
    
    ui->countLabel->setText(QString("显示 %1 / 共 %2 条").arg(
        proxyModel->rowCount()).arg(issueModel->rowCount()));
}

void Frm_Malfunction::onResetClicked()
{
    ui->keywordEdit->clear();
    ui->statusCombo->setCurrentIndex(0);
    ui->priorityCombo->setCurrentIndex(0);
    ui->categoryCombo->setCurrentIndex(0);
    ui->assigneeCombo->setCurrentIndex(0);
    proxyModel->clearFilters();
    ui->countLabel->setText(QString("共 %1 条记录").arg(issueModel->rowCount()));
}

void Frm_Malfunction::onStatusFilterChanged(int) { onSearchClicked(); }
void Frm_Malfunction::onPriorityFilterChanged(int) { onSearchClicked(); }
void Frm_Malfunction::onCategoryFilterChanged(int) { onSearchClicked(); }

// ==================== CRUD槽函数 ====================

void Frm_Malfunction::onAddIssueClicked()
{
    MalfunctionEditDialog dlg(this, MalfunctionEditDialog::AddMode);
    dlg.setDatabase(db);
    
    if (dlg.exec() == QDialog::Accepted) {
        MalfunctionInfo issue = dlg.getIssueData();
        if (insertIssue(issue)) {
            addTimeline(issue.issueId, "创建", "问题已创建");
            showMessage("成功", "问题已成功添加！");
            loadAllIssues();
        } else {
            showMessage("错误", "添加问题失败！", true);
        }
    }
}

void Frm_Malfunction::onEditIssueClicked()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) {
        showMessage("提示", "请先选择一个问题");
        return;
    }
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    
    MalfunctionInfo issue = getIssueFromDatabase(issueId);
    
    MalfunctionEditDialog dlg(this, MalfunctionEditDialog::EditMode);
    dlg.setDatabase(db);
    dlg.setIssueData(issue);
    
    if (dlg.exec() == QDialog::Accepted) {
        MalfunctionInfo newIssue = dlg.getIssueData();
        if (updateIssue(newIssue)) {
            addTimeline(issueId, "更新", "问题信息已更新");
            showMessage("成功", "问题信息已更新！");
            loadAllIssues();
        } else {
            showMessage("错误", "更新问题失败！", true);
        }
    }
}

void Frm_Malfunction::onDeleteIssueClicked()
{
    QModelIndexList selected = ui->issueTableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        showMessage("提示", "请先选择要删除的问题");
        return;
    }
    
    if (!confirmAction("确认删除", QString("确定要删除选中的 %1 个问题吗？").arg(selected.size()))) {
        return;
    }
    
    int successCount = 0;
    for (const QModelIndex &proxyIndex : selected) {
        QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
        if (deleteIssue(issueId)) {
            successCount++;
        }
    }
    
    showMessage("完成", QString("成功删除 %1 个问题").arg(successCount));
    loadAllIssues();
}

void Frm_Malfunction::onRefreshClicked()
{
    loadAllIssues();
}

void Frm_Malfunction::onBatchAssignClicked()
{
    QModelIndexList selected = ui->issueTableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        showMessage("提示", "请先选择要批量指派的问题");
        return;
    }
    
    QStringList assignees;
    QSqlQuery query(db);
    query.exec("SELECT DISTINCT assignee FROM malfunction_main_table WHERE assignee != ''");
    while (query.next()) {
        assignees << query.value(0).toString();
    }
    
    bool ok;
    QString assignee = QInputDialog::getItem(this, "批量指派", "选择责任人:", 
                                              assignees, 0, true, &ok);
    if (!ok || assignee.isEmpty()) return;
    
    int successCount = 0;
    for (const QModelIndex &proxyIndex : selected) {
        QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
        
        QSqlQuery updateQuery(db);
        updateQuery.prepare("UPDATE malfunction_main_table SET assignee = ?, "
                           "update_time = datetime('now') WHERE issue_id = ?");
        updateQuery.addBindValue(assignee);
        updateQuery.addBindValue(issueId);
        
        if (updateQuery.exec()) {
            addTimeline(issueId, "指派", QString("问题已指派给 %1").arg(assignee));
            successCount++;
        }
    }
    
    showMessage("完成", QString("成功指派 %1 个问题给 %2").arg(successCount).arg(assignee));
    loadAllIssues();
}

void Frm_Malfunction::onBatchCloseClicked()
{
    QModelIndexList selected = ui->issueTableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        showMessage("提示", "请先选择要批量关闭的问题");
        return;
    }
    
    if (!confirmAction("确认关闭", QString("确定要关闭选中的 %1 个问题吗？").arg(selected.size()))) {
        return;
    }
    
    int successCount = 0;
    for (const QModelIndex &proxyIndex : selected) {
        QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
        QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
        
        QSqlQuery updateQuery(db);
        updateQuery.prepare("UPDATE malfunction_main_table SET status = '已关闭', "
                           "progress = 100, resolved_date = date('now'), "
                           "update_time = datetime('now') WHERE issue_id = ?");
        updateQuery.addBindValue(issueId);
        
        if (updateQuery.exec()) {
            addTimeline(issueId, "关闭", "问题已关闭");
            successCount++;
        }
    }
    
    showMessage("完成", QString("成功关闭 %1 个问题").arg(successCount));
    loadAllIssues();
}

// ==================== 表格操作槽函数 ====================

void Frm_Malfunction::onTableDoubleClicked(const QModelIndex &)
{
    onEditIssueClicked();
}

void Frm_Malfunction::onTableRightClicked(const QPoint &pos)
{
    if (ui->issueTableView->indexAt(pos).isValid()) {
        contextMenu->exec(ui->issueTableView->viewport()->mapToGlobal(pos));
    }
}

void Frm_Malfunction::onTableSelectionChanged()
{
    bool hasSelection = ui->issueTableView->currentIndex().isValid();
    ui->editBtn->setEnabled(hasSelection);
    ui->deleteBtn->setEnabled(hasSelection);
}

void Frm_Malfunction::onViewIssueDetail()
{
    onEditIssueClicked();
}

void Frm_Malfunction::onUpdateProgress()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) return;
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    int currentProgress = issueModel->item(sourceIndex.row(), 10)->data(Qt::UserRole).toInt();
    
    bool ok;
    int newProgress = QInputDialog::getInt(this, "更新进度", "请输入新的进度 (0-100):", 
                                           currentProgress, 0, 100, 5, &ok);
    if (!ok) return;
    
    QSqlQuery query(db);
    query.prepare("UPDATE malfunction_main_table SET progress = ?, update_time = datetime('now') WHERE issue_id = ?");
    query.addBindValue(newProgress);
    query.addBindValue(issueId);
    
    if (query.exec()) {
        addTimeline(issueId, "进度更新", QString("进度更新为 %1%").arg(newProgress));
        loadAllIssues();
    }
}

void Frm_Malfunction::onUpdateStatus()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) return;
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    QString currentStatus = issueModel->item(sourceIndex.row(), 9)->text();
    
    QStringList statuses = {"待处理", "处理中", "待验证", "已解决", "已关闭", "已拒绝"};
    int currentIndex = statuses.indexOf(currentStatus);
    
    bool ok;
    QString newStatus = QInputDialog::getItem(this, "更新状态", "选择新状态:", 
                                               statuses, currentIndex, false, &ok);
    if (!ok || newStatus.isEmpty()) return;
    
    QSqlQuery query(db);
    if (newStatus == "已解决" || newStatus == "已关闭") {
        query.prepare("UPDATE malfunction_main_table SET status = ?, resolved_date = date('now'), "
                     "update_time = datetime('now') WHERE issue_id = ?");
    } else {
        query.prepare("UPDATE malfunction_main_table SET status = ?, update_time = datetime('now') WHERE issue_id = ?");
    }
    query.addBindValue(newStatus);
    query.addBindValue(issueId);
    
    if (query.exec()) {
        addTimeline(issueId, "状态变更", QString("状态更新为 %1").arg(newStatus));
        loadAllIssues();
    }
}

void Frm_Malfunction::onAssignTo()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) return;
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    
    bool ok;
    QString assignee = QInputDialog::getText(this, "指派责任人", "请输入责任人姓名:", 
                                              QLineEdit::Normal, "", &ok);
    if (!ok || assignee.isEmpty()) return;
    
    QSqlQuery query(db);
    query.prepare("UPDATE malfunction_main_table SET assignee = ?, update_time = datetime('now') WHERE issue_id = ?");
    query.addBindValue(assignee);
    query.addBindValue(issueId);
    
    if (query.exec()) {
        addTimeline(issueId, "指派", QString("问题已指派给 %1").arg(assignee));
        loadAllIssues();
    }
}

void Frm_Malfunction::onAddComment()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) return;
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    
    bool ok;
    QString comment = QInputDialog::getMultiLineText(this, "添加备注", "请输入备注内容:", "", &ok);
    if (!ok || comment.isEmpty()) return;
    
    addTimeline(issueId, "备注", comment);
    showMessage("成功", "备注已添加");
}

void Frm_Malfunction::onViewTimeline()
{
    QModelIndex proxyIndex = ui->issueTableView->currentIndex();
    if (!proxyIndex.isValid()) return;
    
    QModelIndex sourceIndex = proxyModel->mapToSource(proxyIndex);
    QString issueId = issueModel->item(sourceIndex.row(), 1)->text();
    QString title = issueModel->item(sourceIndex.row(), 2)->text();
    
    QSqlQuery query(db);
    query.prepare("SELECT action_type, content, action_time, operator FROM malfunction_timeline "
                 "WHERE issue_id = ? ORDER BY action_time DESC");
    query.addBindValue(issueId);
    
    QString timeline = QString("<h3>📜 问题时间线: %1</h3><hr>").arg(title);
    
    if (query.exec()) {
        while (query.next()) {
            QString actionType = query.value(0).toString();
            QString content = query.value(1).toString();
            QString actionTime = query.value(2).toString();
            QString operator_ = query.value(3).toString();
            
            QString icon;
            if (actionType == "创建") icon = "🆕";
            else if (actionType == "更新") icon = "✏️";
            else if (actionType == "状态变更") icon = "🔄";
            else if (actionType == "指派") icon = "👤";
            else if (actionType == "进度更新") icon = "📊";
            else if (actionType == "备注") icon = "💬";
            else if (actionType == "关闭") icon = "🔒";
            else icon = "📌";
            
            timeline += QString("<p><b>%1 %2</b> - %3<br><small style='color:gray'>%4 %5</small></p>")
                       .arg(icon).arg(actionType).arg(content).arg(actionTime).arg(operator_);
        }
    }
    
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("问题时间线");
    msgBox.setTextFormat(Qt::RichText);
    msgBox.setText(timeline);
    msgBox.exec();
}

void Frm_Malfunction::onAutoRefreshToggled(bool checked)
{
    checked ? autoRefreshTimer->start() : autoRefreshTimer->stop();
}

void Frm_Malfunction::onAutoRefresh()
{
    loadAllIssues();
}

// ==================== 导出功能 ====================

void Frm_Malfunction::onExportExcelClicked()
{
    QString defaultName = QString("故障问题清单_%1.xlsx").arg(
        QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, "导出到Excel",
        QDir::homePath() + "/" + defaultName, "Excel文件 (*.xlsx)");
    
    if (fileName.isEmpty()) return;
    
    if (exportToExcel(fileName)) {
        showMessage("成功", "数据已成功导出到:\n" + fileName);
    } else {
        showMessage("错误", "导出失败", true);
    }
}

void Frm_Malfunction::onExportPDFClicked()
{
    QString defaultName = QString("故障问题清单_%1.pdf").arg(
        QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, "导出到PDF",
        QDir::homePath() + "/" + defaultName, "PDF文件 (*.pdf)");
    
    if (fileName.isEmpty()) return;
    
    if (exportToPDF(fileName)) {
        showMessage("成功", "数据已成功导出到:\n" + fileName);
    }
}

void Frm_Malfunction::onPrintClicked()
{
    QPrinter printer;
    QPrintDialog dialog(&printer, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        QTextDocument doc;
        doc.setHtml(generateReportHTML());
        doc.print(&printer);
    }
}

void Frm_Malfunction::onShowStatistics()
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("问题统计");
    msgBox.setTextFormat(Qt::RichText);
    msgBox.setText(generateStatisticsHTML());
    msgBox.exec();
}

bool Frm_Malfunction::exportToExcel(const QString &fileName)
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
    dataFormat.setBorderStyle(QXlsx::Format::BorderThin);
    dataFormat.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    
    QXlsx::Format centerFormat = dataFormat;
    centerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    
    // 写入标题
    xlsx.write(1, 1, "故障/问题清单报告", titleFormat);
    xlsx.mergeCells("A1:N1");
    xlsx.setRowHeight(1, 30);
    
    // 生成时间
    QXlsx::Format timeFormat;
    timeFormat.setFontSize(10);
    timeFormat.setFontColor(QColor("#666666"));
    timeFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    xlsx.mergeCells("A2:N2");
    xlsx.write("A2", QString("生成时间: %1").arg(
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")), timeFormat);
    
    // 表头
    QStringList headers = {"序号", "问题ID", "标题", "描述", "报告人", "责任人",
                          "优先级", "严重程度", "报告日期", "截止日期", "状态", "进度", "分类", "备注"};
    for (int col = 0; col < headers.size(); ++col) {
        xlsx.write(4, col + 1, headers[col], headerFormat);
    }
    xlsx.setRowHeight(4, 25);
    
    // 设置列宽
    xlsx.setColumnWidth(1, 6);
    xlsx.setColumnWidth(2, 14);
    xlsx.setColumnWidth(3, 25);
    xlsx.setColumnWidth(4, 30);
    xlsx.setColumnWidth(5, 10);
    xlsx.setColumnWidth(6, 10);
    xlsx.setColumnWidth(7, 8);
    xlsx.setColumnWidth(8, 10);
    xlsx.setColumnWidth(9, 12);
    xlsx.setColumnWidth(10, 12);
    xlsx.setColumnWidth(11, 10);
    xlsx.setColumnWidth(12, 8);
    xlsx.setColumnWidth(13, 8);
    xlsx.setColumnWidth(14, 20);
    
    // 写入数据
    for (int i = 0; i < proxyModel->rowCount(); ++i) {
        int sourceRow = proxyModel->mapToSource(proxyModel->index(i, 0)).row();
        int excelRow = i + 5;
        
        xlsx.write(excelRow, 1, i + 1, centerFormat);
        xlsx.write(excelRow, 2, issueModel->item(sourceRow, 1)->text(), dataFormat);
        xlsx.write(excelRow, 3, issueModel->item(sourceRow, 2)->text(), dataFormat);
        xlsx.write(excelRow, 4, issueModel->item(sourceRow, 3)->text(), dataFormat);
        xlsx.write(excelRow, 5, issueModel->item(sourceRow, 4)->text(), centerFormat);
        xlsx.write(excelRow, 6, issueModel->item(sourceRow, 5)->text(), centerFormat);
        xlsx.write(excelRow, 7, issueModel->item(sourceRow, 6)->text(), centerFormat);
        xlsx.write(excelRow, 8, issueModel->item(sourceRow, 7)->text(), centerFormat);
        xlsx.write(excelRow, 9, issueModel->item(sourceRow, 8)->text(), centerFormat);
        xlsx.write(excelRow, 10, issueModel->item(sourceRow, 12)->text(), centerFormat);
        xlsx.write(excelRow, 11, issueModel->item(sourceRow, 9)->text(), centerFormat);
        xlsx.write(excelRow, 12, issueModel->item(sourceRow, 10)->data(Qt::UserRole).toInt(), centerFormat);
        xlsx.write(excelRow, 13, issueModel->item(sourceRow, 11)->text(), centerFormat);
        xlsx.write(excelRow, 14, issueModel->item(sourceRow, 13)->text(), dataFormat);
        
        xlsx.setRowHeight(excelRow, 20);
    }
    
    return xlsx.saveAs(fileName);
}

bool Frm_Malfunction::exportToPDF(const QString &fileName)
{
    QPrinter printer;
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Landscape);
    
    QTextDocument doc;
    doc.setHtml(generateReportHTML());
    doc.print(&printer);
    
    return true;
}

QString Frm_Malfunction::generateReportHTML()
{
    QString html = R"(
        <style>
            table { width: 100%; border-collapse: collapse; font-size: 10pt; }
            th { background: #2c5aa0; color: white; padding: 8px; }
            td { border: 1px solid #ddd; padding: 6px; }
            tr:nth-child(even) { background: #f9f9f9; }
            .urgent { color: #cf222e; font-weight: bold; }
            .resolved { color: #1a7f37; }
        </style>
        <h1 style='text-align:center; color:#2c5aa0;'>故障/问题清单报告</h1>
        <p style='text-align:center;'>生成时间: )" + 
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm") + R"(</p>
        <table>
            <tr><th>序号</th><th>问题ID</th><th>标题</th><th>优先级</th><th>状态</th><th>责任人</th><th>截止日期</th></tr>
    )";
    
    for (int i = 0; i < proxyModel->rowCount(); ++i) {
        int row = proxyModel->mapToSource(proxyModel->index(i, 0)).row();
        QString priority = issueModel->item(row, 6)->text();
        QString status = issueModel->item(row, 9)->text();
        
        QString priorityClass = (priority == "紧急") ? " class='urgent'" : "";
        QString statusClass = (status == "已解决" || status == "已关闭") ? " class='resolved'" : "";
        
        html += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td%4>%5</td><td%6>%7</td><td>%8</td><td>%9</td></tr>")
            .arg(i + 1)
            .arg(issueModel->item(row, 1)->text())
            .arg(issueModel->item(row, 2)->text())
            .arg(priorityClass).arg(priority)
            .arg(statusClass).arg(status)
            .arg(issueModel->item(row, 5)->text())
            .arg(issueModel->item(row, 12)->text());
    }
    
    return html + "</table>";
}

QString Frm_Malfunction::generateStatisticsHTML()
{
    int total = issueModel->rowCount();
    int pending = 0, processing = 0, verifying = 0, resolved = 0, closed = 0;
    int urgent = 0, high = 0, normal = 0, low = 0;
    int overdue = 0;
    
    for (int row = 0; row < total; ++row) {
        QString status = issueModel->item(row, 9)->text();
        QString priority = issueModel->item(row, 6)->text();
        int days = calculateDaysOverdue(issueModel->item(row, 12)->text());
        
        if (status == "待处理") pending++;
        else if (status == "处理中") processing++;
        else if (status == "待验证") verifying++;
        else if (status == "已解决") resolved++;
        else if (status == "已关闭") closed++;
        
        if (priority == "紧急") urgent++;
        else if (priority == "高") high++;
        else if (priority == "普通") normal++;
        else low++;
        
        if (days < 0 && status != "已解决" && status != "已关闭") overdue++;
    }
    
    int resolveRate = total > 0 ? ((resolved + closed) * 100 / total) : 0;
    
    return QString(R"(
        <h2>📊 问题统计概览</h2>
        <p>统计时间: %1</p>
        <hr>
        <h3>📈 状态分布</h3>
        <b>总问题数:</b> %2<br>
        <b>⚪ 待处理:</b> %3<br>
        <b>🔵 处理中:</b> %4<br>
        <b>🟡 待验证:</b> %5<br>
        <b>🟢 已解决:</b> %6<br>
        <b>🟣 已关闭:</b> %7<br>
        <hr>
        <h3>🏷️ 优先级分布</h3>
        <b>🔴 紧急:</b> %8<br>
        <b>🟠 高:</b> %9<br>
        <b>🟢 普通:</b> %10<br>
        <b>🔵 低:</b> %11<br>
        <hr>
        <h3>📉 关键指标</h3>
        <b>🔴 逾期问题:</b> %12<br>
        <b>✅ 解决率:</b> %13%
    )")
    .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"))
    .arg(total).arg(pending).arg(processing).arg(verifying).arg(resolved).arg(closed)
    .arg(urgent).arg(high).arg(normal).arg(low)
    .arg(overdue).arg(resolveRate);
}

// ==================== 数据库操作 ====================

bool Frm_Malfunction::insertIssue(const MalfunctionInfo &issue)
{
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO malfunction_main_table (
            issue_id, title, description, priority, severity, status,
            reporter, assignee, report_date, due_date, resolved_date,
            category, module, source_type, source_id, solution,
            impact_assessment, related_docs, progress, labels, remarks,
            is_deleted, create_time, update_time
        ) VALUES (
            ?, ?, ?, ?, ?, ?,
            ?, ?, ?, ?, ?,
            ?, ?, ?, ?, ?,
            ?, ?, ?, ?, ?,
            0, datetime('now'), datetime('now')
        )
    )");
    
    query.addBindValue(issue.issueId);
    query.addBindValue(issue.title);
    query.addBindValue(issue.description);
    query.addBindValue(issue.priority);
    query.addBindValue(issue.severity);
    query.addBindValue(issue.status);
    query.addBindValue(issue.reporter);
    query.addBindValue(issue.assignee);
    query.addBindValue(issue.reportDate);
    query.addBindValue(issue.dueDate);
    query.addBindValue(issue.resolvedDate);
    query.addBindValue(issue.category);
    query.addBindValue(issue.module);
    query.addBindValue(issue.sourceType);
    query.addBindValue(issue.sourceId);
    query.addBindValue(issue.solution);
    query.addBindValue(issue.impactAssessment);
    query.addBindValue(issue.relatedDocs);
    query.addBindValue(issue.progress);
    query.addBindValue(issue.labels);
    query.addBindValue(issue.remarks);
    
    return query.exec();
}

bool Frm_Malfunction::updateIssue(const MalfunctionInfo &issue)
{
    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE malfunction_main_table SET
            title = ?, description = ?, priority = ?, severity = ?, status = ?,
            assignee = ?, due_date = ?, resolved_date = ?,
            category = ?, module = ?, solution = ?,
            impact_assessment = ?, related_docs = ?, progress = ?,
            labels = ?, remarks = ?, update_time = datetime('now')
        WHERE issue_id = ?
    )");
    
    query.addBindValue(issue.title);
    query.addBindValue(issue.description);
    query.addBindValue(issue.priority);
    query.addBindValue(issue.severity);
    query.addBindValue(issue.status);
    query.addBindValue(issue.assignee);
    query.addBindValue(issue.dueDate);
    query.addBindValue(issue.resolvedDate);
    query.addBindValue(issue.category);
    query.addBindValue(issue.module);
    query.addBindValue(issue.solution);
    query.addBindValue(issue.impactAssessment);
    query.addBindValue(issue.relatedDocs);
    query.addBindValue(issue.progress);
    query.addBindValue(issue.labels);
    query.addBindValue(issue.remarks);
    query.addBindValue(issue.issueId);
    
    return query.exec();
}

bool Frm_Malfunction::deleteIssue(const QString &issueId)
{
    QSqlQuery query(db);
    query.prepare("UPDATE malfunction_main_table SET is_deleted = 1, "
                 "update_time = datetime('now') WHERE issue_id = ?");
    query.addBindValue(issueId);
    return query.exec();
}

bool Frm_Malfunction::addTimeline(const QString &issueId, const QString &action, const QString &content)
{
    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO malfunction_timeline (issue_id, action_type, content, operator, action_time)
        VALUES (?, ?, ?, ?, datetime('now'))
    )");
    query.addBindValue(issueId);
    query.addBindValue(action);
    query.addBindValue(content);
    query.addBindValue("当前用户");  // TODO: 获取实际用户
    return query.exec();
}

QString Frm_Malfunction::generateIssueId()
{
    QString prefix = "ISSUE";
    QString year = QDate::currentDate().toString("yyyy");
    
    QSqlQuery query(db);
    query.exec(QString("SELECT MAX(CAST(SUBSTR(issue_id, -4) AS INTEGER)) FROM malfunction_main_table "
                      "WHERE issue_id LIKE '%1-%2-%'").arg(prefix).arg(year));
    
    int maxNum = 0;
    if (query.next()) {
        maxNum = query.value(0).toInt();
    }
    
    return QString("%1-%2-%3").arg(prefix).arg(year).arg(maxNum + 1, 4, 10, QChar('0'));
}

MalfunctionInfo Frm_Malfunction::getIssueFromRow(int row)
{
    MalfunctionInfo issue;
    if (row < 0 || row >= issueModel->rowCount()) return issue;
    
    issue.issueId = issueModel->item(row, 1)->text();
    issue.title = issueModel->item(row, 2)->text();
    
    return issue;
}

MalfunctionInfo Frm_Malfunction::getIssueFromDatabase(const QString &issueId)
{
    MalfunctionInfo issue;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM malfunction_main_table WHERE issue_id = ?");
    query.addBindValue(issueId);
    
    if (query.exec() && query.next()) {
        issue.id = query.value("id").toInt();
        issue.issueId = query.value("issue_id").toString();
        issue.title = query.value("title").toString();
        issue.description = query.value("description").toString();
        issue.priority = query.value("priority").toString();
        issue.severity = query.value("severity").toString();
        issue.status = query.value("status").toString();
        issue.reporter = query.value("reporter").toString();
        issue.assignee = query.value("assignee").toString();
        issue.reportDate = query.value("report_date").toDate().toString("yyyy-MM-dd");
        issue.dueDate = query.value("due_date").toDate().toString("yyyy-MM-dd");
        issue.resolvedDate = query.value("resolved_date").toDate().toString("yyyy-MM-dd");
        issue.category = query.value("category").toString();
        issue.module = query.value("module").toString();
        issue.sourceType = query.value("source_type").toString();
        issue.sourceId = query.value("source_id").toString();
        issue.solution = query.value("solution").toString();
        issue.impactAssessment = query.value("impact_assessment").toString();
        issue.relatedDocs = query.value("related_docs").toString();
        issue.progress = query.value("progress").toInt();
        issue.labels = query.value("labels").toString();
        issue.remarks = query.value("remarks").toString();
    }
    
    return issue;
}

void Frm_Malfunction::showMessage(const QString &title, const QString &message, bool isError)
{
    if (isError) {
        QMessageBox::warning(this, title, message);
    } else {
        QMessageBox::information(this, title, message);
    }
}

bool Frm_Malfunction::confirmAction(const QString &title, const QString &message)
{
    return QMessageBox::question(this, title, message, 
        QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes;
}
