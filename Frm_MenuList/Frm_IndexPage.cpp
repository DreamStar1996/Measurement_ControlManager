#include "Frm_IndexPage.h"
#include "App_DBBase.h"
#include <QScrollArea>
#include <QGraphicsDropShadowEffect>
#include <QSqlQuery>
#include <QSqlError>
#include <QHeaderView>
#include <QDebug>
#include <QDate>
#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>
#include <QPrinter>
#include <QTextDocument>

Frm_IndexPage::Frm_IndexPage(QWidget *parent)
    : QWidget(parent), totalProjects(0), ongoingProjects(0), completedProjects(0),
      pausedProjects(0), overdueProjects(0), notStartedProjects(0),
      totalBudget(0), totalContract(0), totalPayment(0),
      jiGuangCount(0), kaiRuiCount(0), cabinetCount(0), industrialCount(0), integrationCount(0),
      ipcCount(0), pimCount(0), ucbCount(0), upperLowerCount(0), softwareCount(0)
{
    initDatabase();
    setupUI();
    updateAllData();
    
    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &Frm_IndexPage::updateAllData);
    m_refreshTimer->start(60000);
}

Frm_IndexPage::~Frm_IndexPage()
{
    if (m_refreshTimer) {
        m_refreshTimer->stop();
        delete m_refreshTimer;
    }
}

void Frm_IndexPage::initDatabase()
{
    db = App_DBBase::getDatabase("IndexPage");
    if (!db.open()) {
        qDebug() << "首页数据库连接失败:" << db.lastError().text();
        qDebug() << "尝试的数据库路径:" << db.databaseName();
    } else {
        qDebug() << "===== 首页数据库连接成功 =====";
        qDebug() << "数据库路径:" << db.databaseName();
        
        // 检查关键表是否存在并输出记录数
        QSqlQuery query(db);
        QStringList tables = {"project_main_table", "board_jiguang_main_table", 
                              "board_kairui_main_table", "cabinet_main_table",
                              "industrial_main_table", "integration_main_table"};
        for (const QString &table : tables) {
            if (query.exec(QString("SELECT COUNT(*) FROM %1").arg(table))) {
                if (query.next()) {
                    qDebug() << QString("%1: %2 条记录").arg(table).arg(query.value(0).toInt());
                }
            } else {
                qDebug() << QString("%1: 表不存在或查询失败").arg(table);
            }
        }
        qDebug() << "==============================";
    }
}

void Frm_IndexPage::setupUI()
{
    setStyleSheet("background: #f8f9fc;");
    
    // 主布局：左侧内容 + 右侧边栏
    QHBoxLayout *rootLayout = new QHBoxLayout(this);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    
    // 左侧滚动区域
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet("QScrollArea { border: none; background: transparent; }");
    
    QWidget *container = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(container);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    
    // 1. 项目统计卡片
    mainLayout->addWidget(createStatisticsSection());
    
    // 2. 快速导航
    mainLayout->addWidget(createQuickNavSection());
    
    // 3. 图表区域
    mainLayout->addWidget(createChartsSection());
    
    // 4. 最近项目 + 需关注项目
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(20);
    bottomLayout->addWidget(createRecentProjectsSection(), 3);
    bottomLayout->addWidget(createAttentionSection(), 2);
    mainLayout->addLayout(bottomLayout);
    
    // 5. 快速操作
    mainLayout->addWidget(createQuickActionsSection());
    
    mainLayout->addStretch();
    scrollArea->setWidget(container);
    
    // 右侧边栏：模块数据统计
    QWidget *sidebar = createModuleStatsSection();
    sidebar->setFixedWidth(200);
    
    rootLayout->addWidget(scrollArea, 1);
    rootLayout->addWidget(sidebar, 0);
}

QWidget* Frm_IndexPage::createStatisticsSection()
{
    QWidget *widget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    
    QLabel *sectionTitle = new QLabel("项目概览");
    sectionTitle->setStyleSheet("font-size: 15px; font-weight: 600; color: #1f2937;");
    layout->addWidget(sectionTitle);
    
    // 第一行：项目状态统计
    QHBoxLayout *row1 = new QHBoxLayout();
    row1->setSpacing(15);
    
    QFrame *totalCard = createStatCard("总项目数", "0", "全部", QColor("#6366f1"));
    lblTotalValue = totalCard->findChild<QLabel*>("valueLabel");
    row1->addWidget(totalCard);
    
    QFrame *ongoingCard = createStatCard("进行中", "0", "执行中", QColor("#10b981"));
    lblOngoingValue = ongoingCard->findChild<QLabel*>("valueLabel");
    row1->addWidget(ongoingCard);
    
    QFrame *completedCard = createStatCard("已完成", "0", "已交付", QColor("#3b82f6"));
    lblCompletedValue = completedCard->findChild<QLabel*>("valueLabel");
    row1->addWidget(completedCard);
    
    QFrame *pausedCard = createStatCard("已暂停", "0", "待处理", QColor("#f59e0b"));
    lblPausedValue = pausedCard->findChild<QLabel*>("valueLabel");
    row1->addWidget(pausedCard);
    
    QFrame *overdueCard = createStatCard("需关注", "0", "逾期/即将", QColor("#ef4444"));
    lblOverdueValue = overdueCard->findChild<QLabel*>("valueLabel");
    row1->addWidget(overdueCard);
    
    layout->addLayout(row1);
    
    // 第二行：财务统计
    QHBoxLayout *row2 = new QHBoxLayout();
    row2->setSpacing(15);
    
    QFrame *budgetCard = createStatCard("总预算", "¥0", "万元", QColor("#8b5cf6"));
    lblBudgetValue = budgetCard->findChild<QLabel*>("valueLabel");
    row2->addWidget(budgetCard);
    
    QFrame *contractCard = createStatCard("合同总额", "¥0", "万元", QColor("#06b6d4"));
    lblContractValue = contractCard->findChild<QLabel*>("valueLabel");
    row2->addWidget(contractCard);
    
    QFrame *paymentCard = createStatCard("已收款", "¥0", "万元", QColor("#14b8a6"));
    lblPaymentValue = paymentCard->findChild<QLabel*>("valueLabel");
    row2->addWidget(paymentCard);
    
    // 完成率卡片
    QFrame *rateCard = new QFrame();
    rateCard->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    rateCard->setMinimumHeight(80);
    
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 15));
    shadow->setOffset(0, 3);
    rateCard->setGraphicsEffect(shadow);
    
    QVBoxLayout *rateLayout = new QVBoxLayout(rateCard);
    rateLayout->setContentsMargins(16, 12, 16, 12);
    rateLayout->setSpacing(6);
    
    QLabel *rateTitle = new QLabel("完成率");
    rateTitle->setStyleSheet("font-size: 12px; color: #6b7280;");
    
    lblCompletionRate = new QLabel("0%");
    lblCompletionRate->setStyleSheet("font-size: 22px; font-weight: 600; color: #10b981;");
    
    completionRateBar = new QProgressBar();
    completionRateBar->setRange(0, 100);
    completionRateBar->setValue(0);
    completionRateBar->setTextVisible(false);
    completionRateBar->setFixedHeight(4);
    completionRateBar->setStyleSheet(
        "QProgressBar { background: #e5e7eb; border-radius: 2px; }"
        "QProgressBar::chunk { background: #10b981; border-radius: 2px; }");
    
    rateLayout->addWidget(rateTitle);
    rateLayout->addWidget(lblCompletionRate);
    rateLayout->addWidget(completionRateBar);
    
    row2->addWidget(rateCard);
    
    layout->addLayout(row2);
    
    return widget;
}

