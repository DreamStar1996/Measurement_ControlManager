#include "Frm_Index.h"
#include "ui_Frm_Index.h"
#include "Frm_MenuBar.h"
#include "qthelper.h"
#include "quihelper.h"

//主页
#include "Frm_IndexPage.h"
#include "Frm_ProjectList.h"
#include "Frm_Malfunction.h"

//总体组成
#include "Composition_Cabinet.h"
#include "Composition_Industrial.h"
#include "Composition_Integration.h"

//工作原理
#include "Principe_Integration.h"
#include "Principe_Upper.h"
#include "Principe_UpperCondition.h"
#include "Principe_UpperLower.h"

//软件设计
#include "Software_TableDisplay.h"
#include "Software_AutomaticTesting.h"
#include "Software_CommunicationInterfaceConfig.h"
#include "Software_CurvePlotting.h"
#include "Software_DataCalibration.h"
#include "Software_DataReadback.h"
#include "Software_DataStorage.h"
#include "Software_DocumentationManagement.h"
#include "Software_DynamicSimulation.h"
#include "Software_HelpModule.h"
#include "Software_LifeCycleImplementation.h"
#include "Software_LineBreakFunctionality.h"
#include "Software_ModalSwitching.h"
#include "Software_OverallDesign.h"
#include "Software_ParameterConfig.h"
#include "Software_PowerSupplyControl.h"
#include "Software_ProjectApplication.h"
#include "Software_SelfTest.h"
#include "Software_StatusMonitoring.h"
#include "Software_UserAutentication.h"
#include "Software_UserManager.h"

//板卡资料
#include "Board_JiGuang.h"
#include "Board_KaiRui.h"

//其他
#include "Frm_DataBaseAll.h"

Frm_Index::Frm_Index(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::Frm_Index),
    menuBar(new Frm_MenuBar(this)),
    tabWidget(new QTabWidget(this)),
    labelStatusInfo(new QLabel(this)),
    timer(new QTimer(this))
{
    ui->setupUi(this);
    initLayout();
    initStatusBar();
}

Frm_Index::~Frm_Index()
{
    delete ui;
}

void Frm_Index::initLayout()
{
    // 设置中心部件布局
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // 添加菜单栏
    menuBar->setFixedWidth(200);
    mainLayout->addWidget(menuBar);

    // 添加多标签页控件
    tabWidget->setTabsClosable(true); // 允许关闭标签页
    tabWidget->setMovable(true);      // 允许拖动标签页
    tabWidget->setDocumentMode(true); // 文档模式，更简洁
    tabWidget->setMinimumWidth(800);
    mainLayout->addWidget(tabWidget, 1);

    setCentralWidget(centralWidget);

    // 连接信号槽
    connect(menuBar, &Frm_MenuBar::menuItemClicked, this, &Frm_Index::onMenuItemClicked);
    connect(tabWidget, &QTabWidget::tabCloseRequested, this, &Frm_Index::onTabCloseRequested);

    // 默认打开首页
    onMenuItemClicked("首页");
}

void Frm_Index::initStatusBar()
{
    // 设置状态栏
    statusBar()->addWidget(labelStatusInfo);
    labelStatusInfo->setMinimumWidth(this->width() / 2);

    // 启动定时器获取日期和时间
    timer->start(1000);
    connect(timer, &QTimer::timeout, this, &Frm_Index::updateDateTime);

    // 立即更新一次时间显示
    updateDateTime();
}

void Frm_Index::updateDateTime()
{
    QTime currentTime = QTime::currentTime();
    QString dateTimeText = tr("庆安航空电子有限公司|测控部") +
                           tr("【时间】") +
                           QDate::currentDate().toString(tr("yyyy-MM-dd dddd ")) +
                           tr("%1").arg(currentTime.toString());
    labelStatusInfo->setText(dateTimeText);
}

