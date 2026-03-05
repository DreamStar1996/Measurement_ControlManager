#include "Board_JiGuang_DeviceDetail.h"
#include "ui_Board_JiGuang_DeviceDetail.h"
#include "App_DBTableList.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QDir>
#include <QApplication>
#include <QFileInfo>
#include <QPainter>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QToolBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextDocument>
#include <QTextCursor>
#include <QTextTable>
#include <QTextTableFormat>
#include <QTextCharFormat>
#include <QTextBlockFormat>
#include <QPrinter>
#include <QTextDocumentWriter>
#include <QDateTime>

Board_JiGuang_DeviceDetail::Board_JiGuang_DeviceDetail(const QString &boardId, const QString &channelType, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Board_JiGuang_DeviceDetail),
    boardId(boardId),
    channelType(channelType),
    currentImageIndex(0)
{
    ui->setupUi(this);

    setWindowTitle(QString("设备详情 - %1 (%2)").arg(channelType).arg(boardId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();

    if (!loadDataFromDatabase()) {
        qDebug() << "数据库加载失败，使用默认界面";
    }

    loadBoardImages();
}

Board_JiGuang_DeviceDetail::~Board_JiGuang_DeviceDetail()
{
    delete ui;
}

void Board_JiGuang_DeviceDetail::initForm()
{
    resize(1300, 900);

    // 创建4个自定义图片标签
    zoomableImageLabel1 = new ZoomableImageLabel(this);
    zoomableImageLabel2 = new ZoomableImageLabel(this);
    zoomableImageLabel3 = new ZoomableImageLabel(this);
    zoomableImageLabel4 = new ZoomableImageLabel(this);

    zoomableImageLabel1->setMinimumSize(300, 200);
    zoomableImageLabel2->setMinimumSize(300, 200);
    zoomableImageLabel3->setMinimumSize(300, 200);
    zoomableImageLabel4->setMinimumSize(300, 200);

    // 设置图片控制界面
    setupImageControls();

    // 设置导出控制界面
    setupExportControls();

    // 将自定义图片标签添加到各个容器中
    QVBoxLayout *imageLayout1 = new QVBoxLayout(ui->imageContainer1);
    imageLayout1->setContentsMargins(0, 0, 0, 0);
    imageLayout1->addWidget(zoomableImageLabel1);

    QVBoxLayout *imageLayout2 = new QVBoxLayout(ui->imageContainer2);
    imageLayout2->setContentsMargins(0, 0, 0, 0);
    imageLayout2->addWidget(zoomableImageLabel2);

    QVBoxLayout *imageLayout3 = new QVBoxLayout(ui->imageContainer3);
    imageLayout3->setContentsMargins(0, 0, 0, 0);
    imageLayout3->addWidget(zoomableImageLabel3);

    QVBoxLayout *imageLayout4 = new QVBoxLayout(ui->imageContainer4);
    imageLayout4->setContentsMargins(0, 0, 0, 0);
    imageLayout4->addWidget(zoomableImageLabel4);

    // 连接图片Tab切换信号
    connect(ui->imageTabWidget, &QTabWidget::currentChanged, this, &Board_JiGuang_DeviceDetail::onImageTabChanged);

    // 设置只读
    ui->boardIdEdit->setReadOnly(true);
    ui->channelTypeEdit->setReadOnly(true);
    ui->channelCountEdit->setReadOnly(true);
    ui->busTypeEdit->setReadOnly(true);
    ui->boardTypeEdit->setReadOnly(true);
    ui->connectorTypeEdit->setReadOnly(true);
    ui->costEdit->setReadOnly(true);
    ui->descriptionEdit->setReadOnly(true);
    ui->currentVersionEdit->setReadOnly(true);
}

void Board_JiGuang_DeviceDetail::setupImageControls()
{
    // 创建工具栏
    QToolBar *imageToolBar = new QToolBar(this);
    imageToolBar->setIconSize(QSize(16, 16));

    // 添加控制按钮
    QAction *zoomInAction = imageToolBar->addAction("放大");
    QAction *zoomOutAction = imageToolBar->addAction("缩小");
    QAction *resetZoomAction = imageToolBar->addAction("重置");
    QAction *fitToWindowAction = imageToolBar->addAction("适应窗口");

    imageToolBar->addSeparator();

    QAction *helpAction = imageToolBar->addAction("使用说明: 滚轮缩放, 拖动查看");
    helpAction->setEnabled(false);

    // 连接信号槽
    connect(zoomInAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onZoomInClicked);
    connect(zoomOutAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onZoomOutClicked);
    connect(resetZoomAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onResetZoomClicked);
    connect(fitToWindowAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onFitToWindowClicked);

    // 将工具栏添加到图片组框的布局中
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(ui->imageGroupBox->layout());
    if (layout) {
        layout->insertWidget(0, imageToolBar);
    }
}

void Board_JiGuang_DeviceDetail::setupExportControls()
{
    // 创建导出工具栏
    QToolBar *exportToolBar = new QToolBar(this);
    exportToolBar->setIconSize(QSize(16, 16));

    // 添加导出按钮
    QAction *exportWordAction = exportToolBar->addAction("导出Word");
    QAction *exportPDFAction = exportToolBar->addAction("导出PDF");

    // 连接信号槽
    connect(exportWordAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onExportToWord);
    connect(exportPDFAction, &QAction::triggered, this, &Board_JiGuang_DeviceDetail::onExportToPDF);

    // 将导出工具栏添加到主布局中
    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, exportToolBar);
    }
}

