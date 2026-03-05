#ifndef SOFTWARE_CHANGERECORD_H
#define SOFTWARE_CHANGERECORD_H

/**
 * 软件更改记录管理子窗口
 * 参考 Cabinet_ChangeRecord 实现
 * 显示和管理软件的版本更改记录
 */

#include <QWidget>
#include <QStandardItemModel>
#include <QSqlDatabase>

namespace Ui {
class Software_ChangeRecord;
}

class Software_ChangeRecord : public QWidget
{
    Q_OBJECT

public:
    explicit Software_ChangeRecord(const QString &softwareId, const QString &softwareName, 
                                   QWidget *parent = nullptr);
    ~Software_ChangeRecord();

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
    Ui::Software_ChangeRecord *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QString m_softwareId;
    QString m_softwareName;

    void initDatabase();
    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
    QString getNextVersion();
};

#endif // SOFTWARE_CHANGERECORD_H
