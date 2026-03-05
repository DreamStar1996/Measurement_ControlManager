#ifndef FRM_MALFUNCTION_H
#define FRM_MALFUNCTION_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>
#include <QSqlDatabase>
#include <QMenu>
#include <QTimer>

namespace Ui {
class Frm_Malfunction;
}

// 故障/问题信息结构体
struct MalfunctionInfo {
    int id = 0;
    QString issueId;              // 问题ID (如 ISSUE-2024-0001)
    QString title;                // 问题标题
    QString description;          // 问题描述
    
    QString priority;             // 优先级：紧急/高/普通/低
    QString severity;             // 严重程度：致命/严重/一般/轻微
    QString status;               // 状态：待处理/处理中/待验证/已解决/已关闭/已拒绝
    
    QString reporter;             // 报告人
    QString assignee;             // 责任人/指派人
    QString reportDate;           // 报告日期
    QString dueDate;              // 预期解决日期
    QString resolvedDate;         // 实际解决日期
    
    QString category;             // 问题分类：Bug/需求/优化/咨询
    QString module;               // 所属模块
    QString sourceType;           // 来源类型
    QString sourceId;             // 来源ID
    
    QString solution;             // 解决方案
    QString impactAssessment;     // 影响评估
    QString relatedDocs;          // 相关文档
    
    int progress = 0;             // 处理进度
    QString labels;               // 标签
    QString remarks;              // 备注
    
    QString createTime;           // 创建时间
    QString updateTime;           // 更新时间
};

// 自定义排序过滤代理模型
class MalfunctionSortFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit MalfunctionSortFilterModel(QObject *parent = nullptr);
    
    void setStatusFilter(const QString &status);
    void setPriorityFilter(const QString &priority);
    void setAssigneeFilter(const QString &assignee);
    void setCategoryFilter(const QString &category);
    void setKeywordFilter(const QString &keyword);
    void clearFilters();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString m_statusFilter;
    QString m_priorityFilter;
    QString m_assigneeFilter;
    QString m_categoryFilter;
    QString m_keywordFilter;
};

class Frm_Malfunction : public QWidget
{
    Q_OBJECT

public:
    explicit Frm_Malfunction(QWidget *parent = nullptr);
    ~Frm_Malfunction();

signals:
    void navigateToSource(const QString &sourceType, const QString &sourceId);

private slots:
    // 搜索筛选
    void onSearchClicked();
    void onResetClicked();
    void onStatusFilterChanged(int index);
    void onPriorityFilterChanged(int index);
    void onCategoryFilterChanged(int index);
    
    // CRUD操作
    void onAddIssueClicked();
    void onEditIssueClicked();
    void onDeleteIssueClicked();
    void onRefreshClicked();
    void onBatchAssignClicked();
    void onBatchCloseClicked();
    
    // 导出功能
    void onExportExcelClicked();
    void onExportPDFClicked();
    void onPrintClicked();
    void onShowStatistics();
    
    // 表格操作
    void onTableDoubleClicked(const QModelIndex &index);
    void onTableRightClicked(const QPoint &pos);
    void onTableSelectionChanged();
    
    // 右键菜单操作
    void onViewIssueDetail();
    void onUpdateProgress();
    void onUpdateStatus();
    void onAssignTo();
    void onAddComment();
    void onViewTimeline();
    
    // 定时刷新
    void onAutoRefreshToggled(bool checked);
    void onAutoRefresh();

private:
    void initDatabase();
    void initForm();
    void initTableView();
    void initFilters();
    void initContextMenu();
    void initConnections();
    
    void loadAllIssues();
    void loadAssigneeList();
    void loadModuleList();
    void addIssueToModel(const MalfunctionInfo &issue);
    void updateStatistics();
    int calculateDaysOverdue(const QString &dueDate);
    void highlightOverdueIssues();
    
    bool insertIssue(const MalfunctionInfo &issue);
    bool updateIssue(const MalfunctionInfo &issue);
    bool deleteIssue(const QString &issueId);
    bool addTimeline(const QString &issueId, const QString &action, const QString &content);
    QString generateIssueId();
    
    bool exportToExcel(const QString &fileName);
    bool exportToPDF(const QString &fileName);
    QString generateReportHTML();
    QString generateStatisticsHTML();
    
    void showMessage(const QString &title, const QString &message, bool isError = false);
    bool confirmAction(const QString &title, const QString &message);
    MalfunctionInfo getIssueFromRow(int row);
    MalfunctionInfo getIssueFromDatabase(const QString &issueId);
    
    Ui::Frm_Malfunction *ui;
    QSqlDatabase db;
    QStandardItemModel *issueModel;
    MalfunctionSortFilterModel *proxyModel;
    QMenu *contextMenu;
    QTimer *autoRefreshTimer;
    int currentRow;
};

#endif // FRM_MALFUNCTION_H
