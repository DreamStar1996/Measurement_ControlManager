#include "Principe_Upper_DeviceDetail.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QSqlQuery>
#include <QPixmap>
#include <QFileDialog>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QMessageBox>
#include <QHeaderView>
#include <QDateTime>

Principe_Upper_DeviceDetail::Principe_Upper_DeviceDetail(const QString &deviceId, const QString &brand,
                                                           QWidget *parent)
    : QDialog(parent), m_deviceId(deviceId), m_brand(brand)
{
    db = QSqlDatabase::database();
    setupUI();
    setWindowTitle("工控机详情 - " + deviceId);
    loadDeviceData();
}

Principe_Upper_DeviceDetail::~Principe_Upper_DeviceDetail() {}

void Principe_Upper_DeviceDetail::setupUI()
{
    setMinimumSize(950, 700);
    resize(1000, 750);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    tabWidget = new QTabWidget(this);
    
    // 基本信息
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    QScrollArea *scrollArea = new QScrollArea(); scrollArea->setWidgetResizable(true);
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollWidget);
    
    QGroupBox *identityGroup = new QGroupBox("设备标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    lblDeviceId = new QLabel("-"); lblDeviceId->setStyleSheet("font-weight: bold; color: #2c5aa0; font-size: 14px;");
    identityLayout->addRow("型号ID:", lblDeviceId);
    lblBrand = new QLabel("-"); identityLayout->addRow("品牌厂家:", lblBrand);
    scrollLayout->addWidget(identityGroup);
    
    QGroupBox *cpuGroup = new QGroupBox("处理器与存储");
    QFormLayout *cpuLayout = new QFormLayout(cpuGroup);
    lblCpuModel = new QLabel("-"); cpuLayout->addRow("CPU型号:", lblCpuModel);
    lblMemoryCapacity = new QLabel("-"); cpuLayout->addRow("内存容量:", lblMemoryCapacity);
    lblStorageCapacity = new QLabel("-"); cpuLayout->addRow("硬盘容量:", lblStorageCapacity);
    lblOsType = new QLabel("-"); cpuLayout->addRow("操作系统:", lblOsType);
    scrollLayout->addWidget(cpuGroup);
    
    QGroupBox *expandGroup = new QGroupBox("扩展与接口");
    QFormLayout *expandLayout = new QFormLayout(expandGroup);
    lblExpansionSlots = new QLabel("-"); expandLayout->addRow("扩展槽位:", lblExpansionSlots);
    lblInterfaceConfig = new QLabel("-"); lblInterfaceConfig->setWordWrap(true);
    expandLayout->addRow("接口配置:", lblInterfaceConfig);
    scrollLayout->addWidget(expandGroup);
    
    QGroupBox *envGroup = new QGroupBox("环境参数");
    QFormLayout *envLayout = new QFormLayout(envGroup);
    lblPowerConsumption = new QLabel("-"); envLayout->addRow("功耗:", lblPowerConsumption);
    lblWorkingTemp = new QLabel("-"); envLayout->addRow("工作温度:", lblWorkingTemp);
    lblCost = new QLabel("-"); lblCost->setStyleSheet("color: #e74c3c; font-weight: bold; font-size: 14px;");
    envLayout->addRow("成本:", lblCost);
    scrollLayout->addWidget(envGroup);
    
    QGroupBox *descGroup = new QGroupBox("功能描述");
    QVBoxLayout *descLayout = new QVBoxLayout(descGroup);
    lblDescription = new QLabel("-"); lblDescription->setWordWrap(true);
    lblDescription->setStyleSheet("background: #f9f9f9; padding: 10px; border-radius: 5px;");
    descLayout->addWidget(lblDescription);
    scrollLayout->addWidget(descGroup);
    scrollLayout->addStretch();
    scrollArea->setWidget(scrollWidget);
    basicLayout->addWidget(scrollArea);
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // 图片
    QWidget *imageTab = new QWidget();
    QGridLayout *imageGrid = new QGridLayout(imageTab);
    auto createLabel = [](QLabel *&lbl) {
        lbl = new QLabel("暂无图片");
        lbl->setFixedSize(420, 300); lbl->setAlignment(Qt::AlignCenter);
        lbl->setStyleSheet("border: 2px solid #ddd; background: #f9f9f9; border-radius: 8px;");
    };
    createLabel(lblImage1); createLabel(lblImage2); createLabel(lblImage3); createLabel(lblImage4);
    imageGrid->addWidget(lblImage1, 0, 0); imageGrid->addWidget(lblImage2, 0, 1);
    imageGrid->addWidget(lblImage3, 1, 0); imageGrid->addWidget(lblImage4, 1, 1);
    tabWidget->addTab(imageTab, "🖼️ 产品图片");
    
    // 参数表格
    QWidget *paramTab = new QWidget();
    QVBoxLayout *paramLayout = new QVBoxLayout(paramTab);
    paramTable = new QTableWidget();
    paramTable->setColumnCount(5);
    paramTable->setHorizontalHeaderLabels({"参数组", "参数名称", "参数值", "单位", "备注"});
    paramTable->horizontalHeader()->setStretchLastSection(true);
    paramTable->setAlternatingRowColors(true);
    paramTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    paramLayout->addWidget(paramTable);
    tabWidget->addTab(paramTab, "📊 详细参数");
    
    // 项目表格
    QWidget *projectTab = new QWidget();
    QVBoxLayout *projectLayout = new QVBoxLayout(projectTab);
    projectTable = new QTableWidget();
    projectTable->setColumnCount(8);
    projectTable->setHorizontalHeaderLabels({"项目ID", "项目名称", "项目编号", "客户名称", "项目地点", "开始日期", "结束日期", "状态"});
    projectTable->horizontalHeader()->setStretchLastSection(true);
    projectTable->setAlternatingRowColors(true);
    projectTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    projectLayout->addWidget(projectTable);
    tabWidget->addTab(projectTab, "📁 应用项目");
    
    mainLayout->addWidget(tabWidget);
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnExport = new QPushButton("📥 导出PDF");
    connect(btnExport, &QPushButton::clicked, this, &Principe_Upper_DeviceDetail::onExportClicked);
    btnLayout->addWidget(btnExport);
    btnPrint = new QPushButton("🖨️ 打印");
    connect(btnPrint, &QPushButton::clicked, this, &Principe_Upper_DeviceDetail::onPrintClicked);
    btnLayout->addWidget(btnPrint);
    btnLayout->addStretch();
    btnClose = new QPushButton("关闭"); btnClose->setMinimumWidth(100);
    connect(btnClose, &QPushButton::clicked, this, &Principe_Upper_DeviceDetail::onCloseClicked);
    btnLayout->addWidget(btnClose);
    mainLayout->addLayout(btnLayout);
}