void Board_JiGuang_DeviceDetail::initData()
{
    // 初始化数据（如有需要）
}

ZoomableImageLabel* Board_JiGuang_DeviceDetail::getCurrentImageLabel()
{
    switch (currentImageIndex) {
    case 0: return zoomableImageLabel1;
    case 1: return zoomableImageLabel2;
    case 2: return zoomableImageLabel3;
    case 3: return zoomableImageLabel4;
    default: return zoomableImageLabel1;
    }
}

void Board_JiGuang_DeviceDetail::onImageTabChanged(int index)
{
    currentImageIndex = index;
}

void Board_JiGuang_DeviceDetail::onZoomInClicked()
{
    getCurrentImageLabel()->zoomIn();
}

void Board_JiGuang_DeviceDetail::onZoomOutClicked()
{
    getCurrentImageLabel()->zoomOut();
}

void Board_JiGuang_DeviceDetail::onResetZoomClicked()
{
    getCurrentImageLabel()->resetZoom();
}

void Board_JiGuang_DeviceDetail::onFitToWindowClicked()
{
    getCurrentImageLabel()->fitToWindow();
}

bool Board_JiGuang_DeviceDetail::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_DeviceDetail");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return false;
        }
    }

    // 获取图片路径
    imagePath1 = getImagePathFromDatabase(1);
    imagePath2 = getImagePathFromDatabase(2);
    imagePath3 = getImagePathFromDatabase(3);
    imagePath4 = getImagePathFromDatabase(4);

    // 查询板卡基本信息
    QSqlQuery mainQuery(db);
    QString mainSql = QString("SELECT channel_type, channel_count, bus_type, board_type, connector_type, cost, description, current_version "
                              "FROM board_jiguang_main_table WHERE board_id = '%1'").arg(boardId);

    if (!mainQuery.exec(mainSql)) {
        qDebug() << "查询板卡基本信息失败:" << mainQuery.lastError().text();
        return false;
    }

    if (mainQuery.next()) {
        ui->boardIdEdit->setText(boardId);
        ui->channelTypeEdit->setText(mainQuery.value("channel_type").toString());
        ui->channelCountEdit->setText(QString::number(mainQuery.value("channel_count").toInt()));
        ui->busTypeEdit->setText(mainQuery.value("bus_type").toString());
        ui->boardTypeEdit->setText(mainQuery.value("board_type").toString());
        ui->connectorTypeEdit->setText(mainQuery.value("connector_type").toString());
        ui->costEdit->setText(QString::number(mainQuery.value("cost").toDouble(), 'f', 2));
        ui->currentVersionEdit->setText(mainQuery.value("current_version").toString());

        QString description = mainQuery.value("description").toString();
        ui->descriptionEdit->setPlainText(description);
    } else {
        qDebug() << "未找到板卡基本信息，板卡ID:" << boardId;
        return false;
    }

    // 查询设备详情信息
    QSqlQuery detailQuery(db);
    QString detailSql = QString("SELECT input_range, output_range, resolution, sampling_rate, accuracy, "
                                "input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption, "
                                "dimensions, weight, operating_temperature, storage_temperature, humidity, "
                                "driver_support, sdk_support, protocol_support, "
                                "certifications, standards, "
                                "technical_parameters, features, application_scenarios, notes "
                                "FROM board_jiguang_detail_table WHERE board_id = '%1'").arg(boardId);

    if (detailQuery.exec(detailSql) && detailQuery.next()) {
        ui->inputRangeEdit->setText(detailQuery.value("input_range").toString());
        ui->outputRangeEdit->setText(detailQuery.value("output_range").toString());
        ui->resolutionEdit->setText(detailQuery.value("resolution").toString());
        ui->samplingRateEdit->setText(detailQuery.value("sampling_rate").toString());
        ui->accuracyEdit->setText(detailQuery.value("accuracy").toString());
        ui->inputImpedanceEdit->setText(detailQuery.value("input_impedance").toString());
        ui->outputImpedanceEdit->setText(detailQuery.value("output_impedance").toString());
        ui->isolationVoltageEdit->setText(detailQuery.value("isolation_voltage").toString());
        ui->powerSupplyEdit->setText(detailQuery.value("power_supply").toString());
        ui->powerConsumptionEdit->setText(detailQuery.value("power_consumption").toString());
        ui->dimensionsEdit->setText(detailQuery.value("dimensions").toString());
        ui->weightEdit->setText(detailQuery.value("weight").toString());
        ui->operatingTemperatureEdit->setText(detailQuery.value("operating_temperature").toString());
        ui->driverSupportEdit->setPlainText(detailQuery.value("driver_support").toString());
        ui->sdkSupportEdit->setPlainText(detailQuery.value("sdk_support").toString());
        ui->technicalParametersEdit->setPlainText(detailQuery.value("technical_parameters").toString());
        ui->featuresEdit->setPlainText(detailQuery.value("features").toString());
        ui->applicationScenariosEdit->setPlainText(detailQuery.value("application_scenarios").toString());
    }

    return true;
}

