#ifndef INTEGRATION_EDITDIALOG_H
#define INTEGRATION_EDITDIALOG_H

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Integration_EditDialog;
}

class Integration_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Integration_EditDialog(const QString &productId, const QString &productName,
                                   QStandardItemModel *mainModel, int row, QWidget *parent = nullptr);
    ~Integration_EditDialog();

private slots:
    void initForm();
    void initData();
    void loadProductData();
    void saveProductData();
    void onSaveButtonClicked();
    void onCancelButtonClicked();
    void onTabChanged(int index);
    void onBrowseImageClicked();

    // 产品组成相关槽函数
    void onAddComponentClicked();
    void onEditComponentClicked();
    void onDeleteComponentClicked();
    void onComponentDoubleClicked(const QModelIndex &index);
    void onSaveCompositionClicked();

    // 应用项目相关槽函数
    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onProjectDoubleClicked(const QModelIndex &index);
    void onSaveProjectClicked();

    // 产品详情相关槽函数
    void onSaveDetailClicked();

    // 图片路径处理
    QString convertToRelativeImagePath(const QString &fullPath);
    QString copyImageToAppDirectory(const QString &sourcePath);

private:
    Ui::Integration_EditDialog *ui;

    // 数据模型
    QStandardItemModel *mainModel;
    QStandardItemModel *compositionModel;
    QStandardItemModel *projectModel;

    // 数据库连接
    QSqlDatabase db;

    // 产品信息
    QString productId;
    QString productName;
    int currentRow;
    bool isNewProduct;

    // 私有方法
    void initDatabase();
    void loadCompositionData();
    void loadProjectData();
    void loadProductDetailData();

    bool saveMainTableData();
    bool saveCompositionData();
    bool saveProjectData();
    bool saveProductDetailData();

    QString getImagePathFromBin();
    bool validateMainData();
    void refreshMainModel();

    // 验证方法
    bool validateProjectData();

    // 新增辅助方法
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
    QString generateNewProductId();
    void setupTableViews();
    void clearAllModels();
    bool isComponentIdExists(const QString &componentId);
    bool validateCompositionData();

    bool saveCompositionDataWithoutTransaction();
    bool saveProjectDataWithoutTransaction();
    bool saveProductDetailDataWithoutTransaction();
};

#endif // INTEGRATION_EDITDIALOG_H
