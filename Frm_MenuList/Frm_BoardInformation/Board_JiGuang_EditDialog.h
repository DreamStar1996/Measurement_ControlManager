#ifndef BOARD_JIGUANG_EDITDIALOG_H
#define BOARD_JIGUANG_EDITDIALOG_H

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Board_JiGuang_EditDialog;
}

class Board_JiGuang_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Board_JiGuang_EditDialog(const QString &boardId, const QString &channelType,
                                      QStandardItemModel *mainModel, int row, QWidget *parent = nullptr);
    ~Board_JiGuang_EditDialog();

private slots:
    void initForm();
    void initData();
    void loadBoardData();
    void saveBoardData();
    void onSaveButtonClicked();
    void onCancelButtonClicked();
    void onTabChanged(int index);
    
    // 图片浏览按钮槽函数
    void onBrowseImage1Clicked();
    void onBrowseImage2Clicked();
    void onBrowseImage3Clicked();
    void onBrowseImage4Clicked();

    // 应用项目相关槽函数
    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onProjectDoubleClicked(const QModelIndex &index);
    void onSaveProjectClicked();

    // 设备详情相关槽函数
    void onSaveDetailClicked();
    
    // 详情图片浏览
    void onBrowseDetailImage1Clicked();
    void onBrowseDetailImage2Clicked();
    void onBrowseDetailImage3Clicked();
    void onBrowseDetailImage4Clicked();

    // 图片路径处理
    QString convertToRelativeImagePath(const QString &fullPath);
    QString copyImageToAppDirectory(const QString &sourcePath);

private:
    Ui::Board_JiGuang_EditDialog *ui;

    // 数据模型
    QStandardItemModel *mainModel;
    QStandardItemModel *projectModel;

    // 数据库连接
    QSqlDatabase db;

    // 板卡信息
    QString boardId;
    QString channelType;
    int currentRow;
    bool isNewBoard;

    // 私有方法
    void initDatabase();
    void loadProjectData();
    void loadDeviceDetailData();

    bool saveMainTableData();
    bool saveProjectData();
    bool saveDeviceDetailData();

    bool validateMainData();
    void refreshMainModel();

    // 验证方法
    bool validateProjectData();

    // 辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
    QString generateNewBoardId();
    void setupTableViews();
    void clearAllModels();

    bool saveProjectDataWithoutTransaction();
    bool saveDeviceDetailDataWithoutTransaction();
    
    // 图片预览
    void updateImagePreview(const QString &imagePath, int imageIndex);
    void browseImage(int imageIndex);
    void browseDetailImage(int imageIndex);
};

#endif // BOARD_JIGUANG_EDITDIALOG_H
