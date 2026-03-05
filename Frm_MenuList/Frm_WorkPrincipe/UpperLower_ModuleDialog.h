#ifndef UPPERLOWER_MODULEDIALOG_H
#define UPPERLOWER_MODULEDIALOG_H

#include <QDialog>
#include <QStandardItemModel>

namespace Ui {
class UpperLower_ModuleDialog;
}

class UpperLower_ModuleDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpperLower_ModuleDialog(const QString &principleId, const QString &principleName, QWidget *parent = nullptr);
    ~UpperLower_ModuleDialog();

private:
    Ui::UpperLower_ModuleDialog *ui;
    QStandardItemModel *model;
    QString principleId;
    QString principleName;

    void initForm();
    void loadData();
};

#endif // UPPERLOWER_MODULEDIALOG_H