QFrame* Frm_IndexPage::createStatCard(const QString &title, const QString &value, const QString &subText, const QColor &accentColor)
{
    QFrame *card = new QFrame();
    card->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    card->setMinimumHeight(80);
    card->setMinimumWidth(120);
    
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 15));
    shadow->setOffset(0, 3);
    card->setGraphicsEffect(shadow);
    
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(4);
    
    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("font-size: 12px; color: #6b7280;");
    
    QLabel *valueLabel = new QLabel(value);
    valueLabel->setObjectName("valueLabel");
    valueLabel->setStyleSheet(QString("font-size: 22px; font-weight: 600; color: %1;").arg(accentColor.name()));
    
    QLabel *subLabel = new QLabel(subText);
    subLabel->setStyleSheet("font-size: 11px; color: #9ca3af;");
    
    layout->addWidget(titleLabel);
    layout->addWidget(valueLabel);
    layout->addWidget(subLabel);
    
    return card;
}

QWidget* Frm_IndexPage::createModuleStatsSection()
{
    QFrame *sidebar = new QFrame();
    sidebar->setStyleSheet("QFrame { background: white; }");
    
    QVBoxLayout *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(12, 20, 12, 20);
    layout->setSpacing(4);
    
    // 标题
    QLabel *sectionTitle = new QLabel("模块数据");
    sectionTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: #1f2937; padding-bottom: 8px;");
    layout->addWidget(sectionTitle);
    
    // 创建侧边栏项目的Lambda
    auto createSidebarItem = [](const QString &name, const QString &count, const QColor &dotColor) -> QFrame* {
        QFrame *item = new QFrame();
        item->setStyleSheet("QFrame { background: #f9fafb; border-radius: 6px; } QFrame:hover { background: #f3f4f6; }");
        item->setMinimumHeight(36);
        item->setCursor(Qt::PointingHandCursor);
        
        QHBoxLayout *itemLayout = new QHBoxLayout(item);
        itemLayout->setContentsMargins(8, 4, 8, 4);
        
        QLabel *dot = new QLabel();
        dot->setFixedSize(6, 6);
        dot->setStyleSheet(QString("background: %1; border-radius: 3px;").arg(dotColor.name()));
        
        QLabel *nameLabel = new QLabel(name);
        nameLabel->setStyleSheet("font-size: 10px; color: #4b5563;");
        
        QLabel *countLabel = new QLabel(count);
        countLabel->setObjectName("valueLabel");
        countLabel->setStyleSheet("font-size: 12px; font-weight: 600; color: #1f2937;");
        countLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        
        itemLayout->addWidget(dot);
        itemLayout->addWidget(nameLabel, 1);
        itemLayout->addWidget(countLabel);
        
        return item;
    };
    
    // 分组标题
    auto createGroupTitle = [](const QString &title) -> QLabel* {
        QLabel *label = new QLabel(title);
        label->setStyleSheet("font-size: 9px; color: #9ca3af; padding-top: 6px; padding-bottom: 2px;");
        return label;
    };
    
    // ===== 板卡资料 =====
    layout->addWidget(createGroupTitle("板卡资料"));
    
    QFrame *jgItem = createSidebarItem("极光板卡", "0", QColor("#ef4444"));
    lblJiGuangValue = jgItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(jgItem);
    
    QFrame *krItem = createSidebarItem("凯瑞板卡", "0", QColor("#f59e0b"));
    lblKaiRuiValue = krItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(krItem);
    
    // ===== 总体组成 =====
    layout->addWidget(createGroupTitle("总体组成"));
    
    QFrame *cbItem = createSidebarItem("机柜产品", "0", QColor("#8b5cf6"));
    lblCabinetValue = cbItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(cbItem);
    
    QFrame *idItem = createSidebarItem("工控机产品", "0", QColor("#3b82f6"));
    lblIndustrialValue = idItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(idItem);
    
    QFrame *igItem = createSidebarItem("集成产品", "0", QColor("#06b6d4"));
    lblIntegrationValue = igItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(igItem);
    
    // ===== 工作原理 =====
    layout->addWidget(createGroupTitle("工作原理"));
    
    QFrame *ipcItem = createSidebarItem("工控机原理", "0", QColor("#10b981"));
    lblIpcValue = ipcItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(ipcItem);
    
    QFrame *pimItem = createSidebarItem("便携一体机", "0", QColor("#14b8a6"));
    lblPimValue = pimItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(pimItem);
    
    QFrame *ucbItem = createSidebarItem("上位机+调理箱", "0", QColor("#0ea5e9"));
    lblUcbValue = ucbItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(ucbItem);
    
    QFrame *ulItem = createSidebarItem("上下位机", "0", QColor("#6366f1"));
    lblUpperLowerValue = ulItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(ulItem);
    
    // ===== 软件设计 =====
    layout->addWidget(createGroupTitle("软件设计"));
    
    QFrame *swItem = createSidebarItem("软件数量", "0", QColor("#a855f7"));
    lblSoftwareValue = swItem->findChild<QLabel*>("valueLabel");
    layout->addWidget(swItem);
    
    layout->addSpacing(8);
    
    // 更新时间
    lblLastUpdate = new QLabel("更新: --:--:--");
    lblLastUpdate->setStyleSheet("font-size: 9px; color: #9ca3af;");
    lblLastUpdate->setAlignment(Qt::AlignCenter);
    layout->addWidget(lblLastUpdate);
    
    layout->addStretch();
    
    return sidebar;
}

