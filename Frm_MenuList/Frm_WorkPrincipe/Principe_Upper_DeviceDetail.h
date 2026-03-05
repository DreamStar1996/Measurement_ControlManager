#ifndef PRINCIPE_UPPER_DEVICEDETAIL_H
#define PRINCIPE_UPPER_DEVICEDETAIL_H

#include <QDialog>
#include <QLabel>
#include <QTableWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QSqlDatabase>

class Principe_Upper_DeviceDetail : public QDialog
{
    Q_OBJECT
public:
    explicit Principe_Upper_DeviceDetail(const QString &deviceId, const QString &brand,
                                         QWidget *parent = nullptr);
    ~Principe_Upper_DeviceDetail();

private slots:
    void onExportClicked();
    void onPrintClicked();
    void onCloseClicked();

private:
    void setupUI();
    void loadDeviceData();
    void loadImages();
    void loadParameters();
    void loadProjects();
    
    QString m_deviceId;
    QString m_brand;
    QSqlDatabase db;
    QTabWidget *tabWidget;
    
    QLabel *lblDeviceId, *lblBrand, *lblCpuModel, *lblMemoryCapacity, *lblStorageCapacity;
    QLabel *lblOsType, *lblExpansionSlots, *lblInterfaceConfig, *lblPowerConsumption;
    QLabel *lblWorkingTemp, *lblCost, *lblDescription;
    QLabel *lblImage1, *lblImage2, *lblImage3, *lblImage4;
    QString m_imagePath1, m_imagePath2, m_imagePath3, m_imagePath4;
    QTableWidget *paramTable, *projectTable;
    QPushButton *btnExport, *btnPrint, *btnClose;
};

#endif
