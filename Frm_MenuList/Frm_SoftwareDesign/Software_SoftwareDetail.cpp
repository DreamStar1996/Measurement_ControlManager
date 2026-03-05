#include "Software_SoftwareDetail.h"
#include "ui_Software_SoftwareDetail.h"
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
#include <QWheelEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QStandardPaths>

// ==================== Software_SoftwareDetail 实现 ====================

Software_SoftwareDetail::Software_SoftwareDetail(const QString &softwareId, const QString &softwareName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Software_SoftwareDetail),
    model(nullptr),
    softwareId(softwareId),
    softwareName(softwareName),
    zoomableImageLabel(nullptr),
    currentImageIndex(0)
{
    ui->setupUi(this);

    setWindowTitle(QString::fromUtf8("软件详情 - %1 (%2)").arg(softwareName).arg(softwareId));
    setAttribute(Qt::WA_DeleteOnClose);

    initDatabase();
    initForm();
    initData();

    if (!loadDataFromDatabase()) {
        qDebug() << "数据库加载失败，使用默认界面";
    }

    loadProductImages();
}

Software_SoftwareDetail::~Software_SoftwareDetail()
{
    delete model;
    delete ui;
}

void Software_SoftwareDetail::initDatabase()
{
    db = App_DBBase::getDatabase("Software_SoftwareDetail");
    if (!db.open()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接失败"));
    }
}

void Software_SoftwareDetail::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(30);

    resize(1200, 800);

    // 创建自定义图片标签
    zoomableImageLabel = new ZoomableImageLabel(this);
    zoomableImageLabel->setMinimumSize(400, 300);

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
    ui->softwareIdEdit->setReadOnly(true);
    ui->softwareNameEdit->setReadOnly(true);
    ui->authorEdit->setReadOnly(true);
    ui->compilerEnvEdit->setReadOnly(true);
    ui->softwareTypeEdit->setReadOnly(true);
    ui->currentVersionEdit->setReadOnly(true);
    ui->descriptionEdit->setReadOnly(true);
}

void Software_SoftwareDetail::setupImageControls()
{
    // 创建图片工具栏
    QToolBar *imageToolBar = new QToolBar(this);
    imageToolBar->setIconSize(QSize(16, 16));

    // 图片导航按钮
    QAction *prevAction = imageToolBar->addAction(QString::fromUtf8("◀ 上一张"));
    QAction *nextAction = imageToolBar->addAction(QString::fromUtf8("下一张 ▶"));
    imageToolBar->addSeparator();

    // 图片管理按钮
    QAction *addAction = imageToolBar->addAction(QString::fromUtf8("添加图片"));
    QAction *deleteAction = imageToolBar->addAction(QString::fromUtf8("删除图片"));
    imageToolBar->addSeparator();

    // 缩放按钮
    QAction *zoomInAction = imageToolBar->addAction(QString::fromUtf8("放大"));
    QAction *zoomOutAction = imageToolBar->addAction(QString::fromUtf8("缩小"));
    QAction *resetZoomAction = imageToolBar->addAction(QString::fromUtf8("重置"));
    QAction *fitToWindowAction = imageToolBar->addAction(QString::fromUtf8("适应窗口"));

    // 添加分隔符和使用说明
    imageToolBar->addSeparator();
    QAction *helpAction = imageToolBar->addAction(QString::fromUtf8("提示: 滚轮缩放, 拖动查看"));
    helpAction->setEnabled(false);

    // 连接信号槽
    connect(prevAction, &QAction::triggered, this, &Software_SoftwareDetail::onPrevImageClicked);
    connect(nextAction, &QAction::triggered, this, &Software_SoftwareDetail::onNextImageClicked);
    connect(addAction, &QAction::triggered, this, &Software_SoftwareDetail::onAddImageClicked);
    connect(deleteAction, &QAction::triggered, this, &Software_SoftwareDetail::onDeleteImageClicked);
    connect(zoomInAction, &QAction::triggered, this, &Software_SoftwareDetail::onZoomInClicked);
    connect(zoomOutAction, &QAction::triggered, this, &Software_SoftwareDetail::onZoomOutClicked);
    connect(resetZoomAction, &QAction::triggered, this, &Software_SoftwareDetail::onResetZoomClicked);
    connect(fitToWindowAction, &QAction::triggered, this, &Software_SoftwareDetail::onFitToWindowClicked);

    // 将工具栏添加到图片组框的布局中
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(ui->imageGroupBox->layout());
    if (layout) {
        layout->insertWidget(0, imageToolBar);
    }
}

