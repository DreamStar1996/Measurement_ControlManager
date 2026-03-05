#ifndef FRM_INDEX_H
#define FRM_INDEX_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QTabWidget>
#include <QMap>
#include "Frm_MenuBar.h"

namespace Ui {
class Frm_Index;
}

/**
 * @brief 主界面框架
 * @class Frm_Index
 * @details 负责应用程序的主界面布局，包含菜单栏和多标签页内容区域
 */
class Frm_Index : public QMainWindow
{
    Q_OBJECT

public:
    explicit Frm_Index(QWidget *parent = nullptr);
    ~Frm_Index();

    /**
     * @brief 初始化状态栏
     * @details 设置状态栏显示内容和定时器
     */
    void initStatusBar();

    /**
     * @brief 初始化界面布局
     * @details 设置主界面布局，添加菜单栏和多标签页内容区域
     */
    void initLayout();

    /**
     * @brief 创建或获取页面实例
     * @param menuText 菜单文本
     * @return 页面控件指针
     */
    QWidget* getOrCreatePage(const QString &menuText);

public slots:
    /**
     * @brief 更新时间显示
     * @details 定时器触发的槽函数，更新状态栏时间显示
     */
    void updateDateTime();

    /**
     * @brief 菜单项点击处理
     * @param menuText 点击的菜单文本
     * @details 根据菜单文本在多标签页中创建或切换到对应页面
     */
    void onMenuItemClicked(const QString &menuText);

    /**
     * @brief 标签页关闭请求处理
     * @param index 要关闭的标签页索引
     */
    void onTabCloseRequested(int index);

private:
    Ui::Frm_Index *ui;
    Frm_MenuBar *menuBar;           // 侧边栏菜单
    QTabWidget *tabWidget;          // 多标签页控件
    QLabel *labelStatusInfo;        // 状态栏信息标签
    QTimer *timer;                  // 时间更新定时器

    // 页面映射表：菜单文本 -> 页面实例
    QMap<QString, QWidget*> pageMap;
    // 页面映射表：页面实例 -> 菜单文本
    QMap<QWidget*, QString> pageReverseMap;
};

#endif // FRM_INDEX_H
