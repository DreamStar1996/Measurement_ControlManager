#ifndef BOARD_JIGUANG_DEVICEDETAIL_H
#define BOARD_JIGUANG_DEVICEDETAIL_H

#include <QDialog>
#include <QStandardItemModel>
#include "App_DBTableList.h"
#include <QSqlDatabase>
#include "ZoomableImageLabel.h"

namespace Ui {
class Board_JiGuang_DeviceDetail;
}

class Board_JiGuang_DeviceDetail : public QDialog
{
    Q_OBJECT

public:
    explicit Board_JiGuang_DeviceDetail(const QString &boardId, const QString &channelType, QWidget *parent = nullptr);
    ~Board_JiGuang_DeviceDetail();

private slots:
    void onZoomInClicked();
    void onZoomOutClicked();
    void onResetZoomClicked();
    void onFitToWindowClicked();
    void onExportToWord();
    void onExportToPDF();
    void onImageTabChanged(int index);

private:
    Ui::Board_JiGuang_DeviceDetail *ui;
    QString boardId;
    QString channelType;
    QString imagePath1;
    QString imagePath2;
    QString imagePath3;
    QString imagePath4;
    
    // 4个可缩放图片标签
    ZoomableImageLabel *zoomableImageLabel1;
    ZoomableImageLabel *zoomableImageLabel2;
    ZoomableImageLabel *zoomableImageLabel3;
    ZoomableImageLabel *zoomableImageLabel4;
    
    int currentImageIndex;

    // 初始化方法
    void initForm();
    void initData();
    bool loadDataFromDatabase();
    void loadBoardImages();
    void createDefaultImage(ZoomableImageLabel *label, int index);
    QString getImagePathFromDatabase(int imageIndex);
    QString findImageFromOtherLocations();
    void setupImageControls();
    void setupExportControls();
    
    // 报告生成方法
    QString generateReportContent();
    bool saveAsWord(const QString &fileName);
    bool saveAsPDF(const QString &fileName);
    QPixmap getCurrentBoardImage();
    ZoomableImageLabel* getCurrentImageLabel();
    
    // =========================================================================
    // 【新增方法声明 - 用于完整导出】
    // =========================================================================
    
    /**
     * @brief 从数据库获取详情表中的指定字段值
     * @param fieldName 字段名称
     * @return 字段值，如果不存在则返回空字符串
     */
    QString getDetailFieldFromDB(const QString &fieldName);
    
    /**
     * @brief 生成应用项目表格的HTML内容
     * @return 包含应用项目信息的HTML表格字符串
     */
    QString generateProjectTableContent();
    
    /**
     * @brief 生成版本变更记录的HTML内容
     * @return 包含版本变更记录的HTML表格字符串
     */
    QString generateChangeRecordContent();
};

#endif // BOARD_JIGUANG_DEVICEDETAIL_H
