#include "Cabinet_ProductDetail.h"
#include "ui_Cabinet_ProductDetail.h"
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

Cabinet_ProductDetail::Cabinet_ProductDetail(const QString &productId, const QString &productName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Cabinet_ProductDetail),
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

Cabinet_ProductDetail::~Cabinet_ProductDetail()
{
    delete model;
    delete ui;
}

void Cabinet_ProductDetail::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);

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

    ui->productIdEdit->setReadOnly(true);
    ui->productNameEdit->setReadOnly(true);
    ui->authorEdit->setReadOnly(true);
    ui->companyEdit->setReadOnly(true);
    ui->createTimeEdit->setReadOnly(true);
    ui->cabinetTypeEdit->setReadOnly(true);
    ui->descriptionEdit->setReadOnly(true);
    ui->currentVersionEdit->setReadOnly(true);
}

void Cabinet_ProductDetail::setupImageControls()
{
    // 创建工具栏
    QToolBar *imageToolBar = new QToolBar(this);
    imageToolBar->setIconSize(QSize(16, 16));

    // 添加控制按钮
    QAction *zoomInAction = imageToolBar->addAction("放大");
    QAction *zoomOutAction = imageToolBar->addAction("缩小");
    QAction *resetZoomAction = imageToolBar->addAction("重置");
    QAction *fitToWindowAction = imageToolBar->addAction("适应窗口");

    // 添加分隔符
    imageToolBar->addSeparator();

    // 添加使用说明
    QAction *helpAction = imageToolBar->addAction("使用说明: 滚轮缩放, 拖动查看");
    helpAction->setEnabled(false);

    // 连接信号槽
    connect(zoomInAction, &QAction::triggered, this, &Cabinet_ProductDetail::onZoomInClicked);
    connect(zoomOutAction, &QAction::triggered, this, &Cabinet_ProductDetail::onZoomOutClicked);
    connect(resetZoomAction, &QAction::triggered, this, &Cabinet_ProductDetail::onResetZoomClicked);
    connect(fitToWindowAction, &QAction::triggered, this, &Cabinet_ProductDetail::onFitToWindowClicked);

    // 将工具栏添加到图片组框的布局中
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(ui->imageGroupBox->layout());
    if (layout) {
        layout->insertWidget(0, imageToolBar);
    }
}

void Cabinet_ProductDetail::setupExportControls()
{
    // 创建导出工具栏
    QToolBar *exportToolBar = new QToolBar(this);
    exportToolBar->setIconSize(QSize(16, 16));

    // 添加导出按钮
    QAction *exportWordAction = exportToolBar->addAction("导出Word");
    QAction *exportPDFAction = exportToolBar->addAction("导出PDF");

    // 连接信号槽
    connect(exportWordAction, &QAction::triggered, this, &Cabinet_ProductDetail::onExportToWord);
    connect(exportPDFAction, &QAction::triggered, this, &Cabinet_ProductDetail::onExportToPDF);

    // 将导出工具栏添加到主布局中
    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, exportToolBar);
    }
}

void Cabinet_ProductDetail::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = {"序号", "版本号", "更改日期", "更改内容", "更改人"};
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    ui->tableView->setColumnWidth(0, 60);
    ui->tableView->setColumnWidth(1, 80);
    ui->tableView->setColumnWidth(2, 100);
    ui->tableView->setColumnWidth(3, 400);
    ui->tableView->setColumnWidth(4, 100);
}

