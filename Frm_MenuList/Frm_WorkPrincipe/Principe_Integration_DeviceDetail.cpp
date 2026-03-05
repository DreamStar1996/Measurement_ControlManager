#include "Principe_Integration_DeviceDetail.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QSqlQuery>
#include <QSqlError>
#include <QPixmap>
#include <QFileDialog>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QMessageBox>
#include <QHeaderView>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>

Principe_Integration_DeviceDetail::Principe_Integration_DeviceDetail(const QString &deviceId, const QString &brand,
                                                                       QWidget *parent)
    : QDialog(parent)
    , m_deviceId(deviceId)
    , m_brand(brand)
{
    db = QSqlDatabase::database();
    setupUI();
    setWindowTitle("设备详情 - " + deviceId);
    loadDeviceData();
}

Principe_Integration_DeviceDetail::~Principe_Integration_DeviceDetail()
{
}

void Principe_Integration_DeviceDetail::setupUI()
{
    setMinimumSize(950, 700);
    resize(1000, 750);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    tabWidget = new QTabWidget(this);
    
    // ==================== 基本信息标签页 ====================
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollWidget);
    
    // 设备标识
    QGroupBox *identityGroup = new QGroupBox("设备标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    
    lblDeviceId = new QLabel("-");
    lblDeviceId->setStyleSheet("font-weight: bold; color: #2c5aa0; font-size: 14px;");
    identityLayout->addRow("型号ID:", lblDeviceId);
    
    lblBrand = new QLabel("-");
    lblBrand->setStyleSheet("font-size: 13px;");
    identityLayout->addRow("品牌厂家:", lblBrand);
    
    scrollLayout->addWidget(identityGroup);
    
    // 屏幕参数
    QGroupBox *screenGroup = new QGroupBox("屏幕参数");
    QFormLayout *screenLayout = new QFormLayout(screenGroup);
    
    lblScreenSize = new QLabel("-");
    screenLayout->addRow("屏幕尺寸:", lblScreenSize);
    
    lblResolution = new QLabel("-");
    screenLayout->addRow("分辨率:", lblResolution);
    
    scrollLayout->addWidget(screenGroup);
    
    // 处理器与存储
    QGroupBox *cpuGroup = new QGroupBox("处理器与存储");
    QFormLayout *cpuLayout = new QFormLayout(cpuGroup);
    
    lblCpuModel = new QLabel("-");
    cpuLayout->addRow("CPU型号:", lblCpuModel);
    
    lblMemoryCapacity = new QLabel("-");
    cpuLayout->addRow("内存容量:", lblMemoryCapacity);
    
    lblStorageCapacity = new QLabel("-");
    cpuLayout->addRow("硬盘容量:", lblStorageCapacity);
    
    scrollLayout->addWidget(cpuGroup);
    
    // 电源与接口
    QGroupBox *powerGroup = new QGroupBox("电源与接口");
    QFormLayout *powerLayout = new QFormLayout(powerGroup);
    
    lblBatteryCapacity = new QLabel("-");
    powerLayout->addRow("电池容量:", lblBatteryCapacity);
    
    lblInterfaceConfig = new QLabel("-");
    lblInterfaceConfig->setWordWrap(true);
    powerLayout->addRow("接口配置:", lblInterfaceConfig);
    
    scrollLayout->addWidget(powerGroup);
    
    // 物理特性
    QGroupBox *physicalGroup = new QGroupBox("物理特性");
    QFormLayout *physicalLayout = new QFormLayout(physicalGroup);
    
    lblWeight = new QLabel("-");
    physicalLayout->addRow("重量:", lblWeight);
    
    lblProtectionLevel = new QLabel("-");
    physicalLayout->addRow("防护等级:", lblProtectionLevel);
    
    lblCost = new QLabel("-");
    lblCost->setStyleSheet("color: #e74c3c; font-weight: bold; font-size: 14px;");
    physicalLayout->addRow("成本:", lblCost);
    
    scrollLayout->addWidget(physicalGroup);
    
    // 功能描述
    QGroupBox *descGroup = new QGroupBox("功能描述");
    QVBoxLayout *descLayout = new QVBoxLayout(descGroup);
    
    lblDescription = new QLabel("-");
    lblDescription->setWordWrap(true);
    lblDescription->setMinimumHeight(80);
    lblDescription->setStyleSheet("background: #f9f9f9; padding: 10px; border-radius: 5px;");
    descLayout->addWidget(lblDescription);
    
    scrollLayout->addWidget(descGroup);
    scrollLayout->addStretch();
    
    scrollArea->setWidget(scrollWidget);
    basicLayout->addWidget(scrollArea);
    
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // ==================== 产品图片标签页 ====================
    QWidget *imageTab = new QWidget();
    QVBoxLayout *imageLayout = new QVBoxLayout(imageTab);
    
    QGridLayout *imageGrid = new QGridLayout();
    imageGrid->setSpacing(15);
    
    auto createImageLabel = [this](QLabel *&label) {
        label = new QLabel("暂无图片");
        label->setFixedSize(420, 300);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet("QLabel { border: 2px solid #ddd; background: #f9f9f9; border-radius: 8px; }"
                            "QLabel:hover { border-color: #2c5aa0; }");
        label->setCursor(Qt::PointingHandCursor);
    };
    
    createImageLabel(lblImage1);
    createImageLabel(lblImage2);
    createImageLabel(lblImage3);
    createImageLabel(lblImage4);
    
    connect(lblImage1, &QLabel::linkActivated, this, &Principe_Integration_DeviceDetail::onImage1Clicked);
    connect(lblImage2, &QLabel::linkActivated, this, &Principe_Integration_DeviceDetail::onImage2Clicked);
    connect(lblImage3, &QLabel::linkActivated, this, &Principe_Integration_DeviceDetail::onImage3Clicked);
    connect(lblImage4, &QLabel::linkActivated, this, &Principe_Integration_DeviceDetail::onImage4Clicked);
    
    imageGrid->addWidget(lblImage1, 0, 0);
    imageGrid->addWidget(lblImage2, 0, 1);
    imageGrid->addWidget(lblImage3, 1, 0);
    imageGrid->addWidget(lblImage4, 1, 1);
    
    imageLayout->addLayout(imageGrid);
    imageLayout->addStretch();
    
    tabWidget->addTab(imageTab, "🖼️ 产品图片");
    
    // ==================== 详细参数标签页 ====================
    QWidget *paramTab = new QWidget();
    QVBoxLayout *paramLayout = new QVBoxLayout(paramTab);
    
    paramTable = new QTableWidget();
    paramTable->setColumnCount(5);
    paramTable->setHorizontalHeaderLabels({"参数组", "参数名称", "参数值", "单位", "备注"});
    paramTable->horizontalHeader()->setStretchLastSection(true);
    paramTable->setColumnWidth(0, 120);
    paramTable->setColumnWidth(1, 180);
    paramTable->setColumnWidth(2, 180);
    paramTable->setColumnWidth(3, 80);
    paramTable->setAlternatingRowColors(true);
    paramTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    paramTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    paramTable->verticalHeader()->setDefaultSectionSize(30);
    paramLayout->addWidget(paramTable);
    
    tabWidget->addTab(paramTab, "📊 详细参数");
    
    // ==================== 应用项目标签页 ====================
    QWidget *projectTab = new QWidget();
    QVBoxLayout *projectLayout = new QVBoxLayout(projectTab);
    
    projectTable = new QTableWidget();
    projectTable->setColumnCount(8);
    projectTable->setHorizontalHeaderLabels({"项目ID", "项目名称", "项目编号", "客户名称", 
                                             "项目地点", "开始日期", "结束日期", "状态"});
    projectTable->horizontalHeader()->setStretchLastSection(true);
    projectTable->setColumnWidth(0, 100);
    projectTable->setColumnWidth(1, 180);
    projectTable->setColumnWidth(2, 120);
    projectTable->setColumnWidth(3, 120);
    projectTable->setColumnWidth(4, 100);
    projectTable->setColumnWidth(5, 100);
    projectTable->setColumnWidth(6, 100);
    projectTable->setAlternatingRowColors(true);
    projectTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projectTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    projectLayout->addWidget(projectTable);
    
    tabWidget->addTab(projectTab, "📁 应用项目");
    
    mainLayout->addWidget(tabWidget);
    
    // ==================== 按钮区域 ====================
    QHBoxLayout *btnLayout = new QHBoxLayout();
    
    btnExport = new QPushButton("📥 导出PDF");
    btnExport->setMinimumWidth(100);
    connect(btnExport, &QPushButton::clicked, this, &Principe_Integration_DeviceDetail::onExportClicked);
    btnLayout->addWidget(btnExport);
    
    btnPrint = new QPushButton("🖨️ 打印");
    btnPrint->setMinimumWidth(100);
    connect(btnPrint, &QPushButton::clicked, this, &Principe_Integration_DeviceDetail::onPrintClicked);
    btnLayout->addWidget(btnPrint);
    
    btnLayout->addStretch();
    
    btnClose = new QPushButton("关闭");
    btnClose->setMinimumWidth(100);
    connect(btnClose, &QPushButton::clicked, this, &Principe_Integration_DeviceDetail::onCloseClicked);
    btnLayout->addWidget(btnClose);
    
    mainLayout->addLayout(btnLayout);
}