QString Board_JiGuang_DeviceDetail::getImagePathFromDatabase(int imageIndex)
{
    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_DeviceDetail");
    if (!db.isOpen()) {
        return "";
    }

    QString fieldName = QString("image_path%1").arg(imageIndex);
    QSqlQuery query(db);
    QString sql = QString("SELECT %1 FROM board_jiguang_main_table WHERE board_id = '%2'").arg(fieldName).arg(boardId);

    if (query.exec(sql) && query.next()) {
        QString dbPath = query.value(0).toString();
        if (!dbPath.isEmpty()) {
            QString fullPath = QApplication::applicationDirPath() + dbPath;
            if (QFile::exists(fullPath)) {
                return fullPath;
            }
            if (QFile::exists(dbPath)) {
                return dbPath;
            }
        }
    }
    return "";
}

void Board_JiGuang_DeviceDetail::loadBoardImages()
{
    // 加载图片1
    if (!imagePath1.isEmpty() && QFile::exists(imagePath1)) {
        QPixmap pixmap(imagePath1);
        if (!pixmap.isNull()) {
            zoomableImageLabel1->setPixmap(pixmap);
        } else {
            createDefaultImage(zoomableImageLabel1, 1);
        }
    } else {
        createDefaultImage(zoomableImageLabel1, 1);
    }

    // 加载图片2
    if (!imagePath2.isEmpty() && QFile::exists(imagePath2)) {
        QPixmap pixmap(imagePath2);
        if (!pixmap.isNull()) {
            zoomableImageLabel2->setPixmap(pixmap);
        } else {
            createDefaultImage(zoomableImageLabel2, 2);
        }
    } else {
        createDefaultImage(zoomableImageLabel2, 2);
    }

    // 加载图片3
    if (!imagePath3.isEmpty() && QFile::exists(imagePath3)) {
        QPixmap pixmap(imagePath3);
        if (!pixmap.isNull()) {
            zoomableImageLabel3->setPixmap(pixmap);
        } else {
            createDefaultImage(zoomableImageLabel3, 3);
        }
    } else {
        createDefaultImage(zoomableImageLabel3, 3);
    }

    // 加载图片4
    if (!imagePath4.isEmpty() && QFile::exists(imagePath4)) {
        QPixmap pixmap(imagePath4);
        if (!pixmap.isNull()) {
            zoomableImageLabel4->setPixmap(pixmap);
        } else {
            createDefaultImage(zoomableImageLabel4, 4);
        }
    } else {
        createDefaultImage(zoomableImageLabel4, 4);
    }
}

void Board_JiGuang_DeviceDetail::createDefaultImage(ZoomableImageLabel *label, int index)
{
    QPixmap defaultPixmap(400, 300);
    defaultPixmap.fill(QColor(240, 240, 240));

    QPainter painter(&defaultPixmap);
    painter.setPen(QColor(100, 100, 100));
    painter.setFont(QFont("Microsoft YaHei", 12));
    painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                     QString("板卡图片 %1\n%2\n%3").arg(index).arg(channelType).arg(boardId));

    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));

    label->setPixmap(defaultPixmap);
}

