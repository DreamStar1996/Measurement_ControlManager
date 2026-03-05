#ifndef FRM_DATABASEALL_H
#define FRM_DATABASEALL_H

#include <QWidget>

#include "quihelper.h"
#include "dbconnthread.h"
#include "dbpage.h"
#include "dbdelegate.h"

class DbConnThread;
class DbPage;

namespace Ui {
class Frm_DataBaseAll;
}

class Frm_DataBaseAll : public QWidget
{
    Q_OBJECT

public:
    explicit Frm_DataBaseAll(QWidget *parent = nullptr);
    ~Frm_DataBaseAll();

private:
    Ui::Frm_DataBaseAll *ui;

    DbConnThread *dbConn;
    DbPage *dbPage;

private slots:
    void initForm();    //初始化界面
    void initConfig();  //加载配置
    void saveConfig();  //保存配置

    void on_btnConnect_clicked();
    void on_btnCopy_clicked();

    void getTables();
    void on_btnDo_clicked();
    void on_cboxTables_currentIndexChanged(int);
    void on_cboxRecords_currentIndexChanged(int);
};

#endif // FRM_DATABASEALL_H
