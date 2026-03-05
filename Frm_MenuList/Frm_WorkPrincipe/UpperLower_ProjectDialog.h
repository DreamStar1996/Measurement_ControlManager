#ifndef UPPERLOWER_PROJECTDIALOG_H
#define UPPERLOWER_PROJECTDIALOG_H

#include <QDialog>
#include <QStandardItemModel>

namespace Ui {
class UpperLower_ProjectDialog;
}

class UpperLower_ProjectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpperLower_ProjectDialog(const QString &principleId, const QString &principleName, QWidget *parent = nullptr);
    ~UpperLower_ProjectDialog();

private:
    Ui::UpperLower_ProjectDialog *ui;
    QStandardItemModel *model;
    QString principleId;
    QString principleName;

    void initForm();
    void loadData();
};

#endif // UPPERLOWER_PROJECTDIALOG_H