QWidget* Frm_Index::getOrCreatePage(const QString &menuText)
{
    // 如果页面已存在，直接返回
    if (pageMap.contains(menuText)) {
        return pageMap[menuText];
    }

    // 根据菜单文本创建对应的页面
    QWidget *page = nullptr;

    if (menuText == "首页") {
        page = new Frm_IndexPage();
    } else if(menuText == "项目清单") {
        page = new Frm_ProjectList();
    } else if(menuText == "故障清单") {
        page = new Frm_Malfunction();
    } else if (menuText == "机柜") {
        page = new Composition_Cabinet();
    } else if (menuText == "便携式工控机") {
        page = new Composition_Industrial();
    } else if (menuText == "总体-便携式一体机") {
        page = new Composition_Integration();
    } else if (menuText == "上位机+下位机") {
        page = new Principe_UpperLower();
    } else if (menuText == "工控机") {
        page = new Principe_Upper();
    } else if (menuText == "原理-便携式一体机") {
        page = new Principe_Integration();
    } else if (menuText == "上位机+调理箱") {
        page = new Principe_UpperCondition();
    } else if (menuText == "表格显示") {
        page = new Software_TableDisplay();
    } else if (menuText == "自动测试") {
        page = new Software_AutomaticTesting();
    } else if (menuText == "通信接口配置") {
        page = new Software_CommunicationInterfaceConfig();
    } else if (menuText == "曲线绘制") {
        page = new Software_CurvePlotting();
    } else if (menuText == "数据校准") {
        page = new Software_DataCalibration();
    } else if (menuText == "数据回读") {
        page = new Software_DataReadback();
    } else if (menuText == "数据存储") {
        page = new Software_DataStorage();
    } else if (menuText == "文档管理") {
        page = new Software_DocumentationManagement();
    } else if (menuText == "动态模拟") {
        page = new Software_DynamicSimulation();
    } else if (menuText == "帮助模块") {
        page = new Software_HelpModule();
    } else if (menuText == "生命周期实现") {
        page = new Software_LifeCycleImplementation();
    } else if (menuText == "换行功能") {
        page = new Software_LineBreakFunctionality();
    } else if (menuText == "模态切换") {
        page = new Software_ModalSwitching();
    } else if (menuText == "总体设计") {
        page = new Software_OverallDesign();
    } else if (menuText == "参数配置") {
        page = new Software_ParameterConfig();
    } else if (menuText == "电源控制") {
        page = new Software_PowerSupplyControl();
    } else if (menuText == "自检") {
        page = new Software_SelfTest();
    } else if (menuText == "状态监测") {
        page = new Software_StatusMonitoring();
    } else if (menuText == "用户认证") {
        page = new Software_UserAutentication();
    } else if (menuText == "用户管理") {
        page = new Software_UserManager();
    } else if (menuText == "极光电子") {
        page = new Board_JiGuang();
    } else if (menuText == "凯瑞测控") {
        page = new Board_KaiRui();
    } else if (menuText == "数据库全查询") {
        page = new Frm_DataBaseAll();
    }
    // 可以继续添加其他菜单项的处理逻辑
    // else if (menuText == "其他菜单") {
    //     page = new OtherPage();
    // }

    if (page) {
        // 保存页面映射关系
        pageMap.insert(menuText, page);
        pageReverseMap.insert(page, menuText);
    }

    return page;
}

void Frm_Index::onMenuItemClicked(const QString &menuText)
{
    QWidget *page = getOrCreatePage(menuText);
    if (!page) {
        return;
    }

    // 检查该页面是否已经在标签页中打开
    int tabIndex = -1;
    for (int i = 0; i < tabWidget->count(); ++i) {
        if (tabWidget->widget(i) == page) {
            tabIndex = i;
            break;
        }
    }

    if (tabIndex == -1) {
        // 页面未打开，创建新标签页
        tabIndex = tabWidget->addTab(page, menuText);

        // 如果是首页，设置不可关闭
        if (menuText == "首页") {
            tabWidget->tabBar()->setTabButton(tabIndex, QTabBar::RightSide, nullptr);
            tabWidget->tabBar()->setTabButton(tabIndex, QTabBar::LeftSide, nullptr);
        }
    }

    // 切换到该标签页
    tabWidget->setCurrentIndex(tabIndex);
}

void Frm_Index::onTabCloseRequested(int index)
{
    QWidget *page = tabWidget->widget(index);
    if (page) {
        QString menuText = pageReverseMap.value(page);

        // 首页不允许关闭
        if (menuText == "首页") {
            return;
        }

        // 移除标签页
        tabWidget->removeTab(index);

        // 彻底删除页面实例
        pageMap.remove(menuText);
        pageReverseMap.remove(page);
        page->deleteLater();
    }
}
