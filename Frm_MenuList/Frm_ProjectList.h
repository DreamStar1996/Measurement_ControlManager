#ifndef FRM_PROJECTLIST_H
#define FRM_PROJECTLIST_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>
#include <QSqlDatabase>
#include <QMenu>
#include <QTimer>

namespace Ui {
class Frm_ProjectList;
}

// 项目信息结构体
struct ProjectInfo {
    int id = 0;
    QString projectId;
    QString projectName;
    QString projectCode;
    QString projectDescription;
    
    int customerId = 0;
    QString customerName;
    QString contactPerson;
    QString contactPhone;
    
    QString projectLocation;
    QString province;
    QString city;
    
    QString startDate;
    QString endDate;
    QString actualEndDate;
    
    QString status;
    int progress = 0;
    QString priority;
    
    double budget = 0;
    double actualCost = 0;
    double contractAmount = 0;
    double paymentReceived = 0;
    
    int categoryId = 0;
    QString categoryName;
    QString sourceType;
    QString sourceId;
    QString sourceName;
    
    QString projectManager;
    QString teamMembers;
    QString tags;
    QString remarks;
};

// 自定义排序过滤代理模型
class ProjectSortFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit ProjectSortFilterModel(QObject *parent = nullptr);
    
    void setStatusFilter(const QString &status);
    void setSourceFilter(const QString &source);
    void setCustomerFilter(const QString &customer);
    void setKeywordFilter(const QString &keyword);
    void clearFilters();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString m_statusFilter;
    QString m_sourceFilter;
    QString m_customerFilter;
    QString m_keywordFilter;
};

class Frm_ProjectList : public QWidget
{
    Q_OBJECT

public:
    explicit Frm_ProjectList(QWidget *parent = nullptr);
    ~Frm_ProjectList();

signals:
    void navigateToSource(const QString &sourceType, const QString &sourceId);

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onStatusFilterChanged(int index);
    void onSourceFilterChanged(int index);
    
    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onRefreshClicked();
    void onSyncDataClicked();
    
    void onExportExcelClicked();
    void onExportPDFClicked();
    void onPrintClicked();
    void onShowStatistics();
    void onShowGanttChart();
    
    void onTableDoubleClicked(const QModelIndex &index);
    void onTableRightClicked(const QPoint &pos);
    void onTableSelectionChanged();
    
    void onViewProjectDetail();
    void onViewSourceDetail();
    void onUpdateProgress();
    void onUpdateStatus();
    
    void onAutoRefreshToggled(bool checked);
    void onAutoRefresh();

private:
    void initDatabase();
    void initForm();
    void initTableView();
    void initFilters();
    void initContextMenu();
    void initConnections();
    
    void loadAllProjects();
    void loadCustomerList();
    void addProjectToModel(const ProjectInfo &project);
    void updateStatistics();
    int calculateDaysRemaining(const QString &endDate);
    void highlightOverdueProjects();
    
    void syncFromJiGuang();
    void syncFromKaiRui();
    void syncFromCabinet();
    void syncFromIndustrial();
    void syncFromIntegration();
    void syncFromUpperLower();
    
    bool insertProject(const ProjectInfo &project);
    bool updateProject(const ProjectInfo &project);
    bool deleteProject(const QString &projectId);
    QString generateProjectId();
    
    bool exportToExcel(const QString &fileName);
    bool exportToPDF(const QString &fileName);
    QString generateReportHTML();
    QString generateStatisticsHTML();
    
    void showMessage(const QString &title, const QString &message, bool isError = false);
    bool confirmAction(const QString &title, const QString &message);
    ProjectInfo getProjectFromRow(int row);
    ProjectInfo getProjectFromDatabase(const QString &projectId);
    
    Ui::Frm_ProjectList *ui;
    QSqlDatabase db;
    QStandardItemModel *projectModel;
    ProjectSortFilterModel *proxyModel;
    QMenu *contextMenu;
    QTimer *autoRefreshTimer;
    int currentRow;
};

#endif // FRM_PROJECTLIST_H
