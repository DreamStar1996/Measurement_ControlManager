#ifndef SOFTWARE_TABLEDISPLAY_H
#define SOFTWARE_TABLEDISPLAY_H

/**
 * 软件表格显示模块 - 表格设计展示
 * ============================================================
 * 完全参考 Composition_Cabinet 架构实现
 * 
 * 表格列：
 * 0-选择 1-序号 2-软件ID 3-软件名称 4-作者 5-软件图片 6-编译器环境
 * 7-应用项目(按钮) 8-更改记录(按钮) 9-软件详情(按钮) 10-软件演示(按钮) 11-软件描述
 * 
 * 功能：
 * 1. 展示不同开发人员开发的各种表格设计软件
 * 2. 勾选方式进行编辑(单选)和删除(多选)
 * 3. 支持开发者管理、应用项目、更改记录
 * 4. 软件演示功能 - 每行可打开不同的exe程序
 * 5. 完整的Excel导入导出和模板下载功能
 * 
 * 数据库表：
 * - software_main_table: 软件主表
 * - software_developer_table: 开发者子表
 * - software_project_table: 应用项目子表
 * - software_change_record_table: 更改记录子表
 * - software_detail_table: 软件详情子表
 * 
 * 作者：徐泽鹏
 * 时间：2023.03
 * 项目：2305
 * ============================================================
 */

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include "dbdelegate.h"
#include "App_DBTableList.h"

// QXlsx头文件
#include "xlsxdocument.h"
#include "xlsxchartsheet.h"
#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"

namespace Ui {
class Software_TableDisplay;
}

class Software_TableDisplay : public QWidget
{
    Q_OBJECT

public:
    explicit Software_TableDisplay(QWidget *parent = nullptr);
    ~Software_TableDisplay();

private slots:
    void initForm();
    void initData();
    void initDelegate();
    void onButtonClicked(int btnIndex, const QModelIndex &index);
    void onValueChanged(const QString &value);

    // 主功能槽函数
    void onSearchButtonClicked();
    void onResetButtonClicked();
    void onAddButtonClicked();
    void onEditButtonClicked();      // 编辑(单选)
    void onDeleteButtonClicked();    // 删除(多选)
    void onSelectAllClicked(bool checked);
    void onSubTableSearchClicked();
    void onSubTableResetClicked();
    void updateSubTableFields();

    // 导入导出槽函数
    void onImportExcelClicked();
    void onExportExcelClicked();
    void onDownloadTemplateClicked();

private:
    Ui::Software_TableDisplay *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QList<DbDelegate*> delegates;

    void loadDataFromDatabase();
    void loadDataFromDatabase(const QString &whereClause);
    QString findImageFromOtherLocations(const QString &softwareId, const QString &softwareName);
    void setItemAlignment(int row);
    void initDatabase();

    // 主功能方法
    void setupSearchBar();
    void setupSubTableSearch();
    void deleteSelectedSoftware();
    void refreshTable();
    QString buildSearchCondition();
    QString buildSubTableSearchCondition();
    int getSelectedCount();
    QList<QString> getSelectedSoftwareIds();

    // 软件演示方法 ★核心功能★
    bool launchSoftware(const QString &exePath, int launchType, 
                        const QString &launchArgs, const QString &workingDir);

    // 辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);

    // 导入导出方法
    bool importFromExcel(const QString &fileName);
    bool exportToExcel(const QString &fileName);
    bool createTemplateFile(const QString &fileName);

    // 导入子方法
    bool importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importDeveloperData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);

    // 导出子方法
    void exportMainTableData(QXlsx::Document &xlsx, int &exportedCount);
    void exportDeveloperData(QXlsx::Document &xlsx, int &exportedCount);
    void exportProjectData(QXlsx::Document &xlsx, int &exportedCount);
    void exportDetailData(QXlsx::Document &xlsx, int &exportedCount);
    void exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount);

    // 辅助方法
    bool validateImportData(QXlsx::Document &xlsx, QString &errorMsg);
    QString generateNewSoftwareId();
    QString getNextProjectId(const QString &softwareId);
    QString getNextVersion(const QString &softwareId);
    QVariant safeReadCell(QXlsx::Worksheet *sheet, int row, int col);
    QString safeReadString(QXlsx::Worksheet *sheet, int row, int col);
    int safeReadInt(QXlsx::Worksheet *sheet, int row, int col);
    double safeReadDouble(QXlsx::Worksheet *sheet, int row, int col);
    QDate safeReadDate(QXlsx::Worksheet *sheet, int row, int col);
};

#endif // SOFTWARE_TABLEDISPLAY_H