void Principe_Integration_DeviceDetail::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_integration_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    
    if (query.exec() && query.next()) {
        lblDeviceId->setText(query.value("device_id").toString());
        lblBrand->setText(query.value("brand").toString());
        lblScreenSize->setText(query.value("screen_size").toString());
        lblResolution->setText(query.value("resolution").toString());
        lblCpuModel->setText(query.value("cpu_model").toString());
        lblMemoryCapacity->setText(query.value("memory_capacity").toString());
        lblStorageCapacity->setText(query.value("storage_capacity").toString());
        lblBatteryCapacity->setText(query.value("battery_capacity").toString());
        lblInterfaceConfig->setText(query.value("interface_config").toString());
        lblWeight->setText(query.value("weight").toString());
        lblProtectionLevel->setText(query.value("protection_level").toString());
        
        double cost = query.value("cost").toDouble();
        lblCost->setText(QString("¥ %1").arg(cost, 0, 'f', 2));
        
        lblDescription->setText(query.value("description").toString());
        
        m_imagePath1 = query.value("image_path1").toString();
        m_imagePath2 = query.value("image_path2").toString();
        m_imagePath3 = query.value("image_path3").toString();
        m_imagePath4 = query.value("image_path4").toString();
    }
    
    loadImages();
    loadParameters();
    loadProjects();
}

