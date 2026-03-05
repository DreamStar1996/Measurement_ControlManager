#ifndef INTEGRATION_PRODUCTDETAIL_H
#define INTEGRATION_PRODUCTDETAIL_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"
#include <QSqlDatabase>
#include "ZoomableImageLabel.h"

namespace Ui {
class Integration_ProductDetail;
}

class Integration_ProductDetail : public QDialog
{
    Q_OBJECT

public:
    explicit Integration_ProductDetail(const QString &productId, const QString &productName, QWidget *parent = nullptr);
    ~Integration_ProductDetail();

private slots:
    void onZoomInClicked();
    void onZoomOutClicked();
    void onResetZoomClicked();
    void onFitToWindowClicked();
    void onExportToWord();
    void onExportToPDF();

private:
    Ui::Integration_ProductDetail *ui;
    QString productId;
    QString productName;
    QString imagePath;
    ZoomableImageLabel *zoomableImageLabel;

    void initForm();
    void initData();
    bool loadDataFromDatabase();
    void loadProductImage();
    void createDefaultImage();
    QString getImagePathFromDatabase();
    QString findImageFromOtherLocations();
    void setupImageControls();
    void setupExportControls();
    QString generateReportContent();
    bool saveAsWord(const QString &fileName);
    bool saveAsPDF(const QString &fileName);
    QPixmap getCurrentProductImage();
};

#endif // INTEGRATION_PRODUCTDETAIL_H