void Software_SoftwareDetail::setupExportControls()
{
    // 创建导出工具栏
    QToolBar *exportToolBar = new QToolBar(this);
    exportToolBar->setIconSize(QSize(16, 16));

    // 添加导出按钮
    QAction *exportWordAction = exportToolBar->addAction(QString::fromUtf8("导出Word"));
    QAction *exportPDFAction = exportToolBar->addAction(QString::fromUtf8("导出PDF"));

    // 连接信号槽
    connect(exportWordAction, &QAction::triggered, this, &Software_SoftwareDetail::onExportToWord);
    connect(exportPDFAction, &QAction::triggered, this, &Software_SoftwareDetail::onExportToPDF);

    // 将导出工具栏添加到主布局中
    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, exportToolBar);
    }
}

void Software_SoftwareDetail::initData()
{
    model = new QStandardItemModel(this);
    QStringList headers = {QString::fromUtf8("序号"), QString::fromUtf8("版本号"), 
                           QString::fromUtf8("更改日期"), QString::fromUtf8("更改内容"), 
                           QString::fromUtf8("更改人")};
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    ui->tableView->setColumnWidth(0, 60);
    ui->tableView->setColumnWidth(1, 80);
    ui->tableView->setColumnWidth(2, 100);
    ui->tableView->setColumnWidth(3, 400);
    ui->tableView->setColumnWidth(4, 100);
}

bool Software_SoftwareDetail::loadDataFromDatabase()
{
    if (!checkDatabaseConnection()) return false;

    // 查询软件基本信息
    QSqlQuery mainQuery(db);
    QString mainSql = QString("SELECT software_name, author, compiler_env, software_type, "
                              "description, current_version, exe_path, launch_type "
                              "FROM software_main_table WHERE software_id = '%1'").arg(softwareId);

    if (!mainQuery.exec(mainSql)) {
        qDebug() << "查询软件基本信息失败:" << mainQuery.lastError().text();
        return false;
    }

    if (mainQuery.next()) {
        ui->softwareIdEdit->setText(softwareId);
        ui->softwareNameEdit->setText(mainQuery.value("software_name").toString());
        ui->authorEdit->setText(mainQuery.value("author").toString());
        ui->compilerEnvEdit->setText(mainQuery.value("compiler_env").toString());
        ui->softwareTypeEdit->setText(mainQuery.value("software_type").toString());
        ui->currentVersionEdit->setText(mainQuery.value("current_version").toString());

        QString description = mainQuery.value("description").toString();
        ui->descriptionEdit->setPlainText(description);
    } else {
        qDebug() << "未找到软件基本信息，软件ID:" << softwareId;
        return false;
    }

    // 查询软件详情信息
    QSqlQuery detailQuery(db);
    QString detailSql = QString("SELECT technical_parameters, design_features, application_scenarios, "
                                "maintenance_info, safety_requirements, installation_guide, "
                                "operation_manual, dependencies, known_issues "
                                "FROM software_detail_table WHERE software_id = '%1'").arg(softwareId);

    if (detailQuery.exec(detailSql) && detailQuery.next()) {
        QString detailDescription = ui->descriptionEdit->toPlainText();
        
        if (!detailQuery.value("technical_parameters").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【技术参数】\n") + detailQuery.value("technical_parameters").toString();
        }
        if (!detailQuery.value("design_features").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【设计特点】\n") + detailQuery.value("design_features").toString();
        }
        if (!detailQuery.value("application_scenarios").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【应用场景】\n") + detailQuery.value("application_scenarios").toString();
        }
        if (!detailQuery.value("installation_guide").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【安装指南】\n") + detailQuery.value("installation_guide").toString();
        }
        if (!detailQuery.value("operation_manual").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【操作手册】\n") + detailQuery.value("operation_manual").toString();
        }
        if (!detailQuery.value("dependencies").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【依赖项】\n") + detailQuery.value("dependencies").toString();
        }
        if (!detailQuery.value("known_issues").toString().isEmpty()) {
            detailDescription += QString::fromUtf8("\n\n【已知问题】\n") + detailQuery.value("known_issues").toString();
        }
        
        ui->descriptionEdit->setPlainText(detailDescription);
    }

    // 查询更改记录
    QSqlQuery changeQuery(db);
    QString changeSql = QString("SELECT version, change_date, change_content, change_author, change_type "
                                "FROM software_change_record_table WHERE software_id = '%1' "
                                "ORDER BY change_date DESC").arg(softwareId);

    if (!changeQuery.exec(changeSql)) {
        qDebug() << "查询更改记录失败:" << changeQuery.lastError().text();
    } else {
        int row = 0;
        while (changeQuery.next()) {
            model->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
            model->setItem(row, 1, new QStandardItem(changeQuery.value("version").toString()));
            model->setItem(row, 2, new QStandardItem(changeQuery.value("change_date").toString()));
            model->setItem(row, 3, new QStandardItem(changeQuery.value("change_content").toString()));
            model->setItem(row, 4, new QStandardItem(changeQuery.value("change_author").toString()));

            for (int col = 0; col < model->columnCount(); ++col) {
                QStandardItem *item = model->item(row, col);
                if (item) {
                    if (col == 0 || col == 1 || col == 2) {
                        item->setTextAlignment(Qt::AlignCenter);
                    } else {
                        item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                    }
                }
            }
            row++;
        }
    }

    return true;
}

