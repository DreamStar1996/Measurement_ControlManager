#ifndef SOFTWARE_SOFTWAREDETAIL_H
#define SOFTWARE_SOFTWAREDETAIL_H

/**
 * 软件详情展示窗口
 * ============================================================
 * 参考 Cabinet_ProductDetail 实现
 * 
 * 功能：
 * 1. 展示软件基本信息
 * 2. 展示软件功能介绍（详细描述）
 * 3. 多图片展示（不限数量）
 * 4. 更改记录表格
 * 5. 导出Word/PDF功能
 * 
 * 图片支持：
 * - 支持添加/删除图片
 * - 图片缩放、拖动查看
 * - 图片切换（上一张/下一张）
 * ============================================================
 */

#include <QDialog>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include <QLabel>
#include <QPixmap>
#include <QScrollArea>
#include "zoomableimagelabel.h"  // 使用已有的ZoomableImageLabel类

namespace Ui {
class Software_SoftwareDetail;
}

class Software_SoftwareDetail : public QDialog
{
    Q_OBJECT

public:
    explicit Software_SoftwareDetail(const QString &softwareId, const QString &softwareName, 
                                     QWidget *parent = nullptr);
    ~Software_SoftwareDetail();

private slots:
    void initForm();
    void initData();
    bool loadDataFromDatabase();
    void loadProductImages();

    // 图片控制
    void onPrevImageClicked();
    void onNextImageClicked();
    void onAddImageClicked();
    void onDeleteImageClicked();
    void onZoomInClicked();
    void onZoomOutClicked();
    void onResetZoomClicked();
    void onFitToWindowClicked();

    // 导出功能
    void onExportToWord();
    void onExportToPDF();

private:
    Ui::Software_SoftwareDetail *ui;
    QStandardItemModel *model;
    QSqlDatabase db;
    QString softwareId;
    QString softwareName;

    // 图片相关
    ZoomableImageLabel *zoomableImageLabel;
    QStringList imagePaths;      // 所有图片路径
    int currentImageIndex;        // 当前显示的图片索引

    void initDatabase();
    void setupImageControls();
    void setupExportControls();
    void updateImageDisplay();
    void updateImageNavigator();
    QString getImagePathFromDatabase();
    QStringList getAllImagePaths();
    
    // 导出相关
    QString generateReportContent();
    QPixmap getCurrentProductImage();
    bool saveAsWord(const QString &fileName);
    bool saveAsPDF(const QString &fileName);

    bool checkDatabaseConnection();
    void showErrorMessage(const QString &title, const QString &message);
    void showInfoMessage(const QString &title, const QString &message);
};

#endif // SOFTWARE_SOFTWAREDETAIL_H