QWidget* Frm_IndexPage::createQuickNavSection()
{
    QWidget *widget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);
    
    QLabel *sectionTitle = new QLabel("快速导航");
    sectionTitle->setStyleSheet("font-size: 15px; font-weight: 600; color: #1f2937;");
    layout->addWidget(sectionTitle);
    
    QGridLayout *grid = new QGridLayout();
    grid->setSpacing(10);
    
    // 使用统一柔和的配色
    QPushButton *btn1 = createNavButton("项目清单", QColor("#6366f1"));
    connect(btn1, &QPushButton::clicked, this, &Frm_IndexPage::onProjectListClicked);
    grid->addWidget(btn1, 0, 0);
    
    QPushButton *btn2 = createNavButton("极光板卡", QColor("#10b981"));
    connect(btn2, &QPushButton::clicked, this, &Frm_IndexPage::onBoardClicked);
    grid->addWidget(btn2, 0, 1);
    
    QPushButton *btn3 = createNavButton("凯瑞板卡", QColor("#14b8a6"));
    connect(btn3, &QPushButton::clicked, this, &Frm_IndexPage::onBoardKaiRuiClicked);
    grid->addWidget(btn3, 0, 2);
    
    QPushButton *btn4 = createNavButton("机柜组成", QColor("#8b5cf6"));
    connect(btn4, &QPushButton::clicked, this, &Frm_IndexPage::onCabinetClicked);
    grid->addWidget(btn4, 0, 3);
    
    QPushButton *btn5 = createNavButton("工控机组成", QColor("#3b82f6"));
    connect(btn5, &QPushButton::clicked, this, &Frm_IndexPage::onIndustrialClicked);
    grid->addWidget(btn5, 0, 4);
    
    QPushButton *btn6 = createNavButton("集成组成", QColor("#06b6d4"));
    connect(btn6, &QPushButton::clicked, this, &Frm_IndexPage::onIntegrationClicked);
    grid->addWidget(btn6, 1, 0);
    
    QPushButton *btn7 = createNavButton("上下位机原理", QColor("#64748b"));
    connect(btn7, &QPushButton::clicked, this, &Frm_IndexPage::onPrincipleClicked);
    grid->addWidget(btn7, 1, 1);
    
    QPushButton *btn8 = createNavButton("统计分析", QColor("#0ea5e9"));
    connect(btn8, &QPushButton::clicked, this, &Frm_IndexPage::onStatsClicked);
    grid->addWidget(btn8, 1, 2);
    
    QPushButton *btn9 = createNavButton("数据库查询", QColor("#a855f7"));
    connect(btn9, &QPushButton::clicked, this, &Frm_IndexPage::onDBQueryClicked);
    grid->addWidget(btn9, 1, 3);
    
    QPushButton *btn10 = createNavButton("系统设置", QColor("#78716c"));
    connect(btn10, &QPushButton::clicked, this, &Frm_IndexPage::onSettingsClicked);
    grid->addWidget(btn10, 1, 4);
    
    layout->addLayout(grid);
    
    return widget;
}

QPushButton* Frm_IndexPage::createNavButton(const QString &text, const QColor &bgColor)
{
    QPushButton *btn = new QPushButton(text);
    btn->setMinimumHeight(42);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(QString(
        "QPushButton { background: %1; color: white; border: none; border-radius: 8px; "
        "font-size: 12px; font-weight: 500; }"
        "QPushButton:hover { background: %2; }"
        "QPushButton:pressed { background: %3; }")
        .arg(bgColor.name())
        .arg(bgColor.lighter(112).name())
        .arg(bgColor.darker(110).name()));
    return btn;
}

