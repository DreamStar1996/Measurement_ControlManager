#ifndef FRM_INDEXPAGE_H
#define FRM_INDEXPAGE_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QTimer>
#include <QSqlDatabase>
#include <QTableWidget>
#include <QListWidget>
#include <QProgressBar>
#include <QScrollArea>

#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QDateTimeAxis>

QT_CHARTS_USE_NAMESPACE

class Frm_IndexPage : public QWidget
{
    Q_OBJECT

public:
    explicit Frm_IndexPage(QWidget *parent = nullptr);
    ~Frm_IndexPage();

signals:
    void navigateToProjectList();
    void navigateToNewProject();
    void navigateToBoard();
    void navigateToBoardKaiRui();
    void navigateToComposition();
    void navigateToPrinciple();
    void navigateToIndustrial();
    void navigateToIntegration();
    void navigateToCabinet();
    void navigateToStats();
    void navigateToDBQuery();
    void navigateToSettings();

private slots:
    void onProjectListClicked();
    void onNewProjectClicked();
    void onBoardClicked();
    void onBoardKaiRuiClicked();
    void onCompositionClicked();
    void onPrincipleClicked();
    void onIndustrialClicked();
    void onIntegrationClicked();
    void onCabinetClicked();
    void onStatsClicked();
    void onDBQueryClicked();
    void onSettingsClicked();
    void onRefreshClicked();
    void onExportReportClicked();
    void onRecentProjectDoubleClicked(int row, int col);
    void onAttentionItemClicked(QListWidgetItem *item);
    void updateAllData();

private:
    void initDatabase();
    void setupUI();
    
    QWidget* createStatisticsSection();
    QFrame* createStatCard(const QString &title, const QString &value, const QString &subText, const QColor &accentColor);
    QWidget* createModuleStatsSection();
    QWidget* createQuickNavSection();
    QPushButton* createNavButton(const QString &text, const QColor &bgColor);
    QWidget* createChartsSection();
    QWidget* createRecentProjectsSection();
    QWidget* createAttentionSection();
    QWidget* createQuickActionsSection();
    
    void loadProjectStatistics();
    void loadModuleStatistics();
    void loadRecentProjects();
    void loadAttentionProjects();
    
    void createStatusPieChart();
    void createTrendLineChart();
    void createSourceBarChart();
    void createModuleDistributionChart();
    
    QSqlDatabase db;
    QTimer *m_refreshTimer;
    
    int totalProjects, ongoingProjects, completedProjects, pausedProjects, overdueProjects, notStartedProjects;
    double totalBudget, totalContract, totalPayment;
    
    // 板卡资料
    int jiGuangCount, kaiRuiCount;
    // 总体组成
    int cabinetCount, industrialCount, integrationCount;
    // 工作原理
    int ipcCount, pimCount, ucbCount, upperLowerCount;
    // 软件设计
    int softwareCount;
    
    QLabel *lblTotalValue, *lblOngoingValue, *lblCompletedValue, *lblPausedValue;
    QLabel *lblOverdueValue, *lblBudgetValue, *lblContractValue, *lblPaymentValue;
    
    // 模块统计标签
    QLabel *lblJiGuangValue, *lblKaiRuiValue;
    QLabel *lblCabinetValue, *lblIndustrialValue, *lblIntegrationValue;
    QLabel *lblIpcValue, *lblPimValue, *lblUcbValue, *lblUpperLowerValue;
    QLabel *lblSoftwareValue;
    
    QChartView *statusChartView;
    QChartView *trendChartView;
    QChartView *sourceChartView;
    QChartView *moduleChartView;
    
    QTableWidget *recentProjectsTable;
    QListWidget *attentionList;
    
    QProgressBar *completionRateBar;
    QLabel *lblCompletionRate;
    QLabel *lblLastUpdate;
};

#endif