void Board_JiGuang_DeviceDetail::onExportToWord()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出Word文档",
                                                    QApplication::applicationDirPath() + "/" + boardId + "_设备详情.doc",
                                                    "Word文档 (*.doc);;所有文件 (*.*)");

    if (fileName.isEmpty()) {
        return;
    }

    if (saveAsWord(fileName)) {
        QMessageBox::information(this, "导出成功",
                                 QString("Word文档已成功导出到:\n%1").arg(fileName));
    } else {
        QMessageBox::warning(this, "导出失败", "导出Word文档失败！");
    }
}

void Board_JiGuang_DeviceDetail::onExportToPDF()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出PDF文档",
                                                    QApplication::applicationDirPath() + "/" + boardId + "_设备详情.pdf",
                                                    "PDF文档 (*.pdf);;所有文件 (*.*)");

    if (fileName.isEmpty()) {
        return;
    }

    if (saveAsPDF(fileName)) {
        QMessageBox::information(this, "导出成功",
                                 QString("PDF文档已成功导出到:\n%1").arg(fileName));
    } else {
        QMessageBox::warning(this, "导出失败", "导出PDF文档失败！");
    }
}

// ============================================================================
// 【改进后的报告生成方法 - 包含所有详情信息和应用项目】
// ============================================================================
QString Board_JiGuang_DeviceDetail::generateReportContent()
{
    QString content;

    // -------------------------------------------------------------------------
    // CSS样式定义
    // -------------------------------------------------------------------------
    content += "<style>";
    content += "body { font-family: 'Microsoft YaHei', Arial, sans-serif; font-size: 12pt; line-height: 1.6; }";
    content += "h1 { font-size: 22pt; text-align: center; margin-bottom: 10px; color: #1a1a1a; }";
    content += "h2 { font-size: 18pt; text-align: center; margin-bottom: 20px; color: #333; }";
    content += "h3 { font-size: 14pt; margin-top: 25px; margin-bottom: 12px; color: #2c5aa0; border-bottom: 2px solid #2c5aa0; padding-bottom: 5px; }";
    content += "h4 { font-size: 12pt; margin-top: 15px; margin-bottom: 8px; color: #444; }";
    content += "table { width: 100%; border-collapse: collapse; margin: 10px 0; font-size: 11pt; }";
    content += "th { background-color: #2c5aa0; color: white; font-weight: bold; text-align: center; padding: 10px 8px; border: 1px solid #1e4080; }";
    content += "td { padding: 8px; border: 1px solid #ddd; text-align: left; vertical-align: top; }";
    content += "tr:nth-child(even) { background-color: #f9f9f9; }";
    content += "tr:hover { background-color: #f0f5ff; }";
    content += ".label-cell { width: 18%; background-color: #f5f7fa; font-weight: bold; color: #333; }";
    content += ".value-cell { width: 32%; }";
    content += ".description { border: 1px solid #ccc; padding: 15px; background-color: #fafafa; margin: 10px 0; font-size: 11pt; line-height: 1.8; border-radius: 4px; }";
    content += ".header-info { text-align: center; color: #666; margin-bottom: 25px; font-size: 10pt; }";
    content += ".section-divider { border-top: 1px dashed #ccc; margin: 30px 0; }";
    content += ".highlight { background-color: #fff3cd; padding: 2px 5px; border-radius: 3px; }";
    content += ".project-table th { background-color: #28a745; }";
    content += ".empty-note { color: #999; font-style: italic; text-align: center; padding: 20px; }";
    content += ".image-container { text-align: center; margin: 15px 0; }";
    content += ".image-caption { font-style: italic; color: #666; font-size: 10pt; margin-top: 5px; }";
    content += "</style>";

    // -------------------------------------------------------------------------
    // 文档标题
    // -------------------------------------------------------------------------
    content += "<h1>极光板卡设备详情报告</h1>";
    content += "<h2>" + boardId + " - " + channelType + "</h2>";
    content += "<div class='header-info'>";
    content += "生成时间: " + QDateTime::currentDateTime().toString("yyyy年MM月dd日 hh:mm:ss") + "<br>";
    content += "文档版本: " + ui->currentVersionEdit->text() + "</div>";
    content += "<hr style='border: 2px solid #2c5aa0;'>";

    // =========================================================================
    // 第一部分：基本信息
    // =========================================================================
    content += "<h3>一、基本信息</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>型号ID</td><td class='value-cell'><b>" + ui->boardIdEdit->text() + "</b></td>";
    content += "<td class='label-cell'>通道类型</td><td class='value-cell'>" + ui->channelTypeEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>通道数</td><td class='value-cell'>" + ui->channelCountEdit->text() + "</td>";
    content += "<td class='label-cell'>总线类型</td><td class='value-cell'>" + ui->busTypeEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>板卡类型</td><td class='value-cell'>" + ui->boardTypeEdit->text() + "</td>";
    content += "<td class='label-cell'>连接器类型</td><td class='value-cell'>" + ui->connectorTypeEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>成本</td><td class='value-cell'><span class='highlight'>￥" + ui->costEdit->text() + "</span></td>";
    content += "<td class='label-cell'>当前版本</td><td class='value-cell'>" + ui->currentVersionEdit->text() + "</td>";
    content += "</tr>";
    content += "</table>";

    // 功能描述
    content += "<h4>功能描述</h4>";
    QString description = ui->descriptionEdit->toPlainText();
    if (!description.isEmpty()) {
        content += "<div class='description'>" + description.replace("\n", "<br>") + "</div>";
    } else {
        content += "<div class='empty-note'>暂无功能描述</div>";
    }

    // =========================================================================
    // 第二部分：基本参数（性能参数）
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>二、基本参数</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>输入范围</td><td class='value-cell'>" + ui->inputRangeEdit->text() + "</td>";
    content += "<td class='label-cell'>输出范围</td><td class='value-cell'>" + ui->outputRangeEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>分辨率</td><td class='value-cell'>" + ui->resolutionEdit->text() + "</td>";
    content += "<td class='label-cell'>采样率</td><td class='value-cell'>" + ui->samplingRateEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>精度</td><td class='value-cell' colspan='3'>" + ui->accuracyEdit->text() + "</td>";
    content += "</tr>";
    content += "</table>";

    // =========================================================================
    // 第三部分：电气参数
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>三、电气参数</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>输入阻抗</td><td class='value-cell'>" + ui->inputImpedanceEdit->text() + "</td>";
    content += "<td class='label-cell'>输出阻抗</td><td class='value-cell'>" + ui->outputImpedanceEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>隔离电压</td><td class='value-cell'>" + ui->isolationVoltageEdit->text() + "</td>";
    content += "<td class='label-cell'>供电要求</td><td class='value-cell'>" + ui->powerSupplyEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>功耗</td><td class='value-cell' colspan='3'>" + ui->powerConsumptionEdit->text() + "</td>";
    content += "</tr>";
    content += "</table>";

    // =========================================================================
    // 第四部分：物理参数
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>四、物理参数</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>尺寸</td><td class='value-cell'>" + ui->dimensionsEdit->text() + "</td>";
    content += "<td class='label-cell'>重量</td><td class='value-cell'>" + ui->weightEdit->text() + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>工作温度</td><td class='value-cell'>" + ui->operatingTemperatureEdit->text() + "</td>";
    content += "<td class='label-cell'>存储温度</td><td class='value-cell'>" + getDetailFieldFromDB("storage_temperature") + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>湿度</td><td class='value-cell' colspan='3'>" + getDetailFieldFromDB("humidity") + "</td>";
    content += "</tr>";
    content += "</table>";

    // =========================================================================
    // 第五部分：软件支持
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>五、软件支持</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>驱动支持</td><td colspan='3'>" + ui->driverSupportEdit->toPlainText().replace("\n", "<br>") + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>SDK支持</td><td colspan='3'>" + ui->sdkSupportEdit->toPlainText().replace("\n", "<br>") + "</td>";
    content += "</tr>";
    content += "<tr>";
    content += "<td class='label-cell'>协议支持</td><td colspan='3'>" + getDetailFieldFromDB("protocol_support") + "</td>";
    content += "</tr>";
    content += "</table>";

    // =========================================================================
    // 第六部分：认证与标准
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>六、认证与标准</h3>";
    content += "<table>";
    content += "<tr>";
    content += "<td class='label-cell'>认证</td><td class='value-cell'>" + getDetailFieldFromDB("certifications") + "</td>";
    content += "<td class='label-cell'>符合标准</td><td class='value-cell'>" + getDetailFieldFromDB("standards") + "</td>";
    content += "</tr>";
    content += "</table>";

    // =========================================================================
    // 第七部分：其他信息
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>七、其他信息</h3>";

    // 技术参数
    content += "<h4>技术参数</h4>";
    QString techParams = ui->technicalParametersEdit->toPlainText();
    if (!techParams.isEmpty()) {
        content += "<div class='description'>" + techParams.replace("\n", "<br>") + "</div>";
    } else {
        content += "<div class='empty-note'>暂无其他技术参数</div>";
    }

    // 特点与优势
    content += "<h4>特点与优势</h4>";
    QString features = ui->featuresEdit->toPlainText();
    if (!features.isEmpty()) {
        content += "<div class='description'>" + features.replace("\n", "<br>") + "</div>";
    } else {
        content += "<div class='empty-note'>暂无特点与优势说明</div>";
    }

    // 应用场景
    content += "<h4>应用场景</h4>";
    QString appScenarios = ui->applicationScenariosEdit->toPlainText();
    if (!appScenarios.isEmpty()) {
        content += "<div class='description'>" + appScenarios.replace("\n", "<br>") + "</div>";
    } else {
        content += "<div class='empty-note'>暂无应用场景说明</div>";
    }

    // 备注说明
    QString notes = getDetailFieldFromDB("notes");
    if (!notes.isEmpty()) {
        content += "<h4>备注说明</h4>";
        content += "<div class='description'>" + notes.replace("\n", "<br>") + "</div>";
    }

    // =========================================================================
    // 第八部分：应用项目信息
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>八、应用项目</h3>";
    content += generateProjectTableContent();

    // =========================================================================
    // 第九部分：版本变更记录
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<h3>九、版本变更记录</h3>";
    content += generateChangeRecordContent();

    // =========================================================================
    // 文档尾部
    // =========================================================================
    content += "<div class='section-divider'></div>";
    content += "<div style='text-align: center; color: #999; font-size: 9pt; margin-top: 30px;'>";
    content += "--- 文档结束 ---<br>";
    content += "本文档由极光板卡信息管理系统自动生成";
    content += "</div>";

    return content;
}

