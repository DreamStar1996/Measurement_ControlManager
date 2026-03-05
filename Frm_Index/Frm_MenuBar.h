#ifndef FRM_MENUBAR_H
#define FRM_MENUBAR_H

#include <QWidget>
#include <QModelIndex>
#include <QScroller>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include "navlistview.h"
#include "App_DBBase.h"

namespace Ui {
class Frm_MenuBar;
}

/**
 * @brief 侧边栏菜单控件
 * @class Frm_MenuBar
 * @details 负责显示导航菜单，处理菜单项点击事件
 */
class Frm_MenuBar : public QWidget
{
    Q_OBJECT

public:
    explicit Frm_MenuBar(QWidget *parent = nullptr);
    ~Frm_MenuBar();

    /**
     * @brief 初始化菜单
     * @details 设置菜单样式和菜单项数据
     */
    void initMenu();

    /**
     * @brief 从数据库加载菜单
     * @details 从SQLite数据库读取菜单项数据
     */
    bool loadMenuFromDatabase();

signals:
    /**
     * @brief 菜单项点击信号
     * @param menuText 点击的菜单文本
     * @details 当用户点击菜单项时发出此信号
     */
    void menuItemClicked(const QString &menuText);

private slots:
    /**
     * @brief 菜单项点击处理槽函数
     * @param index 被点击的菜单项索引
     */
    void on_navListView_pressed(const QModelIndex &index);

private:
    Ui::Frm_MenuBar *ui;
};

#endif // FRM_MENUBAR_H
