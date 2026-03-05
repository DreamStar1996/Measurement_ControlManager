#ifndef PRINCIPE_UPPERCONDITION_PROJECTAPPLICATION_H
#define PRINCIPE_UPPERCONDITION_PROJECTAPPLICATION_H

#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QMenu>

class Principe_UpperCondition_ProjectApplication : public QDialog
{
    Q_OBJECT
public:
    explicit Principe_UpperCondition_ProjectApplication(const QString &deviceId, const QString &upperModel,
                                                        QWidget *parent = nullptr);
    ~Principe_UpperCondition_ProjectApplication();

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
    
    QString m_deviceId;
    QString m_upperModel;
    QSqlDatabase db;
    QLineEdit *editSearch;
    QComboBox *comboStatus;
    QPushButton *btnSearch, *btnReset, *btnAdd, *btnEdit, *btnDelete, *btnRefresh, *btnExport, *btnClose;
    QTableWidget *projectTable;
    QMenu *contextMenu;
};

#endif