// ============================================================================
// 【新增方法】从数据库获取详情表字段
// ============================================================================
QString Board_JiGuang_DeviceDetail::getDetailFieldFromDB(const QString &fieldName)
{
    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_DeviceDetail");
    if (!db.isOpen()) {
        return "";
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT %1 FROM board_jiguang_detail_table WHERE board_id = '%2'")
                      .arg(fieldName).arg(boardId);

    if (query.exec(sql) && query.next()) {
        return query.value(0).toString();
    }
    return "";
}

// ============================================================================
// 【新增方法】生成应用项目表格内容
// ============================================================================
QString Board_JiGuang_DeviceDetail::generateProjectTableContent()
{
    QString content;

    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_DeviceDetail");
    if (!db.isOpen()) {
        content += "<div class='empty-note'>数据库连接失败，无法获取项目信息</div>";
        return content;
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT project_id, project_name, project_code, project_description, "
                          "customer_name, project_location, start_date, end_date, budget, status, remarks "
                          "FROM board_jiguang_project_table WHERE board_id = '%1' "
                          "ORDER BY start_date DESC").arg(boardId);

    if (!query.exec(sql)) {
        qDebug() << "查询应用项目失败:" << query.lastError().text();
        content += "<div class='empty-note'>查询项目信息失败</div>";
        return content;
    }

    // 检查是否有数据
    int rowCount = 0;
    while (query.next()) {
        rowCount++;

        if (rowCount == 1) {
            // 第一条记录，开始创建表格
            content += "<table class='project-table'>";
            content += "<tr>";
            content += "<th>序号</th>";
            content += "<th>项目ID</th>";
            content += "<th>项目名称</th>";
            content += "<th>项目编号</th>";
            content += "<th>客户名称</th>";
            content += "<th>项目地点</th>";
            content += "<th>状态</th>";
            content += "</tr>";
        }

        content += "<tr>";
        content += "<td style='text-align:center;'>" + QString::number(rowCount) + "</td>";
        content += "<td>" + query.value("project_id").toString() + "</td>";
        content += "<td>" + query.value("project_name").toString() + "</td>";
        content += "<td>" + query.value("project_code").toString() + "</td>";
        content += "<td>" + query.value("customer_name").toString() + "</td>";
        content += "<td>" + query.value("project_location").toString() + "</td>";
        content += "<td style='text-align:center;'>" + query.value("status").toString() + "</td>";
        content += "</tr>";

        // 项目详情子行
        QString projectDesc = query.value("project_description").toString();
        QString startDate = query.value("start_date").toDate().toString("yyyy-MM-dd");
        QString endDate = query.value("end_date").toDate().toString("yyyy-MM-dd");
        double budget = query.value("budget").toDouble();
        QString remarks = query.value("remarks").toString();

        QString detailInfo;
        if (!projectDesc.isEmpty()) {
            detailInfo += "项目描述: " + projectDesc;
        }
        if (!startDate.isEmpty() && startDate != "0000-00-00") {
            if (!detailInfo.isEmpty()) detailInfo += " | ";
            detailInfo += "开始日期: " + startDate;
        }
        if (!endDate.isEmpty() && endDate != "0000-00-00") {
            if (!detailInfo.isEmpty()) detailInfo += " | ";
            detailInfo += "结束日期: " + endDate;
        }
        if (budget > 0) {
            if (!detailInfo.isEmpty()) detailInfo += " | ";
            detailInfo += QString("预算: ￥%1").arg(budget, 0, 'f', 2);
        }
        if (!remarks.isEmpty()) {
            if (!detailInfo.isEmpty()) detailInfo += " | ";
            detailInfo += "备注: " + remarks;
        }

        if (!detailInfo.isEmpty()) {
            content += "<tr style='background-color: #f5f5f5;'>";
            content += "<td colspan='7' style='font-size: 10pt; color: #666; padding-left: 30px;'>" + detailInfo + "</td>";
            content += "</tr>";
        }
    }

    if (rowCount > 0) {
        content += "</table>";
        content += QString("<div style='text-align: right; font-size: 10pt; color: #666; margin-top: 5px;'>共 %1 个应用项目</div>").arg(rowCount);
    } else {
        content += "<div class='empty-note'>暂无应用项目</div>";
    }

    return content;
}

// ============================================================================
// 【新增方法】生成版本变更记录内容
// ============================================================================
QString Board_JiGuang_DeviceDetail::generateChangeRecordContent()
{
    QString content;

    QSqlDatabase db = App_DBBase::getDatabase("Board_JiGuang_DeviceDetail");
    if (!db.isOpen()) {
        content += "<div class='empty-note'>数据库连接失败，无法获取变更记录</div>";
        return content;
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT version, change_date, change_content, change_author, change_type, remarks "
                          "FROM board_jiguang_change_record_table WHERE board_id = '%1' "
                          "ORDER BY change_date DESC, version DESC").arg(boardId);

    if (!query.exec(sql)) {
        qDebug() << "查询变更记录失败:" << query.lastError().text();
        content += "<div class='empty-note'>查询变更记录失败</div>";
        return content;
    }

    int rowCount = 0;
    while (query.next()) {
        rowCount++;

        if (rowCount == 1) {
            content += "<table>";
            content += "<tr>";
            content += "<th style='width:10%;'>版本</th>";
            content += "<th style='width:12%;'>日期</th>";
            content += "<th style='width:12%;'>类型</th>";
            content += "<th style='width:40%;'>更改内容</th>";
            content += "<th style='width:10%;'>更改人</th>";
            content += "<th style='width:16%;'>备注</th>";
            content += "</tr>";
        }

        content += "<tr>";
        content += "<td style='text-align:center;'>" + query.value("version").toString() + "</td>";
        content += "<td style='text-align:center;'>" + query.value("change_date").toDate().toString("yyyy-MM-dd") + "</td>";
        content += "<td style='text-align:center;'>" + query.value("change_type").toString() + "</td>";
        content += "<td>" + query.value("change_content").toString() + "</td>";
        content += "<td style='text-align:center;'>" + query.value("change_author").toString() + "</td>";
        content += "<td>" + query.value("remarks").toString() + "</td>";
        content += "</tr>";
    }

    if (rowCount > 0) {
        content += "</table>";
    } else {
        content += "<div class='empty-note'>暂无版本变更记录</div>";
    }

    return content;
}

QPixmap Board_JiGuang_DeviceDetail::getCurrentBoardImage()
{
    QString currentPath;
    switch (currentImageIndex) {
    case 0: currentPath = imagePath1; break;
    case 1: currentPath = imagePath2; break;
    case 2: currentPath = imagePath3; break;
    case 3: currentPath = imagePath4; break;
    default: currentPath = imagePath1; break;
    }

    if (!currentPath.isEmpty() && QFile::exists(currentPath)) {
        QPixmap pixmap(currentPath);
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }

    QPixmap defaultPixmap(400, 300);
    defaultPixmap.fill(QColor(240, 240, 240));

    QPainter painter(&defaultPixmap);
    painter.setPen(QColor(100, 100, 100));
    painter.setFont(QFont("Microsoft YaHei", 12));
    painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                     QString("板卡图片\n%1\n%2").arg(channelType).arg(boardId));

    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));

    return defaultPixmap;
}