QWidget* Frm_IndexPage::createChartsSection()
{
    QWidget *widget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(15);
    
    QLabel *sectionTitle = new QLabel("数据图表");
    sectionTitle->setStyleSheet("font-size: 15px; font-weight: 600; color: #1f2937;");
    layout->addWidget(sectionTitle);
    
    QHBoxLayout *chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(15);
    
    // 状态分布饼图
    QFrame *pieFrame = new QFrame();
    pieFrame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    pieFrame->setMinimumHeight(260);
    
    QGraphicsDropShadowEffect *shadow1 = new QGraphicsDropShadowEffect();
    shadow1->setBlurRadius(15);
    shadow1->setColor(QColor(0, 0, 0, 12));
    shadow1->setOffset(0, 3);
    pieFrame->setGraphicsEffect(shadow1);
    
    QVBoxLayout *pieLayout = new QVBoxLayout(pieFrame);
    pieLayout->setContentsMargins(16, 14, 16, 14);
    
    QLabel *pieTitle = new QLabel("项目状态分布");
    pieTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: #1f2937;");
    pieLayout->addWidget(pieTitle);
    
    statusChartView = new QChartView();
    statusChartView->setRenderHint(QPainter::Antialiasing);
    statusChartView->setStyleSheet("background: transparent;");
    pieLayout->addWidget(statusChartView);
    
    chartsRow->addWidget(pieFrame);
    
    // 趋势折线图
    QFrame *lineFrame = new QFrame();
    lineFrame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    lineFrame->setMinimumHeight(260);
    
    QGraphicsDropShadowEffect *shadow2 = new QGraphicsDropShadowEffect();
    shadow2->setBlurRadius(15);
    shadow2->setColor(QColor(0, 0, 0, 12));
    shadow2->setOffset(0, 3);
    lineFrame->setGraphicsEffect(shadow2);
    
    QVBoxLayout *lineLayout = new QVBoxLayout(lineFrame);
    lineLayout->setContentsMargins(16, 14, 16, 14);
    
    QLabel *lineTitle = new QLabel("项目数量趋势（近6月）");
    lineTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: #1f2937;");
    lineLayout->addWidget(lineTitle);
    
    trendChartView = new QChartView();
    trendChartView->setRenderHint(QPainter::Antialiasing);
    trendChartView->setStyleSheet("background: transparent;");
    lineLayout->addWidget(trendChartView);
    
    chartsRow->addWidget(lineFrame);
    
    layout->addLayout(chartsRow);
    
    // 第二行图表
    QHBoxLayout *chartsRow2 = new QHBoxLayout();
    chartsRow2->setSpacing(15);
    
    // 来源分布柱状图
    QFrame *barFrame = new QFrame();
    barFrame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    barFrame->setMinimumHeight(260);
    
    QGraphicsDropShadowEffect *shadow3 = new QGraphicsDropShadowEffect();
    shadow3->setBlurRadius(15);
    shadow3->setColor(QColor(0, 0, 0, 12));
    shadow3->setOffset(0, 3);
    barFrame->setGraphicsEffect(shadow3);
    
    QVBoxLayout *barLayout = new QVBoxLayout(barFrame);
    barLayout->setContentsMargins(16, 14, 16, 14);
    
    QLabel *barTitle = new QLabel("项目来源分布");
    barTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: #1f2937;");
    barLayout->addWidget(barTitle);
    
    sourceChartView = new QChartView();
    sourceChartView->setRenderHint(QPainter::Antialiasing);
    sourceChartView->setStyleSheet("background: transparent;");
    barLayout->addWidget(sourceChartView);
    
    chartsRow2->addWidget(barFrame);
    
    // 分类饼图 -> 改为模块数据分布饼图
    QFrame *catFrame = new QFrame();
    catFrame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    catFrame->setMinimumHeight(260);
    
    QGraphicsDropShadowEffect *shadow4 = new QGraphicsDropShadowEffect();
    shadow4->setBlurRadius(15);
    shadow4->setColor(QColor(0, 0, 0, 12));
    shadow4->setOffset(0, 3);
    catFrame->setGraphicsEffect(shadow4);
    
    QVBoxLayout *catLayout = new QVBoxLayout(catFrame);
    catLayout->setContentsMargins(16, 14, 16, 14);
    
    QLabel *catTitle = new QLabel("模块数据分布");
    catTitle->setStyleSheet("font-size: 13px; font-weight: 600; color: #1f2937;");
    catLayout->addWidget(catTitle);
    
    moduleChartView = new QChartView();
    moduleChartView->setRenderHint(QPainter::Antialiasing);
    moduleChartView->setStyleSheet("background: transparent;");
    catLayout->addWidget(moduleChartView);
    
    chartsRow2->addWidget(catFrame);
    
    layout->addLayout(chartsRow2);
    
    return widget;
}

QWidget* Frm_IndexPage::createRecentProjectsSection()
{
    QFrame *frame = new QFrame();
    frame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    frame->setMinimumHeight(280);
    
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 12));
    shadow->setOffset(0, 3);
    frame->setGraphicsEffect(shadow);
    
    QVBoxLayout *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 14, 18, 14);
    
    QLabel *title = new QLabel("最近项目");
    title->setStyleSheet("font-size: 14px; font-weight: 600; color: #1f2937;");
    layout->addWidget(title);
    
    recentProjectsTable = new QTableWidget(10, 7);
    recentProjectsTable->setHorizontalHeaderLabels({"项目名称", "客户", "开始日期", "结束日期", "预算(万)", "进度", "状态"});
    recentProjectsTable->horizontalHeader()->setStretchLastSection(true);
    recentProjectsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    recentProjectsTable->verticalHeader()->hide();
    recentProjectsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    recentProjectsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    recentProjectsTable->setAlternatingRowColors(true);
    recentProjectsTable->setStyleSheet(
        "QTableWidget { border: none; gridline-color: #f3f4f6; font-size: 11px; }"
        "QTableWidget::item { padding: 6px; color: #374151; }"
        "QTableWidget::item:selected { background: #eff6ff; color: #1d4ed8; }"
        "QHeaderView::section { background: #f9fafb; padding: 8px; font-weight: 600; color: #4b5563; border: none; border-bottom: 1px solid #e5e7eb; }");
    
    connect(recentProjectsTable, &QTableWidget::cellDoubleClicked, this, &Frm_IndexPage::onRecentProjectDoubleClicked);
    
    layout->addWidget(recentProjectsTable);
    
    return frame;
}

QWidget* Frm_IndexPage::createAttentionSection()
{
    QFrame *frame = new QFrame();
    frame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    frame->setMinimumHeight(280);
    
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 12));
    shadow->setOffset(0, 3);
    frame->setGraphicsEffect(shadow);
    
    QVBoxLayout *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(18, 14, 18, 14);
    
    QLabel *title = new QLabel("需关注项目");
    title->setStyleSheet("font-size: 14px; font-weight: 600; color: #dc2626;");
    layout->addWidget(title);
    
    attentionList = new QListWidget();
    attentionList->setStyleSheet(
        "QListWidget { border: none; font-size: 12px; }"
        "QListWidget::item { padding: 10px; border-bottom: 1px solid #f3f4f6; color: #374151; }"
        "QListWidget::item:hover { background: #fef2f2; }"
        "QListWidget::item:selected { background: #fee2e2; color: #dc2626; }");
    
    connect(attentionList, &QListWidget::itemClicked, this, &Frm_IndexPage::onAttentionItemClicked);
    
    layout->addWidget(attentionList);
    
    return frame;
}

