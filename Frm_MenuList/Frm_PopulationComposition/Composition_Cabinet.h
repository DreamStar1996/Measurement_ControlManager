#ifndef COMPOSITION_CABINET_H
#define COMPOSITION_CABINET_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include "dbdelegate.h"
#include "App_DBTableList.h"
#include <quihelper.h>

// 添加QXlsx头文件
#include "xlsxdocument.h"
#include "xlsxchartsheet.h"
#include "xlsxcellrange.h"
#include "xlsxchart.h"
#include "xlsxrichstring.h"
#include "xlsxworkbook.h"

namespace Ui {
class Composition_Cabinet;
}

class Composition_Cabinet : public QWidget
{
    Q_OBJECT

public:
    explicit Composition_Cabinet(QWidget *parent = nullptr);
    ~Composition_Cabinet();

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
    Ui::Composition_Cabinet *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QList<DbDelegate*> delegates;

    void loadDataFromDatabase();
    void loadDataFromDatabase(const QString &whereClause);
    QString findImageFromOtherLocations(const QString &productId, const QString &productName);
    void setItemAlignment(int row);
    void initDatabase();

    // 主功能方法
    void setupSearchBar();
    void setupSubTableSearch();
    void deleteSelectedProducts();
    void refreshTable();
    QString buildSearchCondition();
    QString buildSubTableSearchCondition();
    int getSelectedCount();
    QList<QString> getSelectedProductIds();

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
    bool importCompositionData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);
    bool importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount);

    // 导出于方法
    void exportMainTableData(QXlsx::Document &xlsx, int &exportedCount);
    void exportCompositionData(QXlsx::Document &xlsx, int &exportedCount);
    void exportProjectData(QXlsx::Document &xlsx, int &exportedCount);
    void exportDetailData(QXlsx::Document &xlsx, int &exportedCount);
    void exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount);

    // 辅助方法
    bool validateImportData(QXlsx::Document &xlsx, QString &errorMsg);
    QString generateNewProductId();
    QString getNextComponentId(const QString &productId);
    QString getNextProjectId(const QString &productId);
    QString getNextVersion(const QString &productId);
    QVariant safeReadCell(QXlsx::Worksheet *sheet, int row, int col);
    QString safeReadString(QXlsx::Worksheet *sheet, int row, int col);
    int safeReadInt(QXlsx::Worksheet *sheet, int row, int col);
    double safeReadDouble(QXlsx::Worksheet *sheet, int row, int col);
    QDate safeReadDate(QXlsx::Worksheet *sheet, int row, int col);
};

#endif // COMPOSITION_CABINET_H
