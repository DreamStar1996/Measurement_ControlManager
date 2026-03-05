#ifndef MALFUNCTION_EDIT_DIALOG_H
#define MALFUNCTION_EDIT_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QLabel>
#include <QPushButton>
#include <QSqlDatabase>
#include <QTabWidget>

struct MalfunctionInfo;

class MalfunctionEditDialog : public QDialog
{
    Q_OBJECT

public:
    enum Mode { AddMode, EditMode };
    
    explicit MalfunctionEditDialog(QWidget *parent = nullptr, Mode mode = AddMode);
    ~MalfunctionEditDialog();
    
    void setIssueData(const MalfunctionInfo &issue);
    MalfunctionInfo getIssueData() const;
    void setDatabase(QSqlDatabase database);

private slots:
    void onSaveClicked();
    void onCancelClicked();
    void onStatusChanged(int index);
    void onBrowseDocsClicked();

private:
    void setupUI();
    void loadAssignees();
    void loadModules();
    QString generateIssueId();
    
    Mode m_mode;
    QSqlDatabase db;
    int m_issueDbId;
    
    QTabWidget *tabWidget;
    
    // ===== 基本信息 =====
    QLineEdit *editIssueId;
    QLineEdit *editTitle;
    QTextEdit *editDescription;
    QComboBox *comboCategory;
    QComboBox *comboModule;
    QLineEdit *editLabels;
    
    // ===== 状态信息 =====
    QComboBox *comboPriority;
    QComboBox *comboSeverity;
    QComboBox *comboStatus;
    QSpinBox *spinProgress;
    
    // ===== 人员信息 =====
    QLineEdit *editReporter;
    QComboBox *comboAssignee;
    
    // ===== 时间信息 =====
    QDateEdit *dateReport;
    QDateEdit *dateDue;
    QDateEdit *dateResolved;
    
    // ===== 来源信息 =====
    QComboBox *comboSourceType;
    QLineEdit *editSourceId;
    
    // ===== 解决方案 =====
    QTextEdit *editSolution;
    QTextEdit *editImpactAssessment;
    
    // ===== 相关文档 =====
    QTextEdit *editRelatedDocs;
    QPushButton *btnBrowseDocs;
    
    // ===== 备注 =====
    QTextEdit *editRemarks;
    
    // ===== 按钮 =====
    QPushButton *btnSave;
    QPushButton *btnCancel;
};

#endif // MALFUNCTION_EDIT_DIALOG_H