QWidget* Frm_IndexPage::createQuickActionsSection()
{
    QFrame *frame = new QFrame();
    frame->setStyleSheet("QFrame { background: white; border-radius: 10px; }");
    
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
    shadow->setBlurRadius(15);
    shadow->setColor(QColor(0, 0, 0, 12));
    shadow->setOffset(0, 3);
    frame->setGraphicsEffect(shadow);
    
    QHBoxLayout *layout = new QHBoxLayout(frame);
    layout->setContentsMargins(18, 10, 18, 10);
    layout->setSpacing(10);
    
    QPushButton *btnNewProject = new QPushButton("新建项目");
    btnNewProject->setStyleSheet("QPushButton { background: #6366f1; color: white; border: none; border-radius: 6px; padding: 8px 18px; font-size: 12px; } QPushButton:hover { background: #4f46e5; }");
    connect(btnNewProject, &QPushButton::clicked, this, &Frm_IndexPage::onNewProjectClicked);
    layout->addWidget(btnNewProject);
    
    QPushButton *btnExport = new QPushButton("导出报表");
    btnExport->setStyleSheet("QPushButton { background: #10b981; color: white; border: none; border-radius: 6px; padding: 8px 18px; font-size: 12px; } QPushButton:hover { background: #059669; }");
    connect(btnExport, &QPushButton::clicked, this, &Frm_IndexPage::onExportReportClicked);
    layout->addWidget(btnExport);
    
    QPushButton *btnSync = new QPushButton("刷新数据");
    btnSync->setStyleSheet("QPushButton { background: #8b5cf6; color: white; border: none; border-radius: 6px; padding: 8px 18px; font-size: 12px; } QPushButton:hover { background: #7c3aed; }");
    connect(btnSync, &QPushButton::clicked, this, &Frm_IndexPage::onRefreshClicked);
    layout->addWidget(btnSync);
    
    QPushButton *btnBackup = new QPushButton("数据备份");
    btnBackup->setStyleSheet("QPushButton { background: #64748b; color: white; border: none; border-radius: 6px; padding: 8px 18px; font-size: 12px; } QPushButton:hover { background: #475569; }");
    layout->addWidget(btnBackup);
    
    layout->addStretch();
    
    return frame;
}

void Frm_IndexPage::loadProjectStatistics()
{
    if (!db.isOpen()) {
        qDebug() << "loadProjectStatistics: 数据库未连接";
        return;
    }
    
    totalProjects = ongoingProjects = completedProjects = pausedProjects = overdueProjects = notStartedProjects = 0;
    totalBudget = totalContract = totalPayment = 0;
    
    QSqlQuery query(db);
    
    // 按状态统计
    QString sql = "SELECT status, COUNT(*) FROM project_main_table GROUP BY status";
    if (query.exec(sql)) {
        while (query.next()) {
            QString status = query.value(0).toString();
            int cnt = query.value(1).toInt();
            totalProjects += cnt;
            qDebug() << "项目状态:" << status << "数量:" << cnt;
            
            if (status == "进行中") ongoingProjects = cnt;
            else if (status == "已完成") completedProjects = cnt;
            else if (status == "已暂停") pausedProjects = cnt;
            else if (status == "已逾期") overdueProjects = cnt;
            else if (status == "未开始") notStartedProjects = cnt;
        }
    } else {
        qDebug() << "项目统计查询失败:" << query.lastError().text();
    }
    
    qDebug() << "项目统计结果: 总数=" << totalProjects << "进行中=" << ongoingProjects;
    
    // 即将到期项目
    query.exec("SELECT COUNT(*) FROM project_main_table WHERE status='进行中' AND date(end_date) BETWEEN date('now') AND date('now', '+7 days')");
    if (query.next()) overdueProjects += query.value(0).toInt();
    
    // 财务统计
    query.exec("SELECT SUM(budget), SUM(contract_amount), SUM(payment_received) FROM project_main_table");
    if (query.next()) {
        totalBudget = query.value(0).toDouble() / 10000;
        totalContract = query.value(1).toDouble() / 10000;
        totalPayment = query.value(2).toDouble() / 10000;
    }
    
    // 更新UI
    if (lblTotalValue) lblTotalValue->setText(QString::number(totalProjects));
    if (lblOngoingValue) lblOngoingValue->setText(QString::number(ongoingProjects));
    if (lblCompletedValue) lblCompletedValue->setText(QString::number(completedProjects));
    if (lblPausedValue) lblPausedValue->setText(QString::number(pausedProjects));
    if (lblOverdueValue) lblOverdueValue->setText(QString::number(overdueProjects));
    if (lblBudgetValue) lblBudgetValue->setText(QString("¥%1").arg(totalBudget, 0, 'f', 1));
    if (lblContractValue) lblContractValue->setText(QString("¥%1").arg(totalContract, 0, 'f', 1));
    if (lblPaymentValue) lblPaymentValue->setText(QString("¥%1").arg(totalPayment, 0, 'f', 1));
    
    // 完成率
    int rate = totalProjects > 0 ? (completedProjects * 100 / totalProjects) : 0;
    if (lblCompletionRate) lblCompletionRate->setText(QString("%1%").arg(rate));
    if (completionRateBar) completionRateBar->setValue(rate);
}