bool Cabinet_ProductDetail::loadDataFromDatabase()
{
    // 使用与主界面相同的数据库连接
    QSqlDatabase db = App_DBBase::getDatabase("Composition_Cabinet");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return false;
        }
    }

    // 首先获取图片路径
    imagePath = getImagePathFromDatabase();

    // 查询产品基本信息
    QSqlQuery mainQuery(db);
    QString mainSql = QString("SELECT product_name, author, company, create_time, cabinet_type, description, current_version "
                              "FROM cabinet_main_table WHERE product_id = '%1'").arg(productId);

    if (!mainQuery.exec(mainSql)) {
        qDebug() << "查询产品基本信息失败:" << mainQuery.lastError().text();
        return false;
    }

    if (mainQuery.next()) {
        ui->productIdEdit->setText(productId);
        ui->productNameEdit->setText(mainQuery.value("product_name").toString());
        ui->authorEdit->setText(mainQuery.value("author").toString());
        ui->companyEdit->setText(mainQuery.value("company").toString());
        ui->createTimeEdit->setText(mainQuery.value("create_time").toDateTime().toString("yyyy-MM-dd"));
        ui->cabinetTypeEdit->setText(mainQuery.value("cabinet_type").toString());
        ui->currentVersionEdit->setText(mainQuery.value("current_version").toString());

        QString description = mainQuery.value("description").toString();
        ui->descriptionEdit->setPlainText(description);
    } else {
        qDebug() << "未找到产品基本信息，产品ID:" << productId;
        return false;
    }

    // 查询产品详情信息
    QSqlQuery detailQuery(db);
    QString detailSql = QString("SELECT technical_parameters, design_features, application_scenarios, "
                                "maintenance_info, safety_requirements, installation_guide, operation_manual "
                                "FROM cabinet_detail_table WHERE product_id = '%1'").arg(productId);

    if (detailQuery.exec(detailSql) && detailQuery.next()) {
        QString detailDescription = ui->descriptionEdit->toPlainText();
        if (!detailQuery.value("technical_parameters").toString().isEmpty()) {
            detailDescription += "\n\n技术参数:\n" + detailQuery.value("technical_parameters").toString();
        }
        if (!detailQuery.value("design_features").toString().isEmpty()) {
            detailDescription += "\n\n设计特点:\n" + detailQuery.value("design_features").toString();
        }
        ui->descriptionEdit->setPlainText(detailDescription);
    }

    // 查询更改记录
    QSqlQuery changeQuery(db);
    QString changeSql = QString("SELECT version, change_date, change_content, change_author, change_type "
                                "FROM cabinet_change_record_table WHERE product_id = '%1' "
                                "ORDER BY change_date DESC").arg(productId);

    if (!changeQuery.exec(changeSql)) {
        qDebug() << "查询更改记录失败:" << changeQuery.lastError().text();
        // 不返回false，因为基本信息已经加载成功
    } else {
        int row = 0;
        while (changeQuery.next()) {
            model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
            model->setItem(row, 1, new QStandardItem(changeQuery.value("version").toString()));
            model->setItem(row, 2, new QStandardItem(changeQuery.value("change_date").toDate().toString("yyyy-MM-dd")));
            model->setItem(row, 3, new QStandardItem(changeQuery.value("change_content").toString()));
            model->setItem(row, 4, new QStandardItem(changeQuery.value("change_author").toString()));

            for (int col = 0; col < model->columnCount(); ++col) {
                QStandardItem *item = model->item(row, col);
                if (item) {
                    if (col == 0 || col == 1 || col == 4) {
                        item->setTextAlignment(Qt::AlignCenter);
                    } else {
                        item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                    }
                }
            }
            row++;
        }

        if (row == 0) {
            qDebug() << "数据库中无更改记录";
        }
    }

    return true;
}

QString Cabinet_ProductDetail::getImagePathFromDatabase()
{
    // 使用与主界面相同的数据库连接
    QSqlDatabase db = App_DBBase::getDatabase("Composition_Cabinet");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return "";
        }
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT image_path FROM cabinet_main_table WHERE product_id = '%1'").arg(productId);

    if (!query.exec(sql)) {
        qDebug() << "查询产品图片路径失败:" << query.lastError().text();
        return "";
    }

    if (!query.next()) {
        qDebug() << "未找到产品图片路径，产品ID:" << productId;
        return "";
    }

    QString dbImagePath = query.value("image_path").toString();

    if (!dbImagePath.isEmpty()) {
        // 将数据库中的相对路径转换为绝对路径
        QString fullPath = QApplication::applicationDirPath() + dbImagePath;

        // 检查文件是否存在
        if (QFile::exists(fullPath)) {
            qDebug() << "找到数据库图片路径:" << fullPath;
            return fullPath;
        } else {
            qDebug() << "数据库中的图片文件不存在:" << fullPath;
        }
    }

    return "";
}

