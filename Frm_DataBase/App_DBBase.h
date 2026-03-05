#ifndef APP_DBBASE_H
#define APP_DBBASE_H

#include <QObject>
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>    // Qt SQL数据库类
#include <QSqlError>       // SQL错误处理
#include <QSqlQuery>       // SQL查询类

#include "head.h"

/**
 * @brief 数据库基础管理类（SQLite专用）
 * @class App_DBBase
 * @details 负责应用程序的SQLite数据库连接管理、配置读写等功能
 */
class App_DBBase : public QObject
{
    Q_OBJECT
public:
    explicit App_DBBase(QObject *parent = nullptr);

public:
    // 配置文件路径及名称
    static QString ConfigFile;

    // 基本界面参数
    static int IndexDemo;           // 最后选中的窗体索引
    static int LeftWidth;           // 左侧面板宽度
    static int RightWidth;          // 右侧面板宽度

    // SQLite数据库配置参数
    static QString LocalDbName;     // 本地数据库名称

    // 应用程序配置
    static int TabIndex;            // 当前选中的选项卡索引
    static bool SearchFile;         // 是否从目录查找文件

    /**
     * @brief 读取配置文件
     * @details 从INI配置文件中读取所有配置参数
     */
    static void readConfig();

    /**
     * @brief 写入配置文件
     * @details 将当前配置参数写入INI配置文件
     */
    static void writeConfig();

    /**
     * @brief 启动数据库连接
     * @return bool 连接成功返回true，失败返回false
     * @details 建立SQLite数据库连接
     */
    static bool startDatabase();

    /**
     * @brief 获取数据库连接对象
     * @return QSqlDatabase 数据库连接对象
     * @details 返回当前活动的数据库连接
     */
    static QSqlDatabase getDatabase();

    /**
     * @brief 获取数据库连接（使用指定连接名）
     * @param connName 连接名称
     * @return QSqlDatabase 数据库连接对象
     */
    static QSqlDatabase getDatabase(const QString &connName);

    /**
     * @brief 关闭数据库连接
     * @details 安全关闭数据库连接并释放资源
     */
    static void closeDatabase();

    /**
     * @brief 执行SQL查询语句
     * @param sql 要执行的SQL语句
     * @return bool 执行成功返回true，失败返回false
     * @details 执行不返回结果集的SQL语句（如INSERT、UPDATE、DELETE等）
     */
    static bool executeQuery(const QString& sql);

    /**
     * @brief 执行SQL查询语句并返回查询对象
     * @param sql 要执行的SQL语句
     * @param query 用于接收查询结果的QSqlQuery对象
     * @return bool 执行成功返回true，失败返回false
     * @details 执行返回结果集的SQL语句（如SELECT）
     */
    static bool executeQuery(const QString& sql, QSqlQuery& query);

    /**
     * @brief 获取最后错误信息
     * @return QString 错误信息
     */
    static QString getLastError();

    /**
     * @brief 检查数据库表是否存在
     * @param tableName 表名
     * @return bool 存在返回true，否则false
     */
    static bool tableExists(const QString &tableName);

private:
    static QSqlDatabase database;   // 数据库连接对象
    static QString lastError;       // 最后错误信息
};

#endif // APP_DBBASE_H
