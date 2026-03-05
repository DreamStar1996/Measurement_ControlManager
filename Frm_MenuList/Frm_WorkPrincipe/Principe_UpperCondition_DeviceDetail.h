#ifndef PRINCIPE_UPPERCONDITION_DEVICEDETAIL_H
#define PRINCIPE_UPPERCONDITION_DEVICEDETAIL_H

#include <QDialog>
#include <QLabel>
#include <QTableWidget>
#include <QTabWidget>
#include <QPushButton>
#include <QSqlDatabase>

class Principe_UpperCondition_DeviceDetail : public QDialog
{
    Q_OBJECT
public:
    explicit Principe_UpperCondition_DeviceDetail(const QString &deviceId, const QString &upperModel,
                                                  QWidget *parent = nullptr);
    ~Principe_UpperCondition_DeviceDetail();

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
    QString m_upperModel;
    QSqlDatabase db;
    QTabWidget *tabWidget;
    
    QLabel *lblDeviceId, *lblUpperModel, *lblConditionModel, *lblChannelType, *lblChannelCount;
    QLabel *lblSampleRate, *lblInterfaceConfig, *lblPowerSupply, *lblProtectionLevel;
    QLabel *lblCost, *lblDescription;
    QLabel *lblImage1, *lblImage2, *lblImage3, *lblImage4;
    QString m_imagePath1, m_imagePath2, m_imagePath3, m_imagePath4;
    QTableWidget *paramTable, *projectTable;
    QPushButton *btnExport, *btnPrint, *btnClose;
};

#endif
