#include "UpperLower_DetailDialog.h"
#include "ui_UpperLower_DetailDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QDir>
#include <QApplication>
#include <QFileInfo>
#include <QPainter>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVBoxLayout>
#include <QToolBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextDocument>
#include <QTextCursor>
#include <QPrinter>
#include <QTextDocumentWriter>
#include <QDateTime>

UpperLower_DetailDialog::UpperLower_DetailDialog(const QString &principleId, const QString &principleName, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UpperLower_DetailDialog),
    principleId(principleId),
    principleName(principleName)
{
    ui->setupUi(this);
    setWindowTitle(QString("原理详情 - %1 (%2)").arg(principleName).arg(principleId));
    setAttribute(Qt::WA_DeleteOnClose);

    initForm();
    initData();

    if (!loadDataFromDatabase()) {
        qDebug() << "数据库加载失败";
    }

    loadPrincipleImage();
}

UpperLower_DetailDialog::~UpperLower_DetailDialog()
{
    delete workflowModel;
    delete changeRecordModel;
    delete ui;
}

void UpperLower_DetailDialog::initForm()
{
    ui->workflowTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->workflowTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->workflowTableView->setAlternatingRowColors(true);
    ui->workflowTableView->horizontalHeader()->setStretchLastSection(true);
    ui->workflowTableView->verticalHeader()->setDefaultSectionSize(35);
    ui->workflowTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->changeRecordTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->changeRecordTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->changeRecordTableView->setAlternatingRowColors(true);
    ui->changeRecordTableView->horizontalHeader()->setStretchLastSection(true);
    ui->changeRecordTableView->verticalHeader()->setDefaultSectionSize(30);
    ui->changeRecordTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    resize(1300, 900);

    zoomableImageLabel = new ZoomableImageLabel(this);
    zoomableImageLabel->setMinimumSize(400, 300);

    setupImageControls();
    setupExportControls();

    QVBoxLayout *imageLayout = new QVBoxLayout(ui->imageContainer);
    imageLayout->setContentsMargins(0, 0, 0, 0);
    imageLayout->addWidget(zoomableImageLabel);
    ui->imageContainer->setLayout(imageLayout);

    ui->principleIdEdit->setReadOnly(true);
    ui->principleNameEdit->setReadOnly(true);
    ui->companyEdit->setReadOnly(true);
    ui->createTimeEdit->setReadOnly(true);
    ui->principleTypeEdit->setReadOnly(true);
    ui->authorEdit->setReadOnly(true);
    ui->currentVersionEdit->setReadOnly(true);
    ui->descriptionEdit->setReadOnly(true);
}

void UpperLower_DetailDialog::setupImageControls()
{
    QToolBar *toolBar = new QToolBar(this);
    toolBar->setIconSize(QSize(16, 16));

    QAction *zoomInAction = toolBar->addAction("放大");
    QAction *zoomOutAction = toolBar->addAction("缩小");
    QAction *resetAction = toolBar->addAction("重置");
    QAction *fitAction = toolBar->addAction("适应窗口");

    connect(zoomInAction, &QAction::triggered, this, &UpperLower_DetailDialog::onZoomInClicked);
    connect(zoomOutAction, &QAction::triggered, this, &UpperLower_DetailDialog::onZoomOutClicked);
    connect(resetAction, &QAction::triggered, this, &UpperLower_DetailDialog::onResetZoomClicked);
    connect(fitAction, &QAction::triggered, this, &UpperLower_DetailDialog::onFitToWindowClicked);

    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(ui->imageGroupBox->layout());
    if (layout) {
        layout->insertWidget(0, toolBar);
    }
}

void UpperLower_DetailDialog::setupExportControls()
{
    QToolBar *exportToolBar = new QToolBar(this);
    exportToolBar->setIconSize(QSize(16, 16));

    QAction *exportWordAction = exportToolBar->addAction("导出Word");
    QAction *exportPDFAction = exportToolBar->addAction("导出PDF");

    connect(exportWordAction, &QAction::triggered, this, &UpperLower_DetailDialog::onExportToWord);
    connect(exportPDFAction, &QAction::triggered, this, &UpperLower_DetailDialog::onExportToPDF);

    QVBoxLayout *mainLayout = qobject_cast<QVBoxLayout*>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, exportToolBar);
    }
}

