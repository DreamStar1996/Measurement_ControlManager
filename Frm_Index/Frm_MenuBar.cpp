#include "Frm_MenuBar.h"
#include "ui_Frm_MenuBar.h"
#include "navlistview.h"
#include "qthelper.h"
#include "App_DBBase.h"
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>
#include <QDir>
#include <QTimer>

Frm_MenuBar::Frm_MenuBar(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Frm_MenuBar)
{
    ui->setupUi(this);

    // 尝试从数据库加载菜单，如果失败则使用默认菜单
    // if (!loadMenuFromDatabase()) {
    //     qWarning() << "Failed to load menu from database, using default menu";
    //     initMenu();
    // }

    initMenu();
}

Frm_MenuBar::~Frm_MenuBar()
{
    delete ui;
}

bool Frm_MenuBar::loadMenuFromDatabase()
{
    // 使用App_DBBase的统一数据库连接
    QSqlDatabase database = App_DBBase::getDatabase();
    if (!database.isOpen()) {
        qWarning() << "数据库连接未打开";
        return false;
    }

    // 设置菜单样式
#if (QT_VERSION >= QT_VERSION_CHECK(5,0,0))
    QScroller::grabGesture(ui->navListView, QScroller::LeftMouseButtonGesture);
#endif

    ui->navListView->setSeparateHeight(1);
    ui->navListView->setSeparateColor(QColor(40, 43, 51));

    ui->navListView->setChildBgNormalColor(QColor(40, 43, 51));
    ui->navListView->setChildBgSelectedColor(QColor(20, 20, 20));
    ui->navListView->setChildBgHoverColor(QColor(20, 20, 20));
    ui->navListView->setChildTextNormalColor(QColor(180, 180, 180));
    ui->navListView->setChildTextSelectedColor(QColor(250, 250, 250));
    ui->navListView->setChildTextHoverColor(QColor(255, 255, 255));

    ui->navListView->setParentBgNormalColor(QColor(57, 61, 73));
    ui->navListView->setParentBgSelectedColor(QColor(78, 83, 102));
    ui->navListView->setParentBgHoverColor(QColor(78, 83, 102));
    ui->navListView->setParentTextNormalColor(QColor(250, 250, 250));
    ui->navListView->setParentTextSelectedColor(QColor(250, 250, 250));
    ui->navListView->setParentTextHoverColor(QColor(250, 250, 250));

    ui->navListView->setExpendMode(NavListView::ExpendMode_SingleClick);

    // 从数据库读取菜单项
    QSqlQuery query(database);
    QStringList items;

    // 查询所有菜单项，按层级和排序顺序排列
    QString sql = "SELECT title, parent_id, tip, icon FROM menu_items "
                  "ORDER BY level, sort_order";

    if (!query.exec(sql)) {
        qWarning() << "Failed to execute query:" << query.lastError().text();
        return false;
    }

    // 创建ID到标题的映射，用于查找父菜单标题
    QMap<int, QString> idToTitle;
    QSqlQuery idQuery("SELECT id, title FROM menu_items", database);
    while (idQuery.next()) {
        int id = idQuery.value(0).toInt();
        QString title = idQuery.value(1).toString();
        idToTitle.insert(id, title);
    }

    // 处理查询结果
    while (query.next()) {
        QString title = query.value(0).toString();
        int parentId = query.value(1).toInt();
        QString tip = query.value(2).toString();
        QString icon = query.value(3).toString();

        // 确定父菜单标题
        QString parentTitle;
        if (parentId == 0) {
            parentTitle = ""; // 顶级菜单
        } else {
            parentTitle = idToTitle.value(parentId, "");
        }

        // 构建菜单项格式: 标题|父节点标题(父节点为空)|是否展开(0展开)|提示信息|左侧图标
        QString item = QString("%1|%2|0|%3|%4").arg(title, parentTitle, tip, icon);
        items.append(item);
    }

    if (items.isEmpty()) {
        qWarning() << "No menu items found in database";
        return false;
    }

    ui->navListView->setItems(items.join(","));
    ui->navListView->setCurrentRow(0);

    return true;
}