void Principe_Integration_DeviceDetail::loadImages()
{
    QLabel* labels[] = {lblImage1, lblImage2, lblImage3, lblImage4};
    QString paths[] = {m_imagePath1, m_imagePath2, m_imagePath3, m_imagePath4};
    
    for (int i = 0; i < 4; i++) {
        if (!paths[i].isEmpty()) {
            QPixmap pixmap(paths[i]);
            if (!pixmap.isNull()) {
                labels[i]->setPixmap(pixmap.scaled(400, 280, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                labels[i]->setText("图片加载失败\n" + paths[i]);
            }
        } else {
            labels[i]->setText(QString("暂无图片 %1").arg(i + 1));
        }
    }
}

void Principe_Integration_DeviceDetail::loadParameters()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    
    paramTable->setRowCount(0);
    
    QSqlQuery query(db);
    query.prepare("SELECT param_group, param_name, param_value, param_unit, remarks "
                 "FROM principe_integration_detail_table WHERE device_id = ? ORDER BY param_group");
    query.addBindValue(m_deviceId);
    
    if (query.exec()) {
        while (query.next()) {
            int row = paramTable->rowCount();
            paramTable->insertRow(row);
            
            for (int col = 0; col < 5; col++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(col).toString());
                item->setTextAlignment(Qt::AlignCenter);
                paramTable->setItem(row, col, item);
            }
        }
    }
}

void Principe_Integration_DeviceDetail::loadProjects()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    
    projectTable->setRowCount(0);
    
    QSqlQuery query(db);
    query.prepare("SELECT project_id, project_name, project_code, customer_name, "
                 "project_location, start_date, end_date, status "
                 "FROM principe_integration_project_table WHERE device_id = ? ORDER BY start_date DESC");
    query.addBindValue(m_deviceId);
    
    if (query.exec()) {
        while (query.next()) {
            int row = projectTable->rowCount();
            projectTable->insertRow(row);
            
            for (int col = 0; col < 8; col++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(col).toString());
                item->setTextAlignment(Qt::AlignCenter);
                projectTable->setItem(row, col, item);
            }
        }
    }
}

void Principe_Integration_DeviceDetail::showFullImage(const QString &imagePath)
{
    if (imagePath.isEmpty()) return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(imagePath));
}

