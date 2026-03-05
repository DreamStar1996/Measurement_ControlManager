#include "App_DBBase.h"
#include "quihelper.h"
#include <QDebug>
#include <QSettings>

// 初始化静态成员变量
QSqlDatabase App_DBBase::database;
QString App_DBBase::lastError = "";

/**
 * @brief 构造函数
 * @param parent 父对象指针
 */
App_DBBase::App_DBBase(QObject *parent) : QObject{parent}
{
}

// 初始化静态配置变量
QString App_DBBase::ConfigFile = "Measurement_ControlManager.ini";  // 配置文件名称

int App_DBBase::IndexDemo = 0;        // 默认选中第一个窗体
int App_DBBase::LeftWidth = 150;      // 默认左侧宽度150像素
int App_DBBase::RightWidth = 200;     // 默认右侧宽度200像素

QString App_DBBase::LocalDbName = "Measurement_ControlManager"; // 默认数据库名称

int App_DBBase::TabIndex = 0;          // 默认选中第一个选项卡
bool App_DBBase::SearchFile = true;    // 默认启用文件搜索

/**
 * @brief 读取配置文件
 * @details 从INI文件中读取所有配置参数，如果文件不存在则创建默认配置
 */
void App_DBBase::readConfig()
{
    // 创建QSettings对象，指定配置文件和格式
    QSettings set(ConfigFile, QSettings::IniFormat);

    // Qt6以下版本需要设置编码为UTF-8
#if (QT_VERSION < QT_VERSION_CHECK(6,0,0))
    set.setIniCodec("utf-8");
#endif

    // 读取应用程序基础配置
    set.beginGroup("App_DBBase");
    IndexDemo = set.value("IndexDemo", IndexDemo).toInt();
    LeftWidth = set.value("LeftWidth", LeftWidth).toInt();
    RightWidth = set.value("RightWidth", RightWidth).toInt();
    set.endGroup();

    // 读取SQLite数据库配置
    set.beginGroup("SQLiteDbConfig");
    LocalDbName = set.value("LocalDbName", LocalDbName).toString();
    set.endGroup();

    // 读取基础配置
    set.beginGroup("BaseConfig");
    TabIndex = set.value("TabIndex", TabIndex).toInt();
    SearchFile = set.value("SearchFile", SearchFile).toBool();
    set.endGroup();

    // 验证配置文件是否有效，如果无效则写入默认配置
    if (!QUIHelper::checkIniFile(ConfigFile)) {
        qWarning() << "配置文件无效，正在创建默认配置...";
        writeConfig();
        return;
    }

    qInfo() << "配置文件读取完成";
}

/**
 * @brief 写入配置文件
 * @details 将当前配置参数写入INI文件
 */
void App_DBBase::writeConfig()
{
    // 创建QSettings对象，指定配置文件和格式
    QSettings set(ConfigFile, QSettings::IniFormat);

    // Qt6以下版本需要设置编码为UTF-8
#if (QT_VERSION < QT_VERSION_CHECK(6,0,0))
    set.setIniCodec("utf-8");
#endif

    // 写入应用程序基础配置
    set.beginGroup("App_DBBase");
    set.setValue("IndexDemo", IndexDemo);
    set.setValue("LeftWidth", LeftWidth);
    set.setValue("RightWidth", RightWidth);
    set.endGroup();

    // 写入SQLite数据库配置
    set.beginGroup("SQLiteDbConfig");
    set.setValue("LocalDbName", LocalDbName);
    set.endGroup();

    // 写入基础配置
    set.beginGroup("BaseConfig");
    set.setValue("TabIndex", TabIndex);
    set.setValue("SearchFile", SearchFile);
    set.endGroup();

    qInfo() << "配置文件已成功写入";
}

/**
 * @brief 启动数据库连接
 * @return bool 连接成功返回true，失败返回false
 */