void Principe_Upper_DeviceDetail::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_upper_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    if (query.exec() && query.next()) {
        lblDeviceId->setText(query.value("device_id").toString());
        lblBrand->setText(query.value("brand").toString());
        lblCpuModel->setText(query.value("cpu_model").toString());
        lblMemoryCapacity->setText(query.value("memory_capacity").toString());
        lblStorageCapacity->setText(query.value("storage_capacity").toString());
        lblOsType->setText(query.value("os_type").toString());
        lblExpansionSlots->setText(query.value("expansion_slots").toString());
        lblInterfaceConfig->setText(query.value("interface_config").toString());
        lblPowerConsumption->setText(query.value("power_consumption").toString());
        lblWorkingTemp->setText(query.value("working_temp").toString());
        lblCost->setText(QString("¥ %1").arg(query.value("cost").toDouble(), 0, 'f', 2));
        lblDescription->setText(query.value("description").toString());
        m_imagePath1 = query.value("image_path1").toString();
        m_imagePath2 = query.value("image_path2").toString();
        m_imagePath3 = query.value("image_path3").toString();
        m_imagePath4 = query.value("image_path4").toString();
    }
    loadImages(); loadParameters(); loadProjects();
}

void Principe_Upper_DeviceDetail::loadImages()
{
    QLabel* labels[] = {lblImage1, lblImage2, lblImage3, lblImage4};
    QString paths[] = {m_imagePath1, m_imagePath2, m_imagePath3, m_imagePath4};
    for (int i = 0; i < 4; i++) {
        if (!paths[i].isEmpty()) {
            QPixmap pix(paths[i]);
            if (!pix.isNull()) labels[i]->setPixmap(pix.scaled(400, 280, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            else labels[i]->setText("图片加载失败");
        } else labels[i]->setText(QString("暂无图片 %1").arg(i + 1));
    }
}

void Principe_Upper_DeviceDetail::loadParameters()
{
    paramTable->setRowCount(0);
    QSqlQuery query(db);
    query.prepare("SELECT param_group, param_name, param_value, param_unit, remarks FROM principe_upper_detail_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    if (query.exec()) {
        while (query.next()) {
            int row = paramTable->rowCount();
            paramTable->insertRow(row);
            for (int c = 0; c < 5; c++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(c).toString());
                item->setTextAlignment(Qt::AlignCenter);
                paramTable->setItem(row, c, item);
            }
        }
    }
}

void Principe_Upper_DeviceDetail::loadProjects()
{
    projectTable->setRowCount(0);
    QSqlQuery query(db);
    query.prepare("SELECT project_id, project_name, project_code, customer_name, project_location, start_date, end_date, status "
                 "FROM principe_upper_project_table WHERE device_id = ? ORDER BY start_date DESC");
    query.addBindValue(m_deviceId);
    if (query.exec()) {
        while (query.next()) {
            int row = projectTable->rowCount();
            projectTable->insertRow(row);
            for (int c = 0; c < 8; c++) {
                QTableWidgetItem *item = new QTableWidgetItem(query.value(c).toString());
                item->setTextAlignment(Qt::AlignCenter);
                projectTable->setItem(row, c, item);
            }
        }
    }
}

void Principe_Upper_DeviceDetail::onExportClicked()
{
    QString fn = QFileDialog::getSaveFileName(this, "导出", QDir::homePath() + QString("/工控机_%1.pdf").arg(m_deviceId), "PDF (*.pdf)");
    if (fn.isEmpty()) return;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat); printer.setOutputFileName(fn);
    QTextDocument doc;
    doc.setHtml(QString("<h1>工控机详情 - %1</h1><p>导出时间: %2</p><hr>"
                       "<p><b>品牌:</b> %3</p><p><b>CPU:</b> %4</p><p><b>内存:</b> %5</p><p><b>成本:</b> %6</p>")
        .arg(m_deviceId).arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"))
        .arg(lblBrand->text()).arg(lblCpuModel->text()).arg(lblMemoryCapacity->text()).arg(lblCost->text()));
    doc.print(&printer);
    QMessageBox::information(this, "成功", "导出完成: " + fn);
}

void Principe_Upper_DeviceDetail::onPrintClicked()
{
    QPrinter printer; QPrintDialog dlg(&printer, this);
    if (dlg.exec() == QDialog::Accepted) {
        QTextDocument doc;
        doc.setHtml(QString("<h1>%1</h1><p>%2</p>").arg(m_deviceId).arg(lblBrand->text()));
        doc.print(&printer);
    }
}

void Principe_Upper_DeviceDetail::onCloseClicked() { accept(); }
