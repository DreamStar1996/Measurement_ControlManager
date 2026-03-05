#ifndef INDUSTRIAL_PRODUCTCOMPOSITION_H
#define INDUSTRIAL_PRODUCTCOMPOSITION_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"

namespace Ui {
class Industrial_ProductComposition;
}

class Industrial_ProductComposition : public QDialog
{
    Q_OBJECT

public:
    explicit Industrial_ProductComposition(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Industrial_ProductComposition();

private:
    Ui::Industrial_ProductComposition *ui;
    QStandardItemModel *model;
    QString productId;
    QString productName;

    void initForm();
    void initData();
    void loadDataFromDatabase();
};

#endif // INDUSTRIAL_PRODUCTCOMPOSITION_H
