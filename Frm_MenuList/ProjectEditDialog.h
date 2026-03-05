#ifndef PROJECT_EDIT_DIALOG_H
#define PROJECT_EDIT_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QFormLayout>
#include <QGroupBox>
#include <QSqlDatabase>

struct ProjectInfo;

class ProjectEditDialog : public QDialog
{
    Q_OBJECT

public:
    enum Mode { AddMode, EditMode };
    
    explicit ProjectEditDialog(QWidget *parent = nullptr, Mode mode = AddMode);
    ~ProjectEditDialog();
    
    void setProjectData(const ProjectInfo &project);
    ProjectInfo getProjectData() const;
    void setDatabase(QSqlDatabase database);

private slots:
    void onSaveClicked();
    void onCancelClicked();
    void onSelectCustomer();

private:
    void setupUI();
    void loadCustomers();
    void loadCategories();
    QString generateProjectId();
    
    Mode m_mode;
    QSqlDatabase db;
    int m_projectDbId;
    
    // 基本信息
    QLineEdit *editProjectId;
    QLineEdit *editProjectName;
    QLineEdit *editProjectCode;
    QTextEdit *editDescription;
    
    // 客户信息
    QComboBox *comboCustomer;
    QLineEdit *editContactPerson;
    QLineEdit *editContactPhone;
    
    // 项目地点
    QLineEdit *editLocation;
    QLineEdit *editProvince;
    QLineEdit *editCity;
    
    // 时间信息
    QDateEdit *dateStart;
    QDateEdit *dateEnd;
    QDateEdit *dateActualEnd;
    
    // 状态与进度
    QComboBox *comboStatus;
    QSpinBox *spinProgress;
    QComboBox *comboPriority;
    
    // 财务信息
    QDoubleSpinBox *spinBudget;
    QDoubleSpinBox *spinActualCost;
    QDoubleSpinBox *spinContract;
    QDoubleSpinBox *spinPayment;
    
    // 分类与来源
    QComboBox *comboCategory;
    QComboBox *comboSourceType;
    QLineEdit *editSourceId;
    QLineEdit *editSourceName;
    
    // 人员信息
    QLineEdit *editManager;
    QTextEdit *editTeamMembers;
    
    // 其他
    QLineEdit *editTags;
    QTextEdit *editRemarks;
    
    // 按钮
    QPushButton *btnSave;
    QPushButton *btnCancel;
};

#endif // PROJECT_EDIT_DIALOG_H
