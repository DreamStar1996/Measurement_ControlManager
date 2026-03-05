#ifndef SOFTWARE_EDITDIALOG_H
#define SOFTWARE_EDITDIALOG_H

/**
 * 软件编辑对话框
 * 参考 Cabinet_EditDialog 实现
 * ============================================================
 * Tab页：
 * 1. 基本信息 - 软件名称、类型、版本、编译器环境、exe路径、启动方式等
 * 2. 开发者信息 - 开发者列表管理
 * 3. 应用项目 - 关联项目管理
 * 4. 更改记录 - 版本变更历史
 * 5. 软件详情 - 详细功能说明
 * ============================================================
 */

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Software_EditDialog;
}

class Software_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Software_EditDialog(const QString &softwareId, const QString &softwareName,
                                 QStandardItemModel *mainModel, int row, QWidget *parent = nullptr);
    ~Software_EditDialog();

private slots:
    void initForm();
    void initData();
    void loadSoftwareData();
    //void saveSoftwareData();
    void onSaveButtonClicked();
    void onCancelButtonClicked();
    void onTabChanged(int index);
    void onBrowseExeClicked();
    void onBrowseWorkDirClicked();
    void onBrowseImageClicked();
    void onTestLaunchClicked();

    // 开发者相关槽函数
    void onAddDeveloperClicked();
    void onEditDeveloperClicked();
    void onDeleteDeveloperClicked();
    void onDeveloperDoubleClicked(const QModelIndex &index);

    // 应用项目相关槽函数
    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onProjectDoubleClicked(const QModelIndex &index);

    // 更改记录相关槽函数
    void onAddChangeRecordClicked();
    void onEditChangeRecordClicked();
    void onDeleteChangeRecordClicked();
    void onChangeRecordDoubleClicked(const QModelIndex &index);

    // 软件详情相关槽函数
    void onSaveDetailClicked();

private:
    Ui::Software_EditDialog *ui;

    // 数据模型
    QStandardItemModel *mainModel;
    QStandardItemModel *developerModel;
    QStandardItemModel *projectModel;
    QStandardItemModel *changeRecordModel;

    // 数据库连接
    QSqlDatabase db;

    // 软件信息
    QString softwareId;
    QString softwareName;
    int currentRow;
    bool isNewSoftware;

    // 私有方法
    void initDatabase();
    void setupTableViews();
    void loadDeveloperData();
    void loadProjectData();
    void loadChangeRecordData();
    void loadSoftwareDetailData();

    bool saveMainTableData();
    bool saveDeveloperData();
    bool saveProjectData();
    bool saveChangeRecordData();
    bool saveSoftwareDetailData();

    bool validateMainData();
    void refreshMainModel();
    void clearAllModels();

    // 辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
    QString generateNewSoftwareId();
    QString getNextDeveloperId();
    QString getNextProjectId();
    QString getNextVersion();
    
    // 图片路径处理
    QString convertToRelativeImagePath(const QString &fullPath);
    QString copyImageToAppDirectory(const QString &sourcePath);

    // 软件启动测试
    bool testLaunchSoftware();
};

#endif // SOFTWARE_EDITDIALOG_H