void Frm_IndexPage::loadModuleStatistics()
{
    if (!db.isOpen()) {
        qDebug() << "loadModuleStatistics: 数据库未连接";
        return;
    }
    
    QSqlQuery query(db);
    
    // ===== 板卡资料 =====
    if (query.exec("SELECT COUNT(*) FROM board_jiguang_main_table WHERE status=1")) {
        jiGuangCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        jiGuangCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM board_kairui_main_table WHERE status=1")) {
        kaiRuiCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        kaiRuiCount = 0;
    }
    
    // ===== 总体组成 =====
    if (query.exec("SELECT COUNT(*) FROM cabinet_main_table WHERE status=1")) {
        cabinetCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        cabinetCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM industrial_main_table WHERE status=1")) {
        industrialCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        industrialCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM integration_main_table WHERE status=1")) {
        integrationCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        integrationCount = 0;
    }
    
    // ===== 工作原理 =====
    if (query.exec("SELECT COUNT(*) FROM ipc_main_table WHERE status=1")) {
        ipcCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        ipcCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM pim_main_table WHERE status=1")) {
        pimCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        pimCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM ucb_main_table WHERE status=1")) {
        ucbCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        ucbCount = 0;
    }
    
    if (query.exec("SELECT COUNT(*) FROM upperlower_main_table WHERE status=1")) {
        upperLowerCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        upperLowerCount = 0;
    }
    
    // ===== 软件设计 =====
    if (query.exec("SELECT COUNT(*) FROM software_main_table WHERE status=1")) {
        softwareCount = query.next() ? query.value(0).toInt() : 0;
    } else {
        softwareCount = 0;
    }
    
    qDebug() << "模块统计: 极光=" << jiGuangCount << "凯瑞=" << kaiRuiCount 
             << "机柜=" << cabinetCount << "工控机=" << industrialCount
             << "集成=" << integrationCount << "IPC=" << ipcCount
             << "PIM=" << pimCount << "UCB=" << ucbCount
             << "上下位机=" << upperLowerCount << "软件=" << softwareCount;
    
    // 更新侧边栏UI
    if (lblJiGuangValue) lblJiGuangValue->setText(QString::number(jiGuangCount));
    if (lblKaiRuiValue) lblKaiRuiValue->setText(QString::number(kaiRuiCount));
    if (lblCabinetValue) lblCabinetValue->setText(QString::number(cabinetCount));
    if (lblIndustrialValue) lblIndustrialValue->setText(QString::number(industrialCount));
    if (lblIntegrationValue) lblIntegrationValue->setText(QString::number(integrationCount));
    if (lblIpcValue) lblIpcValue->setText(QString::number(ipcCount));
    if (lblPimValue) lblPimValue->setText(QString::number(pimCount));
    if (lblUcbValue) lblUcbValue->setText(QString::number(ucbCount));
    if (lblUpperLowerValue) lblUpperLowerValue->setText(QString::number(upperLowerCount));
    if (lblSoftwareValue) lblSoftwareValue->setText(QString::number(softwareCount));
}

void Frm_IndexPage::loadRecentProjects()
{
    if (!db.isOpen() || !recentProjectsTable) return;
    
    recentProjectsTable->clearContents();
    
    QSqlQuery query(db);
    query.exec("SELECT project_name, customer_name, start_date, end_date, budget, progress, status "
               "FROM project_main_table ORDER BY start_date DESC LIMIT 10");
    
    int row = 0;
    while (query.next() && row < 10) {
        recentProjectsTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        recentProjectsTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        recentProjectsTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toDate().toString("yyyy-MM-dd")));
        recentProjectsTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toDate().toString("yyyy-MM-dd")));
        recentProjectsTable->setItem(row, 4, new QTableWidgetItem(QString::number(query.value(4).toDouble() / 10000, 'f', 1)));
        recentProjectsTable->setItem(row, 5, new QTableWidgetItem(QString("%1%").arg(query.value(5).toInt())));
        
        QString status = query.value(6).toString();
        QTableWidgetItem *statusItem = new QTableWidgetItem(status);
        if (status == "进行中") statusItem->setForeground(QColor("#27ae60"));
        else if (status == "已完成") statusItem->setForeground(QColor("#3498db"));
        else if (status == "已暂停") statusItem->setForeground(QColor("#f39c12"));
        else if (status == "已逾期") statusItem->setForeground(QColor("#e74c3c"));
        statusItem->setTextAlignment(Qt::AlignCenter);
        recentProjectsTable->setItem(row, 6, statusItem);
        
        row++;
    }
}

void Frm_IndexPage::loadAttentionProjects()
{
    if (!db.isOpen() || !attentionList) return;
    
    attentionList->clear();
    
    QSqlQuery query(db);
    
    // 已逾期
    query.exec("SELECT project_name, end_date FROM project_main_table WHERE status != '已完成' AND date(end_date) < date('now')");
    while (query.next()) {
        QListWidgetItem *item = new QListWidgetItem(
            QString("🔴 【逾期】%1 - 已逾期 %2 天")
            .arg(query.value(0).toString())
            .arg(QDate::fromString(query.value(1).toString(), "yyyy-MM-dd").daysTo(QDate::currentDate())));
        item->setForeground(QColor("#dc2626"));
        attentionList->addItem(item);
    }
    
    // 即将到期
    query.exec("SELECT project_name, end_date FROM project_main_table WHERE status='进行中' AND date(end_date) BETWEEN date('now') AND date('now', '+7 days')");
    while (query.next()) {
        int days = QDate::currentDate().daysTo(QDate::fromString(query.value(1).toString(), "yyyy-MM-dd"));
        QListWidgetItem *item = new QListWidgetItem(
            QString("🟡 【即将到期】%1 - 剩余 %2 天")
            .arg(query.value(0).toString())
            .arg(days));
        item->setForeground(QColor("#d97706"));
        attentionList->addItem(item);
    }
    
    // 进度滞后
    query.exec("SELECT project_name, progress, start_date, end_date FROM project_main_table WHERE status='进行中'");
    while (query.next()) {
        QDate start = query.value(2).toDate();
        QDate end = query.value(3).toDate();
        int progress = query.value(1).toInt();
        int totalDays = start.daysTo(end);
        int elapsedDays = start.daysTo(QDate::currentDate());
        int expectedProgress = totalDays > 0 ? (elapsedDays * 100 / totalDays) : 0;
        
        if (progress < expectedProgress - 15 && expectedProgress <= 100) {
            QListWidgetItem *item = new QListWidgetItem(
                QString("🟠 【进度滞后】%1 - 当前%2%/预期%3%")
                .arg(query.value(0).toString())
                .arg(progress)
                .arg(expectedProgress));
            item->setForeground(QColor("#ea580c"));
            attentionList->addItem(item);
        }
    }
    
    if (attentionList->count() == 0) {
        QListWidgetItem *item = new QListWidgetItem("✅ 暂无需关注的项目");
        item->setForeground(QColor("#10b981"));
        attentionList->addItem(item);
    }
}

