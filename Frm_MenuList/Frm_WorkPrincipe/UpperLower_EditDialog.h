#ifndef UPPERLOWER_EDITDIALOG_H
#define UPPERLOWER_EDITDIALOG_H

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class UpperLower_EditDialog;
}

class UpperLower_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpperLower_EditDialog(const QString &principleId, const QString &principleName,
                                   QStandardItemModel *mainModel, int row, QWidget *parent = nullptr);
    ~UpperLower_EditDialog();

private slots:
    void initForm();
    void initData();
    void loadPrincipleData();
    void savePrincipleData();
    void onSaveButtonClicked();
    void onCancelButtonClicked();
    void onTabChanged(int index);
    void onBrowseImageClicked();

    void onAddModuleClicked();
    void onEditModuleClicked();
    void onDeleteModuleClicked();
    void onSaveModuleClicked();

    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onSaveProjectClicked();

    void onAddWorkflowClicked();
    void onEditWorkflowClicked();
    void onDeleteWorkflowClicked();
    void onSaveWorkflowClicked();

    void onAddChangeRecordClicked();
    void onEditChangeRecordClicked();
    void onDeleteChangeRecordClicked();
    void onSaveChangeRecordClicked();

private:
    Ui::UpperLower_EditDialog *ui;

    QStandardItemModel *mainModel;
    QStandardItemModel *moduleModel;
    QStandardItemModel *projectModel;
    QStandardItemModel *workflowModel;
    QStandardItemModel *changeRecordModel;

    QSqlDatabase db;

    QString principleId;
    QString principleName;
    int currentRow;
    bool isNewPrinciple;

    void initDatabase();
    void loadModuleData();
    void loadProjectData();
    void loadWorkflowData();
    void loadChangeRecordData();

    bool saveMainTableData();
    bool saveModuleData();
    bool saveProjectData();
    bool saveWorkflowData();
    bool saveChangeRecordData();

    bool validateMainData();
    void refreshMainModel();
    void setupTableViews();
    void clearAllModels();

    QString generateNewPrincipleId();
    QString generateNewModuleId();
    QString generateNewProjectId();
    QString getNextVersion();
    QString getImagePathFromDatabase();

    // 辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
};

#endif // UPPERLOWER_EDITDIALOG_H
