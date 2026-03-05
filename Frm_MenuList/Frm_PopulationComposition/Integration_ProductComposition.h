#ifndef INTEGRATION_PRODUCTCOMPOSITION_H
#define INTEGRATION_PRODUCTCOMPOSITION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Integration_ProductComposition;
}

class Integration_ProductComposition : public QDialog
{
    Q_OBJECT

public:
    explicit Integration_ProductComposition(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Integration_ProductComposition();

private:
    Ui::Integration_ProductComposition *ui;
    QStandardItemModel *model;
    QString productId;
    QString productName;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // INTEGRATION_PRODUCTCOMPOSITION_H
