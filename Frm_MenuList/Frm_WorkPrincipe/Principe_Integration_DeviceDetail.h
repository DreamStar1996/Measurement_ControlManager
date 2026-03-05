#ifndef PRINCIPE_INTEGRATION_DEVICEDETAIL_H
#define PRINCIPE_INTEGRATION_DEVICEDETAIL_H

#include <QDialog>
#include <QLabel>
#include <QTableWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QSqlDatabase>
#include <QGroupBox>

class Principe_Integration_DeviceDetail : public QDialog
{
    Q_OBJECT

public:
    explicit Principe_Integration_DeviceDetail(const QString &deviceId, const QString &brand,
                                               QWidget *parent = nullptr);
    ~Principe_Integration_DeviceDetail();

private slots:
    void onExportClicked();
    void onPrintClicked();
    void onCloseClicked();
    void onImage1Clicked();
    void onImage2Clicked();
    void onImage3Clicked();
    void onImage4Clicked();

private:
    void setupUI();
    void loadDeviceData();
    void loadImages();
    void loadParameters();
    void loadProjects();
    void showFullImage(const QString &imagePath);
    
    QString m_deviceId;
    QString m_brand;
    QSqlDatabase db;
    
    QTabWidget *tabWidget;
    
    // 基本信息标签
    QLabel *lblDeviceId;
    QLabel *lblBrand;
    QLabel *lblScreenSize;
    QLabel *lblResolution;
    QLabel *lblCpuModel;
    QLabel *lblMemoryCapacity;
    QLabel *lblStorageCapacity;
    QLabel *lblBatteryCapacity;
    QLabel *lblInterfaceConfig;
    QLabel *lblWeight;
    QLabel *lblProtectionLevel;
    QLabel *lblCost;
    QLabel *lblDescription;
    
    // 图片展示
    QLabel *lblImage1;
    QLabel *lblImage2;
    QLabel *lblImage3;
    QLabel *lblImage4;
    QString m_imagePath1;
    QString m_imagePath2;
    QString m_imagePath3;
    QString m_imagePath4;
    
    // 参数表格
    QTableWidget *paramTable;
    
    // 应用项目表格
    QTableWidget *projectTable;
    
    // 按钮
    QPushButton *btnExport;
    QPushButton *btnPrint;
    QPushButton *btnClose;
};

#endif // PRINCIPE_INTEGRATION_DEVICEDETAIL_H
