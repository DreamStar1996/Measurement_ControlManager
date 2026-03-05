#ifndef BOARD_KAIRUI_PROJECTAPPLICATION_H
#define BOARD_KAIRUI_PROJECTAPPLICATION_H

#include <QDialog>
#include <QStandardItemModel>

namespace Ui {
class Board_KaiRui_ProjectApplication;
}

class Board_KaiRui_ProjectApplication : public QDialog
{
    Q_OBJECT

public:
    explicit Board_KaiRui_ProjectApplication(const QString &boardId, const QString &channelType, QWidget *parent = nullptr);
    ~Board_KaiRui_ProjectApplication();

private:
    Ui::Board_KaiRui_ProjectApplication *ui;
    QStandardItemModel *model;
    QString boardId;
    QString channelType;

    void initForm();
    void loadData();
};

#endif // BOARD_KAIRUI_PROJECTAPPLICATION_H
