#include "Integration_ProductDetail.h"
#include "ui_Integration_ProductDetail.h"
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

Integration_ProductDetail::Integration_ProductDetail(const QString &productId, const QString &productName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Integration_ProductDetail),
    productId(productId),
    productName(productName)
{
    ui->setupUi(this);

    setWindowTitle(QString("产品详情 - %1 (%2)").arg(productName).arg(productId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();

    if (!loadDataFromDatabase()) {
        qDebug() << "数据库加载失败，使用默认界面";
    }

    loadProductImage();
}

Integration_ProductDetail::~Integration_ProductDetail()
{
    delete ui;
}

void Integration_ProductDetail::initForm()
{
    resize(1200, 800);

    // 创建自定义图片标签
    zoomableImageLabel = new ZoomableImageLabel(this);
    zoomableImageLabel->setMinimumSize(300, 200);

    // 设置图片控制界面
    setupImageControls();

    // 设置导出控制界面
    setupExportControls();

    // 将自定义图片标签添加到 imageContainer 中
    QVBoxLayout *imageLayout = new QVBoxLayout(ui->imageContainer);
    imageLayout->setContentsMargins(0, 0, 0, 0);
    imageLayout->addWidget(zoomableImageLabel);
    ui->imageContainer->setLayout(imageLayout);

    // 设置只读
    ui->productIdEdit->setReadOnly(true);
    ui->productNameEdit->setReadOnly(true);
    ui->companyEdit->setReadOnly(true);
    ui->createTimeEdit->setReadOnly(true);
    ui->integrationModelEdit->setReadOnly(true);
    ui->descriptionEdit->setReadOnly(true);
    ui->currentVersionEdit->setReadOnly(true);
}

void Integration_ProductDetail::setupImageControls()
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
    connect(zoomInAction, &QAction::triggered, this, &Integration_ProductDetail::onZoomInClicked);
    connect(zoomOutAction, &QAction::triggered, this, &Integration_ProductDetail::onZoomOutClicked);
    connect(resetZoomAction, &QAction::triggered, this, &Integration_ProductDetail::onResetZoomClicked);
    connect(fitToWindowAction, &QAction::triggered, this, &Integration_ProductDetail::onFitToWindowClicked);

    // 将工具栏添加到图片组框的布局中
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(ui->imageGroupBox->layout());
    if (layout) {
        layout->insertWidget(0, imageToolBar);
    }
}

void Integration_ProductDetail::setupExportControls()
{
    // 创建导出工具栏
    QToolBar *exportToolBar = new QToolBar(this);
    exportToolBar->setIconSize(QSize(16, 16));

    // 添加导出按钮
    QAction *exportWordAction = exportToolBar->addAction("导出Word");
    QAction *exportPDFAction = exportToolBar->addAction("导出PDF");

    // 连接信号槽
    connect(exportWordAction, &QAction::triggered, this, &Integration_ProductDetail::onExportToWord);
    connect(exportPDFAction, &QAction::triggered, this, &Integration_ProductDetail::onExportToPDF);

    // 将导出工具栏添加到主布局中
    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, exportToolBar);
    }
}

void Integration_ProductDetail::initData()
{
    // 初始化数据（如有需要）
}

bool Integration_ProductDetail::loadDataFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Composition_Integration");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return false;
        }
    }

    // 获取图片路径
    imagePath = getImagePathFromDatabase();

    // 查询产品基本信息
    QSqlQuery mainQuery(db);
    QString mainSql = QString("SELECT product_name, company, create_time, integration_model, description, current_version "
                              "FROM integration_main_table WHERE product_id = '%1'").arg(productId);

    if (!mainQuery.exec(mainSql)) {
        qDebug() << "查询产品基本信息失败:" << mainQuery.lastError().text();
        return false;
    }

    if (mainQuery.next()) {
        ui->productIdEdit->setText(productId);
        ui->productNameEdit->setText(mainQuery.value("product_name").toString());
        ui->companyEdit->setText(mainQuery.value("company").toString());
        ui->createTimeEdit->setText(mainQuery.value("create_time").toDateTime().toString("yyyy-MM-dd"));
        ui->integrationModelEdit->setText(mainQuery.value("integration_model").toString());
        ui->currentVersionEdit->setText(mainQuery.value("current_version").toString());

        QString description = mainQuery.value("description").toString();
        ui->descriptionEdit->setPlainText(description);
    } else {
        qDebug() << "未找到产品基本信息，产品ID:" << productId;
        return false;
    }

    // 查询产品详情信息
    QSqlQuery detailQuery(db);
    QString detailSql = QString("SELECT hardware_config, software_config, interface_types, protection_level, "
                                "operating_temperature, operating_humidity, power_requirements, weight_dimensions, "
                                "display_spec, touch_type, battery_info "
                                "FROM integration_detail_table WHERE product_id = '%1'").arg(productId);

    if (detailQuery.exec(detailSql) && detailQuery.next()) {
        ui->hardwareConfigEdit->setPlainText(detailQuery.value("hardware_config").toString());
        ui->softwareConfigEdit->setPlainText(detailQuery.value("software_config").toString());
        ui->interfaceTypesEdit->setText(detailQuery.value("interface_types").toString());
        ui->protectionLevelEdit->setText(detailQuery.value("protection_level").toString());
        ui->operatingTemperatureEdit->setText(detailQuery.value("operating_temperature").toString());
        ui->operatingHumidityEdit->setText(detailQuery.value("operating_humidity").toString());
        ui->powerRequirementsEdit->setPlainText(detailQuery.value("power_requirements").toString());
        ui->weightDimensionsEdit->setPlainText(detailQuery.value("weight_dimensions").toString());
        ui->displaySpecEdit->setPlainText(detailQuery.value("display_spec").toString());
        ui->touchTypeEdit->setText(detailQuery.value("touch_type").toString());
        ui->batteryInfoEdit->setPlainText(detailQuery.value("battery_info").toString());
    }

    return true;
}

