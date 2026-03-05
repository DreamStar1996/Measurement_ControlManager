#ifndef UPPERLOWER_DETAILDIALOG_H
#define UPPERLOWER_DETAILDIALOG_H

#include <QDialog>
#include <QStandardItemModel>
#include "ZoomableImageLabel.h"

namespace Ui {
class UpperLower_DetailDialog;
}

class UpperLower_DetailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpperLower_DetailDialog(const QString &principleId, const QString &principleName, QWidget *parent = nullptr);
    ~UpperLower_DetailDialog();

private slots:
    void onZoomInClicked();
    void onZoomOutClicked();
    void onResetZoomClicked();
    void onFitToWindowClicked();
    void onExportToWord();
    void onExportToPDF();

private:
    Ui::UpperLower_DetailDialog *ui;
    QStandardItemModel *workflowModel;
    QStandardItemModel *changeRecordModel;
    QString principleId;
    QString principleName;
    QString imagePath;
    ZoomableImageLabel *zoomableImageLabel;

    void initForm();
    void initData();
    bool loadDataFromDatabase();
    void loadPrincipleImage();
    void loadWorkflowData();
    void loadChangeRecordData();
    void createDefaultImage();
    QString getImagePathFromDatabase();
    void setupImageControls();
    void setupExportControls();
    QString generateReportContent();
    bool saveAsWord(const QString &fileName);
    bool saveAsPDF(const QString &fileName);
    QPixmap getCurrentPrincipleImage();
};

#endif // UPPERLOWER_DETAILDIALOG_H
