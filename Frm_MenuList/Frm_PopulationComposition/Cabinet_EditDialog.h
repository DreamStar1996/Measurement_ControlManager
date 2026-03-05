#ifndef CABINET_EDITDIALOG_H
#define CABINET_EDITDIALOG_H

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Cabinet_EditDialog;
}

class Cabinet_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Cabinet_EditDialog(const QString &productId, const QString &productName,
                                QStandardItemModel *mainModel, int row, QWidget *parent = nullptr);
    ~Cabinet_EditDialog();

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

    // 更改记录相关槽函数
    void onAddChangeRecordClicked();
    void onEditChangeRecordClicked();
    void onDeleteChangeRecordClicked();
    void onChangeRecordDoubleClicked(const QModelIndex &index);
    void onSaveChangeRecordClicked();

    // 产品详情相关槽函数
    void onSaveDetailClicked();

    // 图片路径处理
    QString convertToRelativeImagePath(const QString &fullPath);
    QString copyImageToAppDirectory(const QString &sourcePath);

private:
    Ui::Cabinet_EditDialog *ui;

    // 数据模型
    QStandardItemModel *mainModel;
    QStandardItemModel *compositionModel;
    QStandardItemModel *projectModel;
    QStandardItemModel *changeRecordModel;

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
    void loadChangeRecordData();
    void loadProductDetailData();

    bool saveMainTableData();
    bool saveCompositionData();
    bool saveProjectData();
    bool saveChangeRecordData();
    bool saveProductDetailData();

    QString getImagePathFromBin();
    bool validateMainData();
    void refreshMainModel();

    // 验证方法
    bool validateProjectData();
    bool validateChangeRecordData();

    // 辅助方法
    QString getChangeAuthor(int row);
    QString getChangeDate(int row);
    QString getChangeContent(int row);
    QString getChangeType(int row);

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
    bool saveChangeRecordDataWithoutTransaction();
    bool saveProductDetailDataWithoutTransaction();
};

#endif // CABINET_EDITDIALOG_H