void Principe_Integration_DeviceDetail::onImage1Clicked() { showFullImage(m_imagePath1); }
void Principe_Integration_DeviceDetail::onImage2Clicked() { showFullImage(m_imagePath2); }
void Principe_Integration_DeviceDetail::onImage3Clicked() { showFullImage(m_imagePath3); }
void Principe_Integration_DeviceDetail::onImage4Clicked() { showFullImage(m_imagePath4); }

void Principe_Integration_DeviceDetail::onExportClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "导出设备详情",
        QDir::homePath() + QString("/便携式一体机_%1.pdf").arg(m_deviceId),
        "PDF文件 (*.pdf)");
    
    if (fileName.isEmpty()) return;
    
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize(QPageSize::A4));
    
    QTextDocument doc;
    QString html = QString(
        "<html><head><style>"
        "body { font-family: '微软雅黑'; }"
        "h1 { color: #2c5aa0; border-bottom: 2px solid #2c5aa0; padding-bottom: 10px; }"
        "h2 { color: #333; margin-top: 20px; }"
        "table { width: 100%; border-collapse: collapse; margin: 10px 0; }"
        "td { padding: 8px; border: 1px solid #ddd; }"
        ".label { background: #f5f5f5; font-weight: bold; width: 30%; }"
        ".value { width: 70%; }"
        ".cost { color: #e74c3c; font-weight: bold; }"
        "</style></head><body>"
        "<h1>便携式一体机详情 - %1</h1>"
        "<p>导出时间: %2</p>"
        "<h2>设备标识</h2>"
        "<table><tr><td class='label'>型号ID</td><td class='value'>%3</td></tr>"
        "<tr><td class='label'>品牌厂家</td><td class='value'>%4</td></tr></table>"
        "<h2>屏幕参数</h2>"
        "<table><tr><td class='label'>屏幕尺寸</td><td class='value'>%5</td></tr>"
        "<tr><td class='label'>分辨率</td><td class='value'>%6</td></tr></table>"
        "<h2>处理器与存储</h2>"
        "<table><tr><td class='label'>CPU型号</td><td class='value'>%7</td></tr>"
        "<tr><td class='label'>内存容量</td><td class='value'>%8</td></tr>"
        "<tr><td class='label'>硬盘容量</td><td class='value'>%9</td></tr></table>"
        "<h2>电源与接口</h2>"
        "<table><tr><td class='label'>电池容量</td><td class='value'>%10</td></tr>"
        "<tr><td class='label'>接口配置</td><td class='value'>%11</td></tr></table>"
        "<h2>物理特性</h2>"
        "<table><tr><td class='label'>重量</td><td class='value'>%12</td></tr>"
        "<tr><td class='label'>防护等级</td><td class='value'>%13</td></tr>"
        "<tr><td class='label'>成本</td><td class='value cost'>%14</td></tr></table>"
        "<h2>功能描述</h2><p>%15</p>"
        "</body></html>"
    ).arg(m_deviceId)
     .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
     .arg(lblDeviceId->text())
     .arg(lblBrand->text())
     .arg(lblScreenSize->text())
     .arg(lblResolution->text())
     .arg(lblCpuModel->text())
     .arg(lblMemoryCapacity->text())
     .arg(lblStorageCapacity->text())
     .arg(lblBatteryCapacity->text())
     .arg(lblInterfaceConfig->text())
     .arg(lblWeight->text())
     .arg(lblProtectionLevel->text())
     .arg(lblCost->text())
     .arg(lblDescription->text());
    
    doc.setHtml(html);
    doc.print(&printer);
    
    QMessageBox::information(this, "导出成功", "设备详情已导出到:\n" + fileName);
}

void Principe_Integration_DeviceDetail::onPrintClicked()
{
    QPrinter printer;
    QPrintDialog dialog(&printer, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        QTextDocument doc;
        QString html = QString(
            "<h1>便携式一体机详情 - %1</h1>"
            "<p><b>品牌厂家:</b> %2</p>"
            "<p><b>屏幕尺寸:</b> %3</p>"
            "<p><b>CPU型号:</b> %4</p>"
            "<p><b>内存容量:</b> %5</p>"
            "<p><b>成本:</b> %6</p>"
        ).arg(m_deviceId).arg(lblBrand->text()).arg(lblScreenSize->text())
         .arg(lblCpuModel->text()).arg(lblMemoryCapacity->text()).arg(lblCost->text());
        
        doc.setHtml(html);
        doc.print(&printer);
    }
}

void Principe_Integration_DeviceDetail::onCloseClicked()
{
    accept();
}
