#ifndef INTEGRATION_PROJECTAPPLICATION_H
#define INTEGRATION_PROJECTAPPLICATION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Integration_ProjectApplication;
}

class Integration_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Integration_ProjectApplication(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Integration_ProjectApplication();

private:
    Ui::Integration_ProjectApplication *ui;
    QStandardItemModel *model;
    QString productId;
    QString productName;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // INTEGRATION_PROJECTAPPLICATION_H
