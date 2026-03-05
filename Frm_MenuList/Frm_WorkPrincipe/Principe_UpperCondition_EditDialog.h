#ifndef PRINCIPE_UPPERCONDITION_EDITDIALOG_H
#define PRINCIPE_UPPERCONDITION_EDITDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include <QTabWidget>

class Principe_UpperCondition_EditDialog : public QDialog
{
    Q_OBJECT
public:
    explicit Principe_UpperCondition_EditDialog(const QString &deviceId, const QString &upperModel,
                                                QStandardItemModel *model, int row,
                                                QWidget *parent = nullptr);
    ~Principe_UpperCondition_EditDialog();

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
    QString m_upperModel;
    QStandardItemModel *m_model;
    int m_row;
    bool m_isEditMode;
    QSqlDatabase db;
    QTabWidget *tabWidget;
    
    QLineEdit *editDeviceId, *editUpperModel, *editConditionModel;
    QComboBox *comboChannelType;
    QSpinBox *spinChannelCount;
    QLineEdit *editSampleRate, *editInterfaceConfig, *editPowerSupply;
    QComboBox *comboProtectionLevel;
    QDoubleSpinBox *spinCost;
    QLineEdit *editImagePath1, *editImagePath2, *editImagePath3, *editImagePath4;
    QLabel *lblImagePreview1, *lblImagePreview2, *lblImagePreview3, *lblImagePreview4;
    QTextEdit *editDescription;
    QPushButton *btnSave, *btnCancel;
};

#endif
