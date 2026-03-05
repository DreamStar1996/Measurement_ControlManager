#ifndef PRINCIPE_INTEGRATION_EDITDIALOG_H
#define PRINCIPE_INTEGRATION_EDITDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include <QTabWidget>
#include <QGroupBox>

class Principe_Integration_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Principe_Integration_EditDialog(const QString &deviceId, const QString &brand, 
                                             QStandardItemModel *model, int row, 
                                             QWidget *parent = nullptr);
    ~Principe_Integration_EditDialog();

private slots:
    void onSaveClicked();
    void onCancelClicked();
    void onBrowseImage1Clicked();
    void onBrowseImage2Clicked();
    void onBrowseImage3Clicked();
    void onBrowseImage4Clicked();

private:
    void setupUI();
    void loadDeviceData();
    void saveDeviceData();
    void updateImagePreview(QLabel *label, const QString &path);
    QString generateDeviceId();
    
    QString m_deviceId;
    QString m_brand;
    QStandardItemModel *m_model;
    int m_row;
    bool m_isEditMode;
    QSqlDatabase db;
    
    QTabWidget *tabWidget;
    
    // 基本信息
    QLineEdit *editDeviceId;
    QLineEdit *editBrand;
    QLineEdit *editScreenSize;
    QLineEdit *editResolution;
    QLineEdit *editCpuModel;
    
    // 规格参数
    QLineEdit *editMemoryCapacity;
    QLineEdit *editStorageCapacity;
    QLineEdit *editBatteryCapacity;
    QLineEdit *editInterfaceConfig;
    QLineEdit *editWeight;
    QComboBox *comboProtectionLevel;
    QDoubleSpinBox *spinCost;
    
    // 图片
    QLineEdit *editImagePath1;
    QLineEdit *editImagePath2;
    QLineEdit *editImagePath3;
    QLineEdit *editImagePath4;
    QLabel *lblImagePreview1;
    QLabel *lblImagePreview2;
    QLabel *lblImagePreview3;
    QLabel *lblImagePreview4;
    
    // 描述
    QTextEdit *editDescription;
    
    QPushButton *btnSave;
    QPushButton *btnCancel;
};

#endif // PRINCIPE_INTEGRATION_EDITDIALOG_H