void Software_SoftwareDetail::loadProductImages()
{
    imagePaths = getAllImagePaths();
    currentImageIndex = 0;
    updateImageDisplay();
    updateImageNavigator();
}

QStringList Software_SoftwareDetail::getAllImagePaths()
{
    QStringList paths;

    // 1. 从主表获取主图片
    QSqlQuery query(db);
    query.prepare("SELECT image_path FROM software_main_table WHERE software_id = ?");
    query.addBindValue(softwareId);
    if (query.exec() && query.next()) {
        QString mainImagePath = query.value(0).toString();
        if (!mainImagePath.isEmpty()) {
            QString fullPath = mainImagePath;
            if (!QFileInfo(fullPath).isAbsolute()) {
                fullPath = QApplication::applicationDirPath() + mainImagePath;
            }
            if (QFile::exists(fullPath)) {
                paths.append(fullPath);
            }
        }
    }

    // 2. 从图片表获取所有图片
    query.prepare("SELECT image_path FROM software_image_table WHERE software_id = ? ORDER BY sort_order");
    query.addBindValue(softwareId);
    if (query.exec()) {
        while (query.next()) {
            QString imagePath = query.value(0).toString();
            if (!imagePath.isEmpty()) {
                QString fullPath = imagePath;
                if (!QFileInfo(fullPath).isAbsolute()) {
                    fullPath = QApplication::applicationDirPath() + imagePath;
                }
                if (QFile::exists(fullPath) && !paths.contains(fullPath)) {
                    paths.append(fullPath);
                }
            }
        }
    }

    // 3. 如果没有图片，尝试从images目录查找
    if (paths.isEmpty()) {
        QString imagesPath = QApplication::applicationDirPath() + "/images";
        QDir imagesDir(imagesPath);
        if (imagesDir.exists()) {
            QStringList filters;
            filters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";
            QStringList files = imagesDir.entryList(filters, QDir::Files);
            
            for (const QString &file : files) {
                QString fileBase = QFileInfo(file).completeBaseName();
                if (fileBase.contains(softwareId, Qt::CaseInsensitive) ||
                    fileBase.contains(softwareName, Qt::CaseInsensitive)) {
                    paths.append(imagesDir.absoluteFilePath(file));
                }
            }
        }
    }

    return paths;
}

void Software_SoftwareDetail::updateImageDisplay()
{
    if (imagePaths.isEmpty()) {
        // 创建默认图片
        QPixmap defaultPixmap(400, 300);
        defaultPixmap.fill(QColor(240, 240, 240));
        
        QPainter painter(&defaultPixmap);
        painter.setPen(QColor(100, 100, 100));
        painter.setFont(QFont("Microsoft YaHei", 12));
        painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                         QString::fromUtf8("暂无图片\n\n%1\n%2\n\n点击\"添加图片\"按钮添加").arg(softwareName).arg(softwareId));
        painter.setPen(QColor(200, 200, 200));
        painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));
        
        zoomableImageLabel->setPixmap(defaultPixmap);
    } else {
        if (currentImageIndex < 0) currentImageIndex = 0;
        if (currentImageIndex >= imagePaths.size()) currentImageIndex = imagePaths.size() - 1;
        
        QString imagePath = imagePaths.at(currentImageIndex);
        QPixmap pixmap(imagePath);
        
        if (!pixmap.isNull()) {
            zoomableImageLabel->setPixmap(pixmap);
        } else {
            QPixmap errorPixmap(400, 300);
            errorPixmap.fill(QColor(255, 240, 240));
            QPainter painter(&errorPixmap);
            painter.setPen(Qt::red);
            painter.drawText(errorPixmap.rect(), Qt::AlignCenter,
                             QString::fromUtf8("图片加载失败\n%1").arg(imagePath));
            zoomableImageLabel->setPixmap(errorPixmap);
        }
    }
}