void Frm_MenuBar::initMenu()
{
    // 设置滑动效果
#if (QT_VERSION >= QT_VERSION_CHECK(5,0,0))
    QScroller::grabGesture(ui->navListView, QScroller::LeftMouseButtonGesture);
#endif

    // 设置菜单样式 - 使用新版CSS架构的样式设置
    ui->navListView->setSeparateHeight(1);
    ui->navListView->setSeparateColor(QColor(40, 43, 51));

    ui->navListView->setChildBgNormalColor(QColor(40, 43, 51));
    ui->navListView->setChildBgSelectedColor(QColor(20, 20, 20));
    ui->navListView->setChildBgHoverColor(QColor(20, 20, 20));
    ui->navListView->setChildTextNormalColor(QColor(180, 180, 180));
    ui->navListView->setChildTextSelectedColor(QColor(250, 250, 250));
    ui->navListView->setChildTextHoverColor(QColor(255, 255, 255));

    ui->navListView->setParentBgNormalColor(QColor(57, 61, 73));
    ui->navListView->setParentBgSelectedColor(QColor(78, 83, 102));
    ui->navListView->setParentBgHoverColor(QColor(78, 83, 102));
    ui->navListView->setParentTextNormalColor(QColor(250, 250, 250));
    ui->navListView->setParentTextSelectedColor(QColor(250, 250, 250));
    ui->navListView->setParentTextHoverColor(QColor(250, 250, 250));

    ui->navListView->setExpendMode(NavListView::ExpendMode_SingleClick);

    // 设置节点数据格式: 标题|父节点标题(父节点为空)|是否展开(0展开)|提示信息|左侧图标
    QStringList items;

    // 一级目录菜单
    items.append("首页||0|主页|");
    items.append("项目清单||0|测控|");
    items.append("故障清单||0|测控|");
    items.append("总体组成||0|硬件|");
    items.append("工作原理||0|硬件|");
    items.append("硬件设计||0|硬件|");
    items.append("软件设计||0|软件|");
    items.append("专用方案集||0|硬件|");
    items.append("板卡资料||0|硬件|");
    items.append("其他功能||0|工具|");

    // 二级目录菜单
    items.append("机柜|总体组成|||");
    items.append("便携式工控机|总体组成|||");
    items.append("总体-便携式一体机|总体组成|||");
    items.append("上位机+下位机|工作原理|||");
    items.append("工控机|工作原理|||");
    items.append("原理-便携式一体机|工作原理|||");
    items.append("上位机+调理箱|工作原理|||");
    items.append("控制器硬件设计|硬件设计|||");
    items.append("上位机硬件设计|硬件设计|||");
    items.append("表格显示|软件设计|||");
    items.append("自动测试|软件设计|||");
    items.append("通信接口配置|软件设计|||");
    items.append("曲线绘制|软件设计|||");
    items.append("数据校准|软件设计|||");
    items.append("数据回读|软件设计|||");
    items.append("数据存储|软件设计|||");
    items.append("文档管理|软件设计|||");
    items.append("动态模拟|软件设计|||");
    items.append("帮助模块|软件设计|||");
    items.append("生命周期实现|软件设计|||");
    items.append("换行功能|软件设计|||");
    items.append("模态切换|软件设计|||");
    items.append("总体设计|软件设计|||");
    items.append("参数配置|软件设计|||");
    items.append("电源控制|软件设计|||");
    items.append("自检|软件设计|||");
    items.append("状态监测|软件设计|||");
    items.append("用户认证|软件设计|||");
    items.append("用户管理|软件设计|||");
    items.append("脉冲采集设备|专用方案集|||");
    items.append("挂锁提升|专用方案集|||");
    items.append("机舱模拟器|专用方案集|||");
    items.append("襟翼控制装置试验台|专用方案集|||");
    items.append("舱门控制器测试设备|专用方案集|||");
    items.append("襟翼控制器|专用方案集|||");
    items.append("舱门作动机构|专用方案集|||");
    items.append("舱门作动筒|专用方案集|||");
    items.append("液压通用试验台|专用方案集|||");
    items.append("通用防雷设备|专用方案集|||");
    items.append("导弹发射装置|专用方案集|||");
    items.append("信号采集设备|专用方案集|||");
    items.append("挂锁驱动控制试验台|专用方案集|||");
    items.append("印刷板组件试验台|专用方案集|||");
    items.append("多挂点诱饵弹模拟器|专用方案集|||");
    items.append("前轮转弯|专用方案集|||");
    items.append("激励器|专用方案集|||");
    items.append("灭火控制器试验台|专用方案集|||");
    items.append("高升力地面维护器|专用方案集|||");
    items.append("极光电子|板卡资料|||");
    items.append("凯瑞测控|板卡资料|||");
    items.append("数据库全查询|其他功能|||");

    // 三级目录菜单
    items.append("定制单板-信号检测|控制器硬件设计|||");
    items.append("机箱设计|控制器硬件设计|||");
    items.append("定制单板-液压|控制器硬件Design|||");

    // 四级目录菜单
    items.append("主控板|定制单板-液压|||");
    items.append("驱动模块|定制单板-液压|||");
    items.append("高速采集板(50KSPS)|定制单板-液压|||");
    items.append("激磁解调板|定制单板-液压|||");
    items.append("压力传感器激励/解调|定制单板-液压|||");
    items.append("接近传感器激励/解调|定制单板-液压|||");
    items.append("其他传感器激励/解调|定制单板-液压|||");

    ui->navListView->setItems(items.join(","));
    ui->navListView->setCurrentRow(0);
}

void Frm_MenuBar::on_navListView_pressed(const QModelIndex &index)
{
    QString text = index.data().toString();
    emit menuItemClicked(text);
}