void Frm_IndexPage::createStatusPieChart()
{
    if (!statusChartView) return;
    
    QPieSeries *series = new QPieSeries();
    if (ongoingProjects > 0) series->append("进行中", ongoingProjects)->setBrush(QColor("#10b981"));
    if (completedProjects > 0) series->append("已完成", completedProjects)->setBrush(QColor("#3b82f6"));
    if (pausedProjects > 0) series->append("已暂停", pausedProjects)->setBrush(QColor("#f59e0b"));
    if (overdueProjects > 0) series->append("需关注", overdueProjects)->setBrush(QColor("#ef4444"));
    if (notStartedProjects > 0) series->append("未开始", notStartedProjects)->setBrush(QColor("#9ca3af"));
    
    series->setLabelsVisible(true);
    series->setLabelsPosition(QPieSlice::LabelOutside);
    
    for (auto slice : series->slices()) {
        slice->setLabel(QString("%1: %2").arg(slice->label()).arg(slice->value()));
    }
    
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setBackgroundVisible(false);
    
    statusChartView->setChart(chart);
}

void Frm_IndexPage::createTrendLineChart()
{
    if (!trendChartView || !db.isOpen()) return;
    
    QLineSeries *series = new QLineSeries();
    series->setName("项目数量");
    series->setColor(QColor("#6366f1"));
    QPen pen = series->pen();
    pen.setWidth(2);
    series->setPen(pen);
    
    QSqlQuery query(db);
    QDate today = QDate::currentDate();
    QStringList monthLabels;
    int maxCount = 0;
    
    // 从5个月前到当前月，X轴0-5
    for (int i = 0; i <= 5; ++i) {
        QDate monthDate = today.addMonths(i - 5);
        QDate monthStart(monthDate.year(), monthDate.month(), 1);
        QDate monthEnd = monthStart.addMonths(1).addDays(-1);
        
        // 统计该月新增的项目数
        query.prepare("SELECT COUNT(*) FROM project_main_table WHERE strftime('%Y-%m', start_date) = ?");
        query.addBindValue(monthStart.toString("yyyy-MM"));
        query.exec();
        
        int count = query.next() ? query.value(0).toInt() : 0;
        series->append(i, count);
        monthLabels << monthStart.toString("M月");
        if (count > maxCount) maxCount = count;
    }
    
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->hide();
    chart->setMargins(QMargins(5, 5, 5, 5));
    chart->setBackgroundVisible(false);
    
    // X轴：月份
    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(monthLabels);
    axisX->setLabelsFont(QFont("Microsoft YaHei", 8));
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);
    
    // Y轴：数量
    QValueAxis *axisY = new QValueAxis();
    axisY->setRange(0, qMax(maxCount + 2, 5));
    axisY->setLabelFormat("%d");
    axisY->setTickCount(5);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
    
    trendChartView->setChart(chart);
}

void Frm_IndexPage::createSourceBarChart()
{
    if (!sourceChartView || !db.isOpen()) return;
    
    QBarSet *set = new QBarSet("项目数量");
    QStringList categories;
    
    QSqlQuery query(db);
    query.exec("SELECT source_type, COUNT(*) as cnt FROM project_main_table WHERE source_type IS NOT NULL AND source_type != '' GROUP BY source_type ORDER BY cnt DESC LIMIT 6");
    
    while (query.next()) {
        categories << query.value(0).toString();
        *set << query.value(1).toInt();
    }
    
    if (categories.isEmpty()) {
        categories << "本地项目";
        *set << totalProjects;
    }
    
    QBarSeries *series = new QBarSeries();
    series->append(set);
    
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->hide();
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setBackgroundVisible(false);
    
    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);
    
    QValueAxis *axisY = new QValueAxis();
    axisY->setLabelFormat("%d");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
    
    sourceChartView->setChart(chart);
}

void Frm_IndexPage::createModuleDistributionChart()
{
    if (!moduleChartView) return;
    
    QPieSeries *series = new QPieSeries();
    
    // 添加所有模块数据
    if (jiGuangCount > 0) {
        QPieSlice *slice = series->append("极光板卡", jiGuangCount);
        slice->setBrush(QColor("#ef4444"));
    }
    if (kaiRuiCount > 0) {
        QPieSlice *slice = series->append("凯瑞板卡", kaiRuiCount);
        slice->setBrush(QColor("#f59e0b"));
    }
    if (cabinetCount > 0) {
        QPieSlice *slice = series->append("机柜", cabinetCount);
        slice->setBrush(QColor("#8b5cf6"));
    }
    if (industrialCount > 0) {
        QPieSlice *slice = series->append("工控机", industrialCount);
        slice->setBrush(QColor("#3b82f6"));
    }
    if (integrationCount > 0) {
        QPieSlice *slice = series->append("集成", integrationCount);
        slice->setBrush(QColor("#06b6d4"));
    }
    if (ipcCount > 0) {
        QPieSlice *slice = series->append("工控机原理", ipcCount);
        slice->setBrush(QColor("#10b981"));
    }
    if (pimCount > 0) {
        QPieSlice *slice = series->append("便携一体机", pimCount);
        slice->setBrush(QColor("#14b8a6"));
    }
    if (ucbCount > 0) {
        QPieSlice *slice = series->append("上位机+调理箱", ucbCount);
        slice->setBrush(QColor("#0ea5e9"));
    }
    if (upperLowerCount > 0) {
        QPieSlice *slice = series->append("上下位机", upperLowerCount);
        slice->setBrush(QColor("#6366f1"));
    }
    if (softwareCount > 0) {
        QPieSlice *slice = series->append("软件", softwareCount);
        slice->setBrush(QColor("#a855f7"));
    }
    
    if (series->count() == 0) {
        series->append("暂无数据", 1)->setBrush(QColor("#e5e7eb"));
    }
    
    series->setLabelsVisible(true);
    series->setLabelsPosition(QPieSlice::LabelOutside);
    
    for (auto slice : series->slices()) {
        slice->setLabel(QString("%1: %2").arg(slice->label()).arg(int(slice->value())));
    }
    
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setAlignment(Qt::AlignRight);
    chart->legend()->setFont(QFont("Microsoft YaHei", 8));
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setBackgroundVisible(false);
    
    QChart *oldChart = moduleChartView->chart();
    moduleChartView->setChart(chart);
    if (oldChart) oldChart->deleteLater();
}