void Software_SoftwareDetail::updateImageNavigator()
{
    if (imagePaths.isEmpty()) {
        ui->imageIndexLabel->setText(QString::fromUtf8("暂无图片"));
    } else {
        ui->imageIndexLabel->setText(QString::fromUtf8("第 %1 / %2 张").arg(currentImageIndex + 1).arg(imagePaths.size()));
    }
}

// ==================== 图片控制槽函数 ====================

void Software_SoftwareDetail::onPrevImageClicked()
{
    if (imagePaths.isEmpty()) return;
    currentImageIndex--;
    if (currentImageIndex < 0) currentImageIndex = imagePaths.size() - 1;
    updateImageDisplay();
    updateImageNavigator();
}

void Software_SoftwareDetail::onNextImageClicked()
{
    if (imagePaths.isEmpty()) return;
    currentImageIndex++;
    if (currentImageIndex >= imagePaths.size()) currentImageIndex = 0;
    updateImageDisplay();
    updateImageNavigator();
}

void Software_SoftwareDetail::onAddImageClicked()
{
    QStringList fileNames = QFileDialog::getOpenFileNames(this,
        QString::fromUtf8("选择图片文件"),
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        QString::fromUtf8("图片文件 (*.png *.jpg *.jpeg *.bmp *.gif);;所有文件 (*)"));

    if (fileNames.isEmpty()) return;

    if (!checkDatabaseConnection()) return;

    QSqlQuery query(db);
    int addedCount = 0;

    for (const QString &fileName : fileNames) {
        // 复制图片到应用目录
        QString destDir = QApplication::applicationDirPath() + "/images/" + softwareId;
        QDir().mkpath(destDir);
        
        QString destFileName = destDir + "/" + QFileInfo(fileName).fileName();
        
        // 如果目标文件已存在，添加时间戳
        if (QFile::exists(destFileName)) {
            QString baseName = QFileInfo(fileName).completeBaseName();
            QString suffix = QFileInfo(fileName).suffix();
            destFileName = destDir + "/" + baseName + "_" + 
                           QDateTime::currentDateTime().toString("yyyyMMddhhmmss") + "." + suffix;
        }

        if (QFile::copy(fileName, destFileName)) {
            // 计算相对路径
            QString relativePath = "/images/" + softwareId + "/" + QFileInfo(destFileName).fileName();
            
            // 获取当前最大排序号
            int maxSort = 0;
            query.prepare("SELECT MAX(sort_order) FROM software_image_table WHERE software_id = ?");
            query.addBindValue(softwareId);
            if (query.exec() && query.next()) {
                maxSort = query.value(0).toInt();
            }

            // 插入数据库
            query.prepare("INSERT INTO software_image_table (software_id, image_path, image_description, sort_order) "
                          "VALUES (?, ?, ?, ?)");
            query.addBindValue(softwareId);
            query.addBindValue(relativePath);
            query.addBindValue(QFileInfo(fileName).fileName());
            query.addBindValue(maxSort + 1);

            if (query.exec()) {
                addedCount++;
            }
        }
    }

    if (addedCount > 0) {
        showInfoMessage(QString::fromUtf8("添加成功"), 
                        QString::fromUtf8("成功添加 %1 张图片").arg(addedCount));
        loadProductImages();
        currentImageIndex = imagePaths.size() - 1; // 跳到最后一张新添加的图片
        updateImageDisplay();
        updateImageNavigator();
    } else {
        showErrorMessage(QString::fromUtf8("添加失败"), QString::fromUtf8("图片添加失败"));
    }
}

