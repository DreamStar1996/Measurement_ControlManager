#ifndef BOARD_JIGUANG_PROJECTAPPLICATION_H
#define BOARD_JIGUANG_PROJECTAPPLICATION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Board_JiGuang_ProjectApplication;
}

class Board_JiGuang_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Board_JiGuang_ProjectApplication(const QString &boardId, const QString &channelType, QWidget *parent = nullptr);
    ~Board_JiGuang_ProjectApplication();

private:
    Ui::Board_JiGuang_ProjectApplication *ui;
    QStandardItemModel *model;
    QString boardId;
    QString channelType;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // BOARD_JIGUANG_PROJECTAPPLICATION_H