void UpperLower_DetailDialog::initData()
{
    workflowModel = new QStandardItemModel(this);
    QStringList workflowHeaders = {"步骤", "流程阶段", "功能描述", "执行主体", "关键数据/信号", "目标模块/接口"};
    workflowModel->setHorizontalHeaderLabels(workflowHeaders);
    ui->workflowTableView->setModel(workflowModel);

    ui->workflowTableView->setColumnWidth(0, 60);
    ui->workflowTableView->setColumnWidth(1, 120);
    ui->workflowTableView->setColumnWidth(2, 200);
    ui->workflowTableView->setColumnWidth(3, 100);
    ui->workflowTableView->setColumnWidth(4, 150);
    ui->workflowTableView->setColumnWidth(5, 150);

    changeRecordModel = new QStandardItemModel(this);
    QStringList changeHeaders = {"序号", "版本号", "更改日期", "更改内容", "更改人", "更改类型"};
    changeRecordModel->setHorizontalHeaderLabels(changeHeaders);
    ui->changeRecordTableView->setModel(changeRecordModel);

    ui->changeRecordTableView->setColumnWidth(0, 50);
    ui->changeRecordTableView->setColumnWidth(1, 80);
    ui->changeRecordTableView->setColumnWidth(2, 100);
    ui->changeRecordTableView->setColumnWidth(3, 300);
    ui->changeRecordTableView->setColumnWidth(4, 80);
    ui->changeRecordTableView->setColumnWidth(5, 100);
}

bool UpperLower_DetailDialog::loadDataFromDatabase()
{
    // 使用与主界面相同的数据库连接名
    QSqlDatabase db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return false;
        }
    }

    imagePath = getImagePathFromDatabase();

    QSqlQuery mainQuery(db);
    QString mainSql = QString("SELECT principle_name, company, create_time, principle_type, "
                              "principle_description, author, current_version "
                              "FROM upperlower_main_table WHERE principle_id = '%1'").arg(principleId);

    if (!mainQuery.exec(mainSql)) {
        qDebug() << "查询原理基本信息失败:" << mainQuery.lastError().text();
        return false;
    }

    if (mainQuery.next()) {
        ui->principleIdEdit->setText(principleId);
        ui->principleNameEdit->setText(mainQuery.value("principle_name").toString());
        ui->companyEdit->setText(mainQuery.value("company").toString());
        ui->createTimeEdit->setText(mainQuery.value("create_time").toDateTime().toString("yyyy-MM-dd"));
        ui->principleTypeEdit->setText(mainQuery.value("principle_type").toString());
        ui->authorEdit->setText(mainQuery.value("author").toString());
        ui->currentVersionEdit->setText(mainQuery.value("current_version").toString());
        ui->descriptionEdit->setPlainText(mainQuery.value("principle_description").toString());
    } else {
        return false;
    }

    loadWorkflowData();
    loadChangeRecordData();

    return true;
}

void UpperLower_DetailDialog::loadWorkflowData()
{
    // 使用与主界面相同的数据库连接名
    QSqlDatabase db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return;
        }
    }

    QSqlQuery query(db);

    // upperlower_workflow_table 没有 status 字段，不要加 AND status = 1
    QString sql = QString("SELECT step_number, process_stage, function_description, "
                          "execution_subject, key_data_signals, target_module_interface "
                          "FROM upperlower_workflow_table WHERE principle_id = '%1' "
                          "ORDER BY step_number").arg(principleId);

    if (!query.exec(sql)) {
        qDebug() << "查询工作流程失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        workflowModel->setItem(row, 0, new QStandardItem(query.value("step_number").toString()));
        workflowModel->setItem(row, 1, new QStandardItem(query.value("process_stage").toString()));
        workflowModel->setItem(row, 2, new QStandardItem(query.value("function_description").toString()));
        workflowModel->setItem(row, 3, new QStandardItem(query.value("execution_subject").toString()));
        workflowModel->setItem(row, 4, new QStandardItem(query.value("key_data_signals").toString()));
        workflowModel->setItem(row, 5, new QStandardItem(query.value("target_module_interface").toString()));

        for (int col = 0; col < workflowModel->columnCount(); ++col) {
            QStandardItem *item = workflowModel->item(row, col);
            if (item) {
                item->setTextAlignment(col == 0 ? Qt::AlignCenter : (Qt::AlignLeft | Qt::AlignVCenter));
            }
        }
        row++;
    }
}

