#ifndef INDUSTRIAL_PROJECTAPPLICATION_H
#define INDUSTRIAL_PROJECTAPPLICATION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Industrial_ProjectApplication;
}

class Industrial_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Industrial_ProjectApplication(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Industrial_ProjectApplication();

private:
    Ui::Industrial_ProjectApplication *ui;
    QStandardItemModel *model;
    QString productId;
    QString productName;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // INDUSTRIAL_PROJECTAPPLICATION_H
