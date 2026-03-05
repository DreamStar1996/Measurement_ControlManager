#ifndef SOFTWARE_PROJECTAPPLICATION_H
#define SOFTWARE_PROJECTAPPLICATION_H

/**
 * 软件应用项目管理子窗口
 * 参考 Cabinet_ProjectApplication 实现
 * 显示和管理软件关联的应用项目
 */

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Software_ProjectApplication;
}

class Software_ProjectApplication : public QWidget
{
    Q_OBJECT

public:
    explicit Software_ProjectApplication(const QString &softwareId, const QString &softwareName, 
                                         QWidget *parent = nullptr);
    ~Software_ProjectApplication();

private slots:
    void initForm();
    void initData();
    void loadDataFromDatabase();
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSaveClicked();
    void onCloseClicked();

private:
    Ui::Software_ProjectApplication *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QString m_softwareId;
    QString m_softwareName;

    void initDatabase();
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
    QString generateNewProjectId();
};

#endif // SOFTWARE_PROJECTAPPLICATION_H
