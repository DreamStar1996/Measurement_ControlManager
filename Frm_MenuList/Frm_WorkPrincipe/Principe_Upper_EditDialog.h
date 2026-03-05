#ifndef PRINCIPE_UPPER_EDITDIALOG_H
#define PRINCIPE_UPPER_EDITDIALOG_H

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

class Principe_Upper_EditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Principe_Upper_EditDialog(const QString &deviceId, const QString &brand,
                                       QStandardItemModel *model, int row,
                                       QWidget *parent = nullptr);
    ~Principe_Upper_EditDialog();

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
    
    QLineEdit *editDeviceId;
    QLineEdit *editBrand;
    QLineEdit *editCpuModel;
    QLineEdit *editMemoryCapacity;
    QLineEdit *editStorageCapacity;
    QComboBox *comboOsType;
    QLineEdit *editExpansionSlots;
    QLineEdit *editInterfaceConfig;
    QLineEdit *editPowerConsumption;
    QLineEdit *editWorkingTemp;
    QDoubleSpinBox *spinCost;
    
    QLineEdit *editImagePath1, *editImagePath2, *editImagePath3, *editImagePath4;
    QLabel *lblImagePreview1, *lblImagePreview2, *lblImagePreview3, *lblImagePreview4;
    QTextEdit *editDescription;
    
    QPushButton *btnSave;
    QPushButton *btnCancel;
};

#endif // PRINCIPE_UPPER_EDITDIALOG_H