QString Cabinet_ProductDetail::findImageFromOtherLocations()
{
    // 首先尝试从 images 目录查找
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按产品ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(productId, Qt::CaseInsensitive) == 0) {
                QString foundPath = imagesDir.absoluteFilePath(file);
                qDebug() << "在images目录找到匹配图片:" << foundPath;
                return foundPath;
            }
        }

        // 尝试按产品ID包含匹配
        for (const QString &file : files) {
            if (file.contains(productId, Qt::CaseInsensitive)) {
                QString foundPath = imagesDir.absoluteFilePath(file);
                qDebug() << "在images目录找到包含产品ID的图片:" << foundPath;
                return foundPath;
            }
        }

        // 尝试按产品名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(productName, Qt::CaseInsensitive)) {
                QString foundPath = imagesDir.absoluteFilePath(file);
                qDebug() << "在images目录找到包含产品名称的图片:" << foundPath;
                return foundPath;
            }
        }

        // 如果还没找到，使用任意一张图片
        if (!files.isEmpty()) {
            QString foundPath = imagesDir.absoluteFilePath(files.first());
            qDebug() << "在images目录使用任意图片:" << foundPath;
            return foundPath;
        }
    }

    // 如果 images 目录没有找到，尝试从 bin 目录查找（作为备用）
    QString binPath = QApplication::applicationDirPath();
    QDir binDir(binPath);

    if (binDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = binDir.entryList(imageFilters, QDir::Files);

        // 尝试按产品ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(productId, Qt::CaseInsensitive) == 0) {
                QString foundPath = binDir.absoluteFilePath(file);
                qDebug() << "在bin目录找到匹配图片:" << foundPath;
                return foundPath;
            }
        }

        // 尝试按产品ID包含匹配
        for (const QString &file : files) {
            if (file.contains(productId, Qt::CaseInsensitive)) {
                QString foundPath = binDir.absoluteFilePath(file);
                qDebug() << "在bin目录找到包含产品ID的图片:" << foundPath;
                return foundPath;
            }
        }

        // 尝试按产品名称匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(productName, Qt::CaseInsensitive)) {
                QString foundPath = binDir.absoluteFilePath(file);
                qDebug() << "在bin目录找到包含产品名称的图片:" << foundPath;
                return foundPath;
            }
        }

        // 如果还没找到，使用任意一张图片
        if (!files.isEmpty()) {
            QString foundPath = binDir.absoluteFilePath(files.first());
            qDebug() << "在bin目录使用任意图片:" << foundPath;
            return foundPath;
        }
    }

    qDebug() << "在所有位置都未找到图片文件";
    return "";
}

void Cabinet_ProductDetail::loadProductImage()
{
    // 如果数据库路径无效，尝试从其他位置查找图片
    if (imagePath.isEmpty()) {
        imagePath = findImageFromOtherLocations();
    }

    if (!imagePath.isEmpty() && QFile::exists(imagePath)) {
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            // 设置图片到自定义标签
            zoomableImageLabel->setPixmap(pixmap);
            zoomableImageLabel->fitToWindow(); // 初始时适应窗口
            qDebug() << "成功加载图片:" << imagePath;
            return;
        } else {
            qDebug() << "图片文件损坏:" << imagePath;
        }
    } else {
        qDebug() << "图片路径无效或文件不存在:" << imagePath;
    }

    // 如果所有方法都失败，创建默认图片
    createDefaultImage();
}

void Cabinet_ProductDetail::createDefaultImage()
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

    // 设置默认图片到自定义标签
    zoomableImageLabel->setPixmap(defaultPixmap);
    zoomableImageLabel->fitToWindow();

    qDebug() << "使用默认图片";
}

// 图片控制槽函数
void Cabinet_ProductDetail::onZoomInClicked()
{
    zoomableImageLabel->zoomIn();
}

void Cabinet_ProductDetail::onZoomOutClicked()
{
    zoomableImageLabel->zoomOut();
}

void Cabinet_ProductDetail::onResetZoomClicked()
{
    zoomableImageLabel->resetZoom();
}

void Cabinet_ProductDetail::onFitToWindowClicked()
{
    zoomableImageLabel->fitToWindow();
}

// 导出功能实现
void Cabinet_ProductDetail::onExportToWord()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出Word文档",
                                                    QString("%1_产品详情").arg(productName),
                                                    "Word文档 (*.doc *.docx)");
    if (fileName.isEmpty()) {
        return;
    }

    // 确保文件扩展名
    if (!fileName.endsWith(".doc", Qt::CaseInsensitive) &&
        !fileName.endsWith(".docx", Qt::CaseInsensitive)) {
        fileName += ".doc";
    }

    if (saveAsWord(fileName)) {
        QMessageBox::information(this, "导出成功", "Word文档导出成功！");
    } else {
        QMessageBox::warning(this, "导出失败", "Word文档导出失败！");
    }
}

void Cabinet_ProductDetail::onExportToPDF()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出PDF文档",
                                                    QString("%1_产品详情").arg(productName),
                                                    "PDF文档 (*.pdf)");
    if (fileName.isEmpty()) {
        return;
    }

    // 确保文件扩展名
    if (!fileName.endsWith(".pdf", Qt::CaseInsensitive)) {
        fileName += ".pdf";
    }

    if (saveAsPDF(fileName)) {
        QMessageBox::information(this, "导出成功", "PDF文档导出成功！");
    } else {
        QMessageBox::warning(this, "导出失败", "PDF文档导出失败！");
    }
}