bool App_DBBase::startDatabase()
{
    // 获取当前应用程序路径
    QDir currentDir(QDir::currentPath());

    // 检查db目录是否存在，不存在则创建
    if (!currentDir.exists("db")) {
        qWarning() << "未找到db文件夹，正在创建...";
        if (!currentDir.mkdir("db")) {
            lastError = "无法创建db文件夹！";
            qCritical() << lastError;
            return false;
        }
        qInfo() << "db文件夹已创建";
    }

    // 设置数据库文件的完整路径
    QString dbPath = currentDir.absoluteFilePath("db/" + LocalDbName + ".db");

    // 添加SQLite数据库驱动
    database = QSqlDatabase::addDatabase("QSQLITE");
    database.setDatabaseName(dbPath);

    // 尝试打开数据库连接
    if (!database.open()) {
        lastError = database.lastError().text();
        qCritical() << "无法打开数据库:" << lastError;
        return false;
    }

    qInfo() << "SQLite数据库连接成功，数据库文件:" << dbPath;
    return true;
}

/**
 * @brief 获取数据库连接对象
 * @return QSqlDatabase 当前数据库连接对象
 */
QSqlDatabase App_DBBase::getDatabase()
{
    return database;
}

/**
 * @brief 获取数据库连接（使用指定连接名）
 * @param connName 连接名称
 * @return QSqlDatabase 数据库连接对象
 */
QSqlDatabase App_DBBase::getDatabase(const QString &connName)
{
    QString connectionName = connName.isEmpty() ? "default_connection" : connName;

    if (QSqlDatabase::contains(connectionName)) {
        return QSqlDatabase::database(connectionName);
    } else {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
        QString dbPath = QDir::current().absoluteFilePath("db/" + LocalDbName + ".db");
        db.setDatabaseName(dbPath);
        return db;
    }
}

/**
 * @brief 关闭数据库连接
 * @details 安全关闭数据库连接，释放资源
 */
void App_DBBase::closeDatabase()
{
    if (database.isOpen()) {
        QString connectionName = database.connectionName();
        database.close();
        QSqlDatabase::removeDatabase(connectionName);
        qInfo() << "数据库连接已关闭";
    }
}

/**
 * @brief 执行SQL查询语句（不返回结果集）
 * @param sql 要执行的SQL语句
 * @return bool 执行成功返回true，失败返回false
 */
bool App_DBBase::executeQuery(const QString& sql)
{
    // 检查数据库连接状态
    if (!database.isOpen()) {
        lastError = "数据库未连接";
        qCritical() << lastError;
        return false;
    }

    // 创建查询对象并执行SQL语句
    QSqlQuery query(database);
    if (!query.exec(sql)) {
        lastError = query.lastError().text();
        qCritical() << "SQL执行错误:" << lastError << "SQL:" << sql;
        return false;
    }

    qDebug() << "SQL执行成功:" << sql;
    return true;
}

/**
 * @brief 执行SQL查询语句并返回查询对象
 * @param sql 要执行的SQL语句
 * @param query 用于接收查询结果的QSqlQuery对象
 * @return bool 执行成功返回true，失败返回false
 */
bool App_DBBase::executeQuery(const QString& sql, QSqlQuery& query)
{
    // 检查数据库连接状态
    if (!database.isOpen()) {
        lastError = "数据库未连接";
        qCritical() << lastError;
        return false;
    }

    // 创建查询对象并执行SQL语句
    query = QSqlQuery(database);
    if (!query.exec(sql)) {
        lastError = query.lastError().text();
        qCritical() << "SQL执行错误:" << lastError << "SQL:" << sql;
        return false;
    }

    qDebug() << "SQL查询执行成功:" << sql;
    return true;
}

/**
 * @brief 获取最后错误信息
 * @return QString 错误信息
 */
QString App_DBBase::getLastError()
{
    return lastError;
}

/**
 * @brief 检查数据库表是否存在
 * @param tableName 表名
 * @return bool 存在返回true，否则false
 */
bool App_DBBase::tableExists(const QString &tableName)
{
    QSqlDatabase db = getDatabase();
    if (!db.open()) {
        return false;
    }

    bool exists = db.tables().contains(tableName);
    db.close();
    return exists;
}