QString Integration_ProductDetail::getImagePathFromDatabase()
{
    QSqlDatabase db = App_DBBase::getDatabase("Composition_Integration");
    if (!db.isOpen()) {
        return "";
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT image_path FROM integration_main_table WHERE product_id = '%1'").arg(productId);

    if (query.exec(sql) && query.next()) {
        QString dbPath = query.value("image_path").toString();
        if (!dbPath.isEmpty()) {
            QString fullPath = QApplication::applicationDirPath() + dbPath;
            if (QFile::exists(fullPath)) {
                return fullPath;
            }
        }
    }

    return findImageFromOtherLocations();
}

QString Integration_ProductDetail::findImageFromOtherLocations()
{
    // 尝试从 images 目录查找
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按产品ID匹配
        for (const QString &file : files) {
            if (file.contains(productId, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按产品名称匹配
        for (const QString &file : files) {
            if (file.contains(productName, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }
    }

    return "";
}

void Integration_ProductDetail::loadProductImage()
{
    if (!imagePath.isEmpty() && QFile::exists(imagePath)) {
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            // ZoomableImageLabel::setPixmap() 会自动存储原始图片并调用resetZoom()
            zoomableImageLabel->setPixmap(pixmap);
            return;
        }
    }

    createDefaultImage();
}

void Integration_ProductDetail::createDefaultImage()
{
    QPixmap defaultPixmap(400, 300);
    defaultPixmap.fill(QColor(240, 240, 240));

    QPainter painter(&defaultPixmap);
    painter.setPen(QColor(100, 100, 100));
    painter.setFont(QFont("Microsoft YaHei", 12));
    painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                     QString("产品图片\n%1\n%2").arg(productName).arg(productId));

    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));

    // ZoomableImageLabel::setPixmap() 会自动处理缩放和显示
    zoomableImageLabel->setPixmap(defaultPixmap);
}

void Integration_ProductDetail::onZoomInClicked()
{
    zoomableImageLabel->zoomIn();
}

void Integration_ProductDetail::onZoomOutClicked()
{
    zoomableImageLabel->zoomOut();
}

void Integration_ProductDetail::onResetZoomClicked()
{
    zoomableImageLabel->resetZoom();
}

void Integration_ProductDetail::onFitToWindowClicked()
{
    zoomableImageLabel->fitToWindow();
}

void Integration_ProductDetail::onExportToWord()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出Word文档",
                                                    QApplication::applicationDirPath() + "/" + productName + "_产品详情.doc",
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

void Integration_ProductDetail::onExportToPDF()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出PDF文档",
                                                    QApplication::applicationDirPath() + "/" + productName + "_产品详情.pdf",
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

QString Integration_ProductDetail::generateReportContent()
{
    QString content;

    // 添加CSS样式
    content += "<style>";
    content += "body { font-family: 'Microsoft YaHei', Arial, sans-serif; font-size: 12pt; line-height: 1.5; }";
    content += "h1 { font-size: 20pt; text-align: center; margin-bottom: 10px; }";
    content += "h2 { font-size: 16pt; text-align: center; margin-bottom: 20px; color: #333; }";
    content += "h3 { font-size: 14pt; margin-top: 20px; margin-bottom: 10px; color: #444; border-bottom: 1px solid #ccc; padding-bottom: 5px; }";
    content += "table { width: 100%; border-collapse: collapse; margin: 10px 0; font-size: 11pt; }";
    content += "th { background-color: #f2f2f2; font-weight: bold; text-align: center; padding: 8px; border: 1px solid #ddd; }";
    content += "td { padding: 8px; border: 1px solid #ddd; text-align: left; }";
    content += ".description { border: 1px solid #ccc; padding: 15px; background-color: #f9f9f9; margin: 10px 0; font-size: 11pt; line-height: 1.6; }";
    content += ".header-info { text-align: center; color: #666; margin-bottom: 20px; font-size: 10pt; }";
    content += "</style>";

    content += "<h2>" + productName + "</h2>";
    content += "<div class='header-info'>生成时间: " +
               QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") + "</div>";
    content += "<hr>";

    // 基本信息
    content += "<h3>基本信息</h3>";
    content += "<table>";
    content += "<tr><td width='20%'><b>产品ID</b></td><td>" + ui->productIdEdit->text() + "</td></tr>";
    content += "<tr><td><b>产品名称</b></td><td>" + ui->productNameEdit->text() + "</td></tr>";
    content += "<tr><td><b>定制公司</b></td><td>" + ui->companyEdit->text() + "</td></tr>";
    content += "<tr><td><b>创建时间</b></td><td>" + ui->createTimeEdit->text() + "</td></tr>";
    content += "<tr><td><b>一体机型号</b></td><td>" + ui->integrationModelEdit->text() + "</td></tr>";
    content += "<tr><td><b>当前版本</b></td><td>" + ui->currentVersionEdit->text() + "</td></tr>";
    content += "</table>";

    // 产品描述
    content += "<h3>产品描述</h3>";
    content += "<div class='description'>" +
               ui->descriptionEdit->toPlainText().replace("\n", "<br>") + "</div>";

    // 技术参数
    content += "<h3>技术参数</h3>";
    content += "<table>";
    content += "<tr><td width='20%'><b>硬件配置</b></td><td>" + ui->hardwareConfigEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "<tr><td><b>软件配置</b></td><td>" + ui->softwareConfigEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "<tr><td><b>接口类型</b></td><td>" + ui->interfaceTypesEdit->text() + "</td></tr>";
    content += "<tr><td><b>防护等级</b></td><td>" + ui->protectionLevelEdit->text() + "</td></tr>";
    content += "<tr><td><b>工作温度</b></td><td>" + ui->operatingTemperatureEdit->text() + "</td></tr>";
    content += "<tr><td><b>工作湿度</b></td><td>" + ui->operatingHumidityEdit->text() + "</td></tr>";
    content += "<tr><td><b>电源要求</b></td><td>" + ui->powerRequirementsEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "<tr><td><b>重量尺寸</b></td><td>" + ui->weightDimensionsEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "<tr><td><b>显示屏规格</b></td><td>" + ui->displaySpecEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "<tr><td><b>触摸类型</b></td><td>" + ui->touchTypeEdit->text() + "</td></tr>";
    content += "<tr><td><b>电池信息</b></td><td>" + ui->batteryInfoEdit->toPlainText().replace("\n", "<br>") + "</td></tr>";
    content += "</table>";

    return content;
}

QPixmap Integration_ProductDetail::getCurrentProductImage()
{
    if (!imagePath.isEmpty() && QFile::exists(imagePath)) {
        QPixmap pixmap(imagePath);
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
                     QString("产品图片\n%1\n%2").arg(productName).arg(productId));

    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));

    return defaultPixmap;
}

