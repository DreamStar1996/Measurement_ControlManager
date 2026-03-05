#ifndef PRINCIPE_INTEGRATION_PROJECTAPPLICATION_H
#define PRINCIPE_INTEGRATION_PROJECTAPPLICATION_H

#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QPushButton>
#include <QSqlDatabase>
#include <QMenu>

class Principe_Integration_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Principe_Integration_ProjectApplication(const QString &deviceId, const QString &brand,
                                                     QWidget *parent = nullptr);
    ~Principe_Integration_ProjectApplication();

private slots:
    void onSearchClicked();
    void onResetClicked();
    void onAddProjectClicked();
    void onEditProjectClicked();
    void onDeleteProjectClicked();
    void onRefreshClicked();
    void onExportClicked();
    void onTableDoubleClicked(int row, int col);
    void onTableRightClicked(const QPoint &pos);
    void onCloseClicked();

private:
    void setupUI();
    void loadProjects();
    QString generateProjectId();
    bool insertProject();
    bool updateProject(const QString &projectId);
    bool deleteProject(const QString &projectId);
    
    QString m_deviceId;
    QString m_brand;
    QSqlDatabase db;
    
    // 搜索区域
    QLineEdit *editSearch;
    QComboBox *comboStatus;
    QPushButton *btnSearch;
    QPushButton *btnReset;
    
    // 表格
    QTableWidget *projectTable;
    
    // 工具栏
    QPushButton *btnAdd;
    QPushButton *btnEdit;
    QPushButton *btnDelete;
    QPushButton *btnRefresh;
    QPushButton *btnExport;
    QPushButton *btnClose;
    
    // 右键菜单
    QMenu *contextMenu;
};

#endif // PRINCIPE_INTEGRATION_PROJECTAPPLICATION_H