// ============================================================================
// 【改进后的保存Word方法 - 包含所有图片】
// ============================================================================
bool Board_JiGuang_DeviceDetail::saveAsWord(const QString &fileName)
{
    try {
        QTextDocument document;

        QFont defaultFont("Microsoft YaHei", 10);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);

        // 移动到文档末尾
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        // 插入板卡图片标题
        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(14);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("十、板卡图片", titleFormat);
        cursor.insertBlock();
        cursor.insertBlock();

        // 依次插入所有有效的图片
        QStringList imagePaths = {imagePath1, imagePath2, imagePath3, imagePath4};
        QStringList imageNames = {"图片1 - 正面图", "图片2 - 背面图", "图片3 - 接口图", "图片4 - 安装示意图"};
        int insertedCount = 0;

        for (int i = 0; i < imagePaths.size(); ++i) {
            QString path = imagePaths[i];
            if (!path.isEmpty() && QFile::exists(path)) {
                QPixmap pixmap(path);
                if (!pixmap.isNull()) {
                    // 插入图片标题
                    QTextCharFormat captionFormat;
                    captionFormat.setFontWeight(QFont::Bold);
                    captionFormat.setFontPointSize(11);
                    cursor.insertText(imageNames[i], captionFormat);
                    cursor.insertBlock();

                    // 插入图片
                    QPixmap scaledImage = pixmap.scaled(480, 360, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    cursor.insertImage(scaledImage.toImage());
                    cursor.insertBlock();
                    cursor.insertBlock();
                    insertedCount++;
                }
            }
        }

        // 如果没有任何有效图片，插入默认占位图
        if (insertedCount == 0) {
            QPixmap defaultPixmap = getCurrentBoardImage();
            QPixmap scaledImage = defaultPixmap.scaled(480, 360, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            cursor.insertBlock();
            QTextCharFormat defaultCaptionFormat;
            defaultCaptionFormat.setFontItalic(true);
            defaultCaptionFormat.setFontPointSize(9);
            cursor.insertText("（暂无板卡实物图片）", defaultCaptionFormat);
        }

        // 保存文档
        QTextDocumentWriter writer(fileName);
        if (fileName.endsWith(".docx", Qt::CaseInsensitive)) {
            writer.setFormat("ODF");
        } else {
            writer.setFormat("HTML");
        }

        return writer.write(&document);
    }
    catch (...) {
        return false;
    }
}

// ============================================================================
// 【改进后的保存PDF方法 - 包含所有图片】
// ============================================================================
bool Board_JiGuang_DeviceDetail::saveAsPDF(const QString &fileName)
{
    try {
        QTextDocument document;

        QFont defaultFont("Microsoft YaHei", 11);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);

        // 移动到文档末尾
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        // 插入板卡图片标题
        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(14);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("十、板卡图片", titleFormat);
        cursor.insertBlock();
        cursor.insertBlock();

        // 依次插入所有有效的图片
        QStringList imagePaths = {imagePath1, imagePath2, imagePath3, imagePath4};
        QStringList imageNames = {"图片1 - 正面图", "图片2 - 背面图", "图片3 - 接口图", "图片4 - 安装示意图"};
        int insertedCount = 0;

        for (int i = 0; i < imagePaths.size(); ++i) {
            QString path = imagePaths[i];
            if (!path.isEmpty() && QFile::exists(path)) {
                QPixmap pixmap(path);
                if (!pixmap.isNull()) {
                    // 插入图片标题
                    QTextCharFormat captionFormat;
                    captionFormat.setFontWeight(QFont::Bold);
                    captionFormat.setFontPointSize(12);
                    cursor.insertText(imageNames[i], captionFormat);
                    cursor.insertBlock();

                    // 插入图片
                    QPixmap scaledImage = pixmap.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    cursor.insertImage(scaledImage.toImage());
                    cursor.insertBlock();
                    cursor.insertBlock();
                    insertedCount++;
                }
            }
        }

        // 如果没有任何有效图片，插入默认占位图
        if (insertedCount == 0) {
            QPixmap defaultPixmap = getCurrentBoardImage();
            QPixmap scaledImage = defaultPixmap.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            cursor.insertBlock();
            QTextCharFormat defaultCaptionFormat;
            defaultCaptionFormat.setFontItalic(true);
            defaultCaptionFormat.setFontPointSize(10);
            cursor.insertText("（暂无板卡实物图片）", defaultCaptionFormat);
        }

        // 导出PDF
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(20, 20, 20, 20));
        printer.setDocName(QString("%1_设备详情").arg(boardId));
        printer.setCreator("极光板卡信息管理系统");

        document.print(&printer);

        return true;
    }
    catch (const std::exception& e) {
        qDebug() << "PDF导出异常:" << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "PDF导出未知异常";
        return false;
    }
}
