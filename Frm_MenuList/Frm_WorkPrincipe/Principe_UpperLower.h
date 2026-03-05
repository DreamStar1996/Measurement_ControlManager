#ifndef PRINCIPE_UPPERLOWER_H
#define PRINCIPE_UPPERLOWER_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include "dbdelegate.h"
#include "App_DBTableList.h"

// 添加QXlsx头文件
#include "xlsxdocument.h"
#include "xlsxchartsheet.h"
#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"

namespace Ui {
class Principe_UpperLower;
}

class Principe_UpperLower : public QWidget
{
    Q_OBJECT

public:
    explicit Principe_UpperLower(QWidget *parent = nullptr);
    ~Principe_UpperLower();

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
    void onDeleteButtonClicked();
    void onSelectAllClicked(bool checked);
    void onSubTableSearchClicked();
    void onSubTableResetClicked();
    void updateSubTableFields();

    // 导入导出槽函数
    void onImportExcelClicked();
    void onExportExcelClicked();
    void onDownloadTemplateClicked();

private:
    Ui::Principe_UpperLower *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QList<DbDelegate*> delegates;

    void loadDataFromDatabase();
    void loadDataFromDatabase(const QString &whereClause);
    QString findImageFromOtherLocations(const QString &principleId, const QString &principleName);
    void setItemAlignment(int row);
    void initDatabase();

    // 主功能方法
    void setupSearchBar();
    void setupSubTableSearch();
    void deleteSelectedPrinciples();
    void refreshTable();
    QString buildSearchCondition();
    QString buildSubTableSearchCondition();
    int getSelectedCount();
    QList<QString> getSelectedPrincipleIds();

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
    bool importModuleData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importWorkflowData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);

    // 导出子方法
    void exportMainTableData(QXlsx::Document &xlsx, int &exportedCount);
    void exportModuleData(QXlsx::Document &xlsx, int &exportedCount);
    void exportProjectData(QXlsx::Document &xlsx, int &exportedCount);
    void exportWorkflowData(QXlsx::Document &xlsx, int &exportedCount);
    void exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount);

    // 辅助方法
    bool validateImportData(QXlsx::Document &xlsx, QString &errorMsg);
    QString generateNewPrincipleId();
    QString getNextModuleId(const QString &principleId);
    QString getNextProjectId(const QString &principleId);
    QString getNextVersion(const QString &principleId);
    QVariant safeReadCell(QXlsx::Worksheet *sheet, int row, int col);
    QString safeReadString(QXlsx::Worksheet *sheet, int row, int col);
    int safeReadInt(QXlsx::Worksheet *sheet, int row, int col);
    double safeReadDouble(QXlsx::Worksheet *sheet, int row, int col);
    QDate safeReadDate(QXlsx::Worksheet *sheet, int row, int col);
};

#endif // PRINCIPE_UPPERLOWER_H