void Frm_IndexPage::updateAllData()
{
    qDebug() << "========== 开始更新首页数据 ==========";
    qDebug() << "数据库状态:" << (db.isOpen() ? "已连接" : "未连接");
    
    loadProjectStatistics();
    loadModuleStatistics();
    loadRecentProjects();
    loadAttentionProjects();
    
    createStatusPieChart();
    createTrendLineChart();
    createSourceBarChart();
    createModuleDistributionChart();
    
    if (lblLastUpdate) {
        lblLastUpdate->setText(QString("最后更新: %1").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
    }
    
    qDebug() << "========== 首页数据更新完成 ==========";
}

void Frm_IndexPage::onRefreshClicked()
{
    updateAllData();
    QMessageBox::information(this, "刷新", "数据已刷新");
}

void Frm_IndexPage::onExportReportClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出报表", 
        QString("首页报表_%1.pdf").arg(QDate::currentDate().toString("yyyyMMdd")), "PDF (*.pdf)");
    if (fileName.isEmpty()) return;
    
    QPrinter printer;
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize(QPageSize::A4));
    
    QTextDocument doc;
    QString html = QString(
        "<h1 style='text-align:center;color:#667eea;'>测控系统管理平台 - 数据报表</h1>"
        "<p style='text-align:center;'>生成时间: %1</p><hr>"
        "<h2>项目概览</h2>"
        "<table border='1' cellpadding='8' style='border-collapse:collapse;width:100%;'>"
        "<tr><td>总项目数</td><td>%2</td><td>进行中</td><td>%3</td></tr>"
        "<tr><td>已完成</td><td>%4</td><td>已暂停</td><td>%5</td></tr>"
        "<tr><td>需关注</td><td>%6</td><td>完成率</td><td>%7%</td></tr>"
        "</table>"
        "<h2>财务统计</h2>"
        "<table border='1' cellpadding='8' style='border-collapse:collapse;width:100%;'>"
        "<tr><td>总预算</td><td>¥%8万</td><td>合同总额</td><td>¥%9万</td></tr>"
        "<tr><td>已收款</td><td>¥%10万</td><td></td><td></td></tr>"
        "</table>"
        "<h2>模块数据</h2>"
        "<table border='1' cellpadding='8' style='border-collapse:collapse;width:100%;'>"
        "<tr><td>极光板卡</td><td>%11条</td><td>凯瑞板卡</td><td>%12条</td></tr>"
        "<tr><td>机柜产品</td><td>%13条</td><td>工控机产品</td><td>%14条</td></tr>"
        "<tr><td>集成产品</td><td>%15条</td><td>上下位机原理</td><td>%16条</td></tr>"
        "</table>")
        .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"))
        .arg(totalProjects).arg(ongoingProjects).arg(completedProjects).arg(pausedProjects)
        .arg(overdueProjects).arg(totalProjects > 0 ? completedProjects * 100 / totalProjects : 0)
        .arg(totalBudget, 0, 'f', 1).arg(totalContract, 0, 'f', 1).arg(totalPayment, 0, 'f', 1)
        .arg(jiGuangCount).arg(kaiRuiCount).arg(cabinetCount).arg(industrialCount).arg(integrationCount).arg(upperLowerCount);
    
    doc.setHtml(html);
    doc.print(&printer);
    
    QMessageBox::information(this, "导出成功", "报表已导出到:\n" + fileName);
}

void Frm_IndexPage::onRecentProjectDoubleClicked(int row, int col)
{
    Q_UNUSED(row); Q_UNUSED(col);
    emit navigateToProjectList();
}

void Frm_IndexPage::onAttentionItemClicked(QListWidgetItem *item)
{
    Q_UNUSED(item);
    emit navigateToProjectList();
}

void Frm_IndexPage::onProjectListClicked() { emit navigateToProjectList(); }
void Frm_IndexPage::onNewProjectClicked() { emit navigateToNewProject(); }
void Frm_IndexPage::onBoardClicked() { emit navigateToBoard(); }
void Frm_IndexPage::onBoardKaiRuiClicked() { emit navigateToBoardKaiRui(); }
void Frm_IndexPage::onCompositionClicked() { emit navigateToComposition(); }
void Frm_IndexPage::onPrincipleClicked() { emit navigateToPrinciple(); }
void Frm_IndexPage::onIndustrialClicked() { emit navigateToIndustrial(); }
void Frm_IndexPage::onIntegrationClicked() { emit navigateToIntegration(); }
void Frm_IndexPage::onCabinetClicked() { emit navigateToCabinet(); }
void Frm_IndexPage::onStatsClicked() { emit navigateToStats(); }
void Frm_IndexPage::onDBQueryClicked() { emit navigateToDBQuery(); }
void Frm_IndexPage::onSettingsClicked() { emit navigateToSettings(); }
