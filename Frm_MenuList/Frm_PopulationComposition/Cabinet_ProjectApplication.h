#ifndef CABINET_PROJECTAPPLICATION_H
#define CABINET_PROJECTAPPLICATION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Cabinet_ProjectApplication;
}

class Cabinet_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Cabinet_ProjectApplication(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Cabinet_ProjectApplication();

private:
    Ui::Cabinet_ProjectApplication *ui;
    QStandardItemModel *model;
    QString productId;
    QString productName;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // CABINET_PROJECTAPPLICATION_H
