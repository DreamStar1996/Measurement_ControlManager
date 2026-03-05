#ifndef PRINCIPE_INTEGRATION_H
#define PRINCIPE_INTEGRATION_H

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include "dbdelegate.h"
#include "App_DBTableList.h"

// QXlsx头文件
#include "xlsxdocument.h"
#include "xlsxformat.h"
#include "xlsxcellrange.h"
#include "xlsxworksheet.h"

namespace Ui {
class Principe_Integration;
}

class Principe_Integration_ProjectApplication;
class Principe_Integration_DeviceDetail;
class Principe_Integration_EditDialog;

class Principe_Integration : public QWidget
{
    Q_OBJECT

public:
    explicit Principe_Integration(QWidget *parent = nullptr);
    ~Principe_Integration();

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
    Ui::Principe_Integration *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QList<DbDelegate*> delegates;

    void loadDataFromDatabase();
    void loadDataFromDatabase(const QString &whereClause);
    QString findImageFromOtherLocations(const QString &deviceId);
    void setItemAlignment(int row);
    void initDatabase();

    // 主功能方法
    void setupSearchBar();
    void setupSubTableSearch();
    void deleteSelectedDevices();
    void refreshTable();
    QString buildSearchCondition();
    QString buildSubTableSearchCondition();
    int getSelectedCount();
    QList<QString> getSelectedDeviceIds();

    // 辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);

    // 导入导出方法
    bool importFromExcel(const QString &fileName);
    bool exportToExcel(const QString &fileName);
    bool createTemplateFile(const QString &fileName);

    // 辅助方法
    QString generateNewDeviceId();
    QString getNextProjectId(const QString &deviceId);
};

#endif // PRINCIPE_INTEGRATION_H