QString Cabinet_ProductDetail::generateReportContent()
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
    content += ".image-section { text-align: center; margin: 20px 0; }";
    content += ".image-caption { font-style: italic; color: #666; margin-top: 10px; }";
    content += "</style>";

    // 添加报告标题（如果需要在PDF中显示大标题，可以在这里添加）
    // content += "<h1>产品详情报告</h1>";
    content += "<h2>" + productName + "</h2>";
    content += "<div class='header-info'>生成时间: " +
               QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") + "</div>";
    content += "<hr>";

    // 添加基本信息
    content += "<h3>基本信息</h3>";
    content += "<table>";
    content += "<tr><td width='20%'><b>产品ID</b></td><td>" + ui->productIdEdit->text() + "</td></tr>";
    content += "<tr><td><b>产品名称</b></td><td>" + ui->productNameEdit->text() + "</td></tr>";
    content += "<tr><td><b>作者</b></td><td>" + ui->authorEdit->text() + "</td></tr>";
    content += "<tr><td><b>定制公司</b></td><td>" + ui->companyEdit->text() + "</td></tr>";
    content += "<tr><td><b>创建时间</b></td><td>" + ui->createTimeEdit->text() + "</td></tr>";
    content += "<tr><td><b>机柜类型</b></td><td>" + ui->cabinetTypeEdit->text() + "</td></tr>";
    content += "<tr><td><b>当前版本</b></td><td>" + ui->currentVersionEdit->text() + "</td></tr>";
    content += "</table>";

    // 添加产品描述
    content += "<h3>产品描述</h3>";
    content += "<div class='description'>" +
               ui->descriptionEdit->toPlainText().replace("\n", "<br>") + "</div>";

    // 添加更改记录
    content += "<h3>更改记录</h3>";
    if (model->rowCount() > 0) {
        content += "<table>";
        content += "<tr><th width='8%'>序号</th><th width='12%'>版本号</th><th width='15%'>更改日期</th><th>更改内容</th><th width='12%'>更改人</th></tr>";

        for (int row = 0; row < model->rowCount(); ++row) {
            content += "<tr>";
            for (int col = 0; col < model->columnCount(); ++col) {
                QStandardItem *item = model->item(row, col);
                if (item) {
                    content += "<td>" + item->text() + "</td>";
                } else {
                    content += "<td></td>";
                }
            }
            content += "</tr>";
        }
        content += "</table>";
    } else {
        content += "<p><i>暂无更改记录</i></p>";
    }

    return content;
}

QPixmap Cabinet_ProductDetail::getCurrentProductImage()
{
    // 获取当前显示的图片
    if (!imagePath.isEmpty() && QFile::exists(imagePath)) {
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }

    // 如果图片不存在，创建默认图片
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

bool Cabinet_ProductDetail::saveAsWord(const QString &fileName)
{
    try {
        QTextDocument document;

        // 设置文档默认字体
        QFont defaultFont("Microsoft YaHei", 10);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        // 创建文本光标
        QTextCursor cursor(&document);

        // 在文档末尾添加图片
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        // 插入图片标题
        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(12);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("产品图片:", titleFormat);
        cursor.insertBlock();

        // 插入图片
        QPixmap productImage = getCurrentProductImage();
        if (!productImage.isNull()) {
            // 调整图片大小以适应文档
            QPixmap scaledImage = productImage.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            // 添加图片说明
            cursor.insertBlock();
            QTextCharFormat captionFormat;
            captionFormat.setFontItalic(true);
            captionFormat.setFontPointSize(9);
            cursor.insertText("产品示意图", captionFormat);
        }

        // 保存为Word文档
        QTextDocumentWriter writer(fileName);
        if (fileName.endsWith(".docx", Qt::CaseInsensitive)) {
            writer.setFormat("ODF"); // 对于.docx格式使用ODF
        } else {
            writer.setFormat("HTML"); // 对于.doc格式使用HTML（兼容性较好）
        }

        return writer.write(&document);
    }
    catch (...) {
        return false;
    }
}

bool Cabinet_ProductDetail::saveAsPDF(const QString &fileName)
{
    try {
        QTextDocument document;

        // 设置文档默认字体 - PDF需要更大的字体
        QFont defaultFont("Microsoft YaHei", 11);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        // 创建文本光标
        QTextCursor cursor(&document);

        // 在文档末尾添加图片
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        // 插入图片标题
        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(14);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("产品图片:", titleFormat);
        cursor.insertBlock();

        // 插入图片
        QPixmap productImage = getCurrentProductImage();
        if (!productImage.isNull()) {
            // 调整图片大小以适应PDF
            QPixmap scaledImage = productImage.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());

            // 添加图片说明
            cursor.insertBlock();
            QTextCharFormat captionFormat;
            captionFormat.setFontItalic(true);
            captionFormat.setFontPointSize(10);
            cursor.insertText("产品示意图", captionFormat);
        }

        // 创建打印机并设置PDF输出
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(20, 20, 20, 20)); // 增加页边距
        printer.setDocName(QString("%1_产品详情").arg(productName));

        // 设置PDF元数据 - 使用兼容的方式
        printer.setCreator("机柜信息管理系统");
        // 移除不兼容的 setTitle 方法

        // 打印文档到PDF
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