void UpperLower_DetailDialog::loadChangeRecordData()
{
    // 使用与主界面相同的数据库连接名
    QSqlDatabase db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return;
        }
    }

    QSqlQuery query(db);

    // upperlower_change_record_table 没有 status 字段
    QString sql = QString("SELECT version, change_date, change_content, change_author, change_type "
                          "FROM upperlower_change_record_table WHERE principle_id = '%1' "
                          "ORDER BY change_date DESC").arg(principleId);

    if (!query.exec(sql)) {
        qDebug() << "查询更改记录失败:" << query.lastError().text();
        return;
    }

    int row = 0;
    while (query.next()) {
        changeRecordModel->setItem(row, 0, new QStandardItem(QString::number(row + 1)));
        changeRecordModel->setItem(row, 1, new QStandardItem(query.value("version").toString()));
        changeRecordModel->setItem(row, 2, new QStandardItem(query.value("change_date").toString()));
        changeRecordModel->setItem(row, 3, new QStandardItem(query.value("change_content").toString()));
        changeRecordModel->setItem(row, 4, new QStandardItem(query.value("change_author").toString()));
        changeRecordModel->setItem(row, 5, new QStandardItem(query.value("change_type").toString()));

        for (int col = 0; col < changeRecordModel->columnCount(); ++col) {
            QStandardItem *item = changeRecordModel->item(row, col);
            if (item) {
                item->setTextAlignment((col <= 2) ? Qt::AlignCenter : (Qt::AlignLeft | Qt::AlignVCenter));
            }
        }
        row++;
    }
}

QString UpperLower_DetailDialog::getImagePathFromDatabase()
{
    // 使用与主界面相同的数据库连接名
    QSqlDatabase db = App_DBBase::getDatabase("Principe_UpperLower");
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "数据库连接失败:" << db.lastError().text();
            return QString();
        }
    }

    QSqlQuery query(db);
    QString sql = QString("SELECT image_path FROM upperlower_main_table WHERE principle_id = '%1'").arg(principleId);

    if (query.exec(sql) && query.next()) {
        return query.value(0).toString();
    }
    return QString();
}

void UpperLower_DetailDialog::loadPrincipleImage()
{
    QString fullPath;

    if (!imagePath.isEmpty()) {
        QString appPath = QApplication::applicationDirPath();

        if (imagePath.startsWith("/") || imagePath.startsWith("\\")) {
            fullPath = appPath + imagePath;
        } else if (imagePath.contains(":")) {
            fullPath = imagePath;
        } else {
            fullPath = appPath + "/" + imagePath;
        }
    }

    if (!fullPath.isEmpty() && QFile::exists(fullPath)) {
        QPixmap pixmap(fullPath);
        if (!pixmap.isNull()) {
            zoomableImageLabel->setPixmap(pixmap);
            imagePath = fullPath;
            return;
        }
    }

    createDefaultImage();
}