bool Integration_ProductDetail::saveAsWord(const QString &fileName)
{
    try {
        QTextDocument document;

        QFont defaultFont("Microsoft YaHei", 10);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);

        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(12);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("产品图片:", titleFormat);
        cursor.insertBlock();

        QPixmap productImage = getCurrentProductImage();
        if (!productImage.isNull()) {
            QPixmap scaledImage = productImage.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            cursor.insertBlock();
            QTextCharFormat captionFormat;
            captionFormat.setFontItalic(true);
            captionFormat.setFontPointSize(9);
            cursor.insertText("产品示意图", captionFormat);
        }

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

bool Integration_ProductDetail::saveAsPDF(const QString &fileName)
{
    try {
        QTextDocument document;

        QFont defaultFont("Microsoft YaHei", 11);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);

        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(14);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("产品图片:", titleFormat);
        cursor.insertBlock();

        QPixmap productImage = getCurrentProductImage();
        if (!productImage.isNull()) {
            QPixmap scaledImage = productImage.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            cursor.insertBlock();
            QTextCharFormat captionFormat;
            captionFormat.setFontItalic(true);
            captionFormat.setFontPointSize(10);
            cursor.insertText("产品示意图", captionFormat);
        }

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(20, 20, 20, 20));
        printer.setDocName(QString("%1_产品详情").arg(productName));
        printer.setCreator("便携一体机信息管理系统");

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