void Software_SoftwareDetail::onDeleteImageClicked()
{
    if (imagePaths.isEmpty()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("暂无图片可删除"));
        return;
    }

    if (QMessageBox::question(this, QString::fromUtf8("确认删除"),
        QString::fromUtf8("确定要删除当前显示的图片吗？"),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    QString currentPath = imagePaths.at(currentImageIndex);
    
    // 从数据库删除
    QSqlQuery query(db);
    query.prepare("DELETE FROM software_image_table WHERE software_id = ? AND image_path LIKE ?");
    query.addBindValue(softwareId);
    query.addBindValue("%" + QFileInfo(currentPath).fileName());
    query.exec();

    // 从列表中删除
    imagePaths.removeAt(currentImageIndex);
    
    if (currentImageIndex >= imagePaths.size() && currentImageIndex > 0) {
        currentImageIndex--;
    }

    updateImageDisplay();
    updateImageNavigator();
    showInfoMessage(QString::fromUtf8("删除成功"), QString::fromUtf8("图片已删除"));
}

void Software_SoftwareDetail::onZoomInClicked()
{
    if (zoomableImageLabel) zoomableImageLabel->zoomIn();
}

void Software_SoftwareDetail::onZoomOutClicked()
{
    if (zoomableImageLabel) zoomableImageLabel->zoomOut();
}

void Software_SoftwareDetail::onResetZoomClicked()
{
    if (zoomableImageLabel) zoomableImageLabel->resetZoom();
}

void Software_SoftwareDetail::onFitToWindowClicked()
{
    if (zoomableImageLabel) zoomableImageLabel->fitToWindow();
}

// ==================== 导出功能 ====================

void Software_SoftwareDetail::onExportToWord()
{
    QString defaultName = QString::fromUtf8("%1_软件详情.doc").arg(softwareName);
    QString fileName = QFileDialog::getSaveFileName(this,
        QString::fromUtf8("导出Word文档"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
        QString::fromUtf8("Word文档 (*.doc);;所有文件 (*)"));

    if (fileName.isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (saveAsWord(fileName)) {
        showInfoMessage(QString::fromUtf8("导出成功"), 
                        QString::fromUtf8("Word文档已保存到:\n%1").arg(fileName));
    } else {
        showErrorMessage(QString::fromUtf8("导出失败"), QString::fromUtf8("Word文档导出失败"));
    }

    QApplication::restoreOverrideCursor();
}

void Software_SoftwareDetail::onExportToPDF()
{
    QString defaultName = QString::fromUtf8("%1_软件详情.pdf").arg(softwareName);
    QString fileName = QFileDialog::getSaveFileName(this,
        QString::fromUtf8("导出PDF文档"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
        QString::fromUtf8("PDF文档 (*.pdf);;所有文件 (*)"));

    if (fileName.isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);

    if (saveAsPDF(fileName)) {
        showInfoMessage(QString::fromUtf8("导出成功"), 
                        QString::fromUtf8("PDF文档已保存到:\n%1").arg(fileName));
    } else {
        showErrorMessage(QString::fromUtf8("导出失败"), QString::fromUtf8("PDF文档导出失败"));
    }

    QApplication::restoreOverrideCursor();
}

QString Software_SoftwareDetail::generateReportContent()
{
    QString content;

    // CSS样式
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

    // 标题
    content += QString::fromUtf8("<h2>%1</h2>").arg(softwareName);
    content += QString::fromUtf8("<div class='header-info'>生成时间: %1</div>")
               .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    content += "<hr>";

    // 基本信息表格
    content += QString::fromUtf8("<h3>基本信息</h3>");
    content += "<table>";
    content += QString::fromUtf8("<tr><td width='20%'><b>软件ID</b></td><td>%1</td></tr>").arg(ui->softwareIdEdit->text());
    content += QString::fromUtf8("<tr><td><b>软件名称</b></td><td>%1</td></tr>").arg(ui->softwareNameEdit->text());
    content += QString::fromUtf8("<tr><td><b>作者</b></td><td>%1</td></tr>").arg(ui->authorEdit->text());
    content += QString::fromUtf8("<tr><td><b>编译器环境</b></td><td>%1</td></tr>").arg(ui->compilerEnvEdit->text());
    content += QString::fromUtf8("<tr><td><b>软件类型</b></td><td>%1</td></tr>").arg(ui->softwareTypeEdit->text());
    content += QString::fromUtf8("<tr><td><b>当前版本</b></td><td>%1</td></tr>").arg(ui->currentVersionEdit->text());
    content += "</table>";

    // 软件描述
    content += QString::fromUtf8("<h3>软件描述</h3>");
    content += "<div class='description'>" +
               ui->descriptionEdit->toPlainText().replace("\n", "<br>") + "</div>";

    // 更改记录
    content += QString::fromUtf8("<h3>更改记录</h3>");
    if (model->rowCount() > 0) {
        content += "<table>";
        content += QString::fromUtf8("<tr><th width='8%'>序号</th><th width='12%'>版本号</th><th width='15%'>更改日期</th><th>更改内容</th><th width='12%'>更改人</th></tr>");

        for (int row = 0; row < model->rowCount(); ++row) {
            content += "<tr>";
            for (int col = 0; col < model->columnCount(); ++col) {
                QStandardItem *item = model->item(row, col);
                content += "<td>" + (item ? item->text() : "") + "</td>";
            }
            content += "</tr>";
        }
        content += "</table>";
    } else {
        content += QString::fromUtf8("<p><i>暂无更改记录</i></p>");
    }

    return content;
}

QPixmap Software_SoftwareDetail::getCurrentProductImage()
{
    if (!imagePaths.isEmpty() && currentImageIndex < imagePaths.size()) {
        QPixmap pixmap(imagePaths.at(currentImageIndex));
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }

    // 创建默认图片
    QPixmap defaultPixmap(400, 300);
    defaultPixmap.fill(QColor(240, 240, 240));

    QPainter painter(&defaultPixmap);
    painter.setPen(QColor(100, 100, 100));
    painter.setFont(QFont("Microsoft YaHei", 12));
    painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                     QString::fromUtf8("软件截图\n%1\n%2").arg(softwareName).arg(softwareId));
    painter.setPen(QColor(200, 200, 200));
    painter.drawRect(defaultPixmap.rect().adjusted(0, 0, -1, -1));

    return defaultPixmap;
}

bool Software_SoftwareDetail::saveAsWord(const QString &fileName)
{
    try {
        QTextDocument document;
        QFont defaultFont("Microsoft YaHei", 10);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);

        // 添加所有图片
        if (!imagePaths.isEmpty()) {
            cursor.insertBlock();
            cursor.insertBlock();

            QTextCharFormat titleFormat;
            titleFormat.setFontPointSize(12);
            titleFormat.setFontWeight(QFont::Bold);
            cursor.insertText(QString::fromUtf8("软件截图 (共%1张):").arg(imagePaths.size()), titleFormat);

            for (int i = 0; i < imagePaths.size(); ++i) {
                cursor.insertBlock();
                cursor.insertBlock();

                QPixmap pixmap(imagePaths.at(i));
                if (!pixmap.isNull()) {
                    QPixmap scaled = pixmap.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    cursor.insertImage(scaled.toImage());

                    cursor.insertBlock();
                    QTextCharFormat captionFormat;
                    captionFormat.setFontItalic(true);
                    captionFormat.setFontPointSize(9);
                    cursor.insertText(QString::fromUtf8("图片 %1: %2").arg(i + 1).arg(QFileInfo(imagePaths.at(i)).fileName()), captionFormat);
                }
            }
        }

        QTextDocumentWriter writer(fileName);
        writer.setFormat("HTML");
        return writer.write(&document);
    }
    catch (...) {
        return false;
    }
}

bool Software_SoftwareDetail::saveAsPDF(const QString &fileName)
{
    try {
        QTextDocument document;
        QFont defaultFont("Microsoft YaHei", 11);
        document.setDefaultFont(defaultFont);

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);

        // 添加所有图片
        if (!imagePaths.isEmpty()) {
            cursor.insertBlock();
            cursor.insertBlock();

            QTextCharFormat titleFormat;
            titleFormat.setFontPointSize(14);
            titleFormat.setFontWeight(QFont::Bold);
            cursor.insertText(QString::fromUtf8("软件截图 (共%1张):").arg(imagePaths.size()), titleFormat);

            for (int i = 0; i < imagePaths.size(); ++i) {
                cursor.insertBlock();
                cursor.insertBlock();

                QPixmap pixmap(imagePaths.at(i));
                if (!pixmap.isNull()) {
                    QPixmap scaled = pixmap.scaled(500, 375, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    cursor.insertImage(scaled.toImage());

                    cursor.insertBlock();
                    QTextCharFormat captionFormat;
                    captionFormat.setFontItalic(true);
                    captionFormat.setFontPointSize(10);
                    cursor.insertText(QString::fromUtf8("图片 %1: %2").arg(i + 1).arg(QFileInfo(imagePaths.at(i)).fileName()), captionFormat);
                }
            }
        }

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(20, 20, 20, 20));
        printer.setDocName(QString::fromUtf8("%1_软件详情").arg(softwareName));
        printer.setCreator(QString::fromUtf8("软件表格显示模块"));

        document.print(&printer);
        return true;
    }
    catch (...) {
        return false;
    }
}

// ==================== 辅助方法 ====================

bool Software_SoftwareDetail::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接已断开"));
            return false;
        }
    }
    return true;
}

void Software_SoftwareDetail::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Software_SoftwareDetail::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}