void UpperLower_DetailDialog::createDefaultImage()
{
    QPixmap defaultPixmap(500, 400);
    defaultPixmap.fill(QColor(240, 248, 255));

    QPainter painter(&defaultPixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.setPen(QPen(QColor(52, 152, 219), 2));
    painter.drawRect(defaultPixmap.rect().adjusted(1, 1, -2, -2));

    painter.setFont(QFont("Microsoft YaHei", 48));
    painter.setPen(QColor(52, 152, 219));
    painter.drawText(defaultPixmap.rect().adjusted(0, -50, 0, 0), Qt::AlignCenter, "⚙");

    painter.setFont(QFont("Microsoft YaHei", 14));
    painter.setPen(QColor(44, 62, 80));
    painter.drawText(defaultPixmap.rect().adjusted(0, 50, 0, 0), Qt::AlignCenter,
                     QString("工作原理图\n%1\n%2").arg(principleName).arg(principleId));

    zoomableImageLabel->setPixmap(defaultPixmap);
}

void UpperLower_DetailDialog::onZoomInClicked()
{
    zoomableImageLabel->zoomIn();
}

void UpperLower_DetailDialog::onZoomOutClicked()
{
    zoomableImageLabel->zoomOut();
}

void UpperLower_DetailDialog::onResetZoomClicked()
{
    zoomableImageLabel->resetZoom();
}

void UpperLower_DetailDialog::onFitToWindowClicked()
{
    zoomableImageLabel->fitToWindow();
}

void UpperLower_DetailDialog::onExportToWord()
{
    QString fileName = QFileDialog::getSaveFileName(
        this, "导出Word文档",
        QApplication::applicationDirPath() + "/" + principleName + "_原理详情.doc",
        "Word文档 (*.doc)"
    );

    if (fileName.isEmpty()) return;

    if (saveAsWord(fileName)) {
        QMessageBox::information(this, "导出成功", "Word文档已保存到:\n" + fileName);
    } else {
        QMessageBox::critical(this, "导出失败", "Word文档导出失败！");
    }
}

void UpperLower_DetailDialog::onExportToPDF()
{
    QString fileName = QFileDialog::getSaveFileName(
        this, "导出PDF文档",
        QApplication::applicationDirPath() + "/" + principleName + "_原理详情.pdf",
        "PDF文档 (*.pdf)"
    );

    if (fileName.isEmpty()) return;

    if (saveAsPDF(fileName)) {
        QMessageBox::information(this, "导出成功", "PDF文档已保存到:\n" + fileName);
    } else {
        QMessageBox::critical(this, "导出失败", "PDF文档导出失败！");
    }
}

QString UpperLower_DetailDialog::generateReportContent()
{
    QString content;

    content += "<style>";
    content += "body { font-family: 'Microsoft YaHei', Arial, sans-serif; font-size: 12pt; line-height: 1.6; }";
    content += "h1 { font-size: 20pt; text-align: center; color: #2c3e50; }";
    content += "h2 { font-size: 16pt; text-align: center; color: #3498db; }";
    content += "h3 { font-size: 14pt; color: #34495e; border-bottom: 2px solid #3498db; padding-bottom: 5px; }";
    content += "table { width: 100%; border-collapse: collapse; margin: 10px 0; }";
    content += "th { background-color: #3498db; color: white; padding: 10px; border: 1px solid #2980b9; }";
    content += "td { padding: 8px; border: 1px solid #bdc3c7; }";
    content += ".description { border: 1px solid #bdc3c7; padding: 15px; background-color: #ecf0f1; border-radius: 5px; }";
    content += "</style>";

    content += "<h1>上位机+下位机工作原理详情报告</h1>";
    content += "<h2>" + principleName + "</h2>";
    content += "<div style='text-align:center;color:#7f8c8d;'>生成时间: " +
               QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") + "</div>";
    content += "<hr>";

    content += "<h3>📋 基本信息</h3>";
    content += "<table>";
    content += "<tr><td width='20%'><b>原理ID</b></td><td>" + ui->principleIdEdit->text() + "</td></tr>";
    content += "<tr><td><b>原理名称</b></td><td>" + ui->principleNameEdit->text() + "</td></tr>";
    content += "<tr><td><b>定制公司</b></td><td>" + ui->companyEdit->text() + "</td></tr>";
    content += "<tr><td><b>创建时间</b></td><td>" + ui->createTimeEdit->text() + "</td></tr>";
    content += "<tr><td><b>原理类型</b></td><td>" + ui->principleTypeEdit->text() + "</td></tr>";
    content += "<tr><td><b>作者</b></td><td>" + ui->authorEdit->text() + "</td></tr>";
    content += "<tr><td><b>当前版本</b></td><td>" + ui->currentVersionEdit->text() + "</td></tr>";
    content += "</table>";

    content += "<h3>📝 原理描述</h3>";
    content += "<div class='description'>" + ui->descriptionEdit->toPlainText().replace("\n", "<br>") + "</div>";

    content += "<h3>⚙ 工作流程</h3>";
    if (workflowModel->rowCount() > 0) {
        content += "<table>";
        content += "<tr><th>步骤</th><th>流程阶段</th><th>功能描述</th><th>执行主体</th><th>关键数据/信号</th><th>目标模块/接口</th></tr>";
        for (int row = 0; row < workflowModel->rowCount(); ++row) {
            content += "<tr>";
            for (int col = 0; col < workflowModel->columnCount(); ++col) {
                QStandardItem *item = workflowModel->item(row, col);
                content += "<td>" + (item ? item->text() : "") + "</td>";
            }
            content += "</tr>";
        }
        content += "</table>";
    } else {
        content += "<p><i>暂无工作流程数据</i></p>";
    }

    content += "<h3>📅 更改记录</h3>";
    if (changeRecordModel->rowCount() > 0) {
        content += "<table>";
        content += "<tr><th>序号</th><th>版本号</th><th>更改日期</th><th>更改内容</th><th>更改人</th><th>更改类型</th></tr>";
        for (int row = 0; row < changeRecordModel->rowCount(); ++row) {
            content += "<tr>";
            for (int col = 0; col < changeRecordModel->columnCount(); ++col) {
                QStandardItem *item = changeRecordModel->item(row, col);
                content += "<td>" + (item ? item->text() : "") + "</td>";
            }
            content += "</tr>";
        }
        content += "</table>";
    } else {
        content += "<p><i>暂无更改记录</i></p>";
    }

    return content;
}

QPixmap UpperLower_DetailDialog::getCurrentPrincipleImage()
{
    if (!imagePath.isEmpty() && QFile::exists(imagePath)) {
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }

    QPixmap defaultPixmap(500, 400);
    defaultPixmap.fill(QColor(240, 248, 255));
    QPainter painter(&defaultPixmap);
    painter.setPen(QColor(52, 152, 219));
    painter.setFont(QFont("Microsoft YaHei", 14));
    painter.drawText(defaultPixmap.rect(), Qt::AlignCenter,
                     QString("工作原理图\n%1\n%2").arg(principleName).arg(principleId));
    return defaultPixmap;
}

bool UpperLower_DetailDialog::saveAsWord(const QString &fileName)
{
    try {
        QTextDocument document;
        document.setDefaultFont(QFont("Microsoft YaHei", 10));

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(12);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("原理图片:", titleFormat);
        cursor.insertBlock();

        QPixmap principleImage = getCurrentPrincipleImage();
        if (!principleImage.isNull()) {
            QPixmap scaledImage = principleImage.scaled(500, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());
        }

        QTextDocumentWriter writer(fileName);
        writer.setFormat("HTML");
        return writer.write(&document);
    }
    catch (...) {
        return false;
    }
}

bool UpperLower_DetailDialog::saveAsPDF(const QString &fileName)
{
    try {
        QTextDocument document;
        document.setDefaultFont(QFont("Microsoft YaHei", 11));

        QString content = generateReportContent();
        document.setHtml(content);

        QTextCursor cursor(&document);
        cursor.movePosition(QTextCursor::End);
        cursor.insertBlock();
        cursor.insertBlock();

        QTextCharFormat titleFormat;
        titleFormat.setFontPointSize(14);
        titleFormat.setFontWeight(QFont::Bold);
        cursor.insertText("原理图片:", titleFormat);
        cursor.insertBlock();

        QPixmap principleImage = getCurrentPrincipleImage();
        if (!principleImage.isNull()) {
            QPixmap scaledImage = principleImage.scaled(500, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            cursor.insertImage(scaledImage.toImage());
        }

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        printer.setPageSize(QPageSize(QPageSize::A4));
        printer.setPageMargins(QMarginsF(20, 20, 20, 20));

        document.print(&printer);
        return true;
    }
    catch (...) {
        return false;
    }
}
