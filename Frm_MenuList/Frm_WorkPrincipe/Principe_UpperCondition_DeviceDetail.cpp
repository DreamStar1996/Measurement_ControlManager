#include "Principe_UpperCondition_DeviceDetail.h"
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

Principe_UpperCondition_DeviceDetail::Principe_UpperCondition_DeviceDetail(const QString &deviceId, 
                                                                             const QString &upperModel,
                                                                             QWidget *parent)
    : QDialog(parent), m_deviceId(deviceId), m_upperModel(upperModel)
{
    db = QSqlDatabase::database();
    setupUI();
    setWindowTitle("设备详情 - " + deviceId);
    loadDeviceData();
}

Principe_UpperCondition_DeviceDetail::~Principe_UpperCondition_DeviceDetail() {}

void Principe_UpperCondition_DeviceDetail::setupUI()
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
    lblUpperModel = new QLabel("-"); identityLayout->addRow("上位机型号:", lblUpperModel);
    lblConditionModel = new QLabel("-"); identityLayout->addRow("调理箱型号:", lblConditionModel);
    scrollLayout->addWidget(identityGroup);
    
    QGroupBox *channelGroup = new QGroupBox("通道配置");
    QFormLayout *channelLayout = new QFormLayout(channelGroup);
    lblChannelType = new QLabel("-"); channelLayout->addRow("通道类型:", lblChannelType);
    lblChannelCount = new QLabel("-"); channelLayout->addRow("通道数量:", lblChannelCount);
    lblSampleRate = new QLabel("-"); channelLayout->addRow("采样率:", lblSampleRate);
    scrollLayout->addWidget(channelGroup);
    
    QGroupBox *interfaceGroup = new QGroupBox("接口与电源");
    QFormLayout *interfaceLayout = new QFormLayout(interfaceGroup);
    lblInterfaceConfig = new QLabel("-"); lblInterfaceConfig->setWordWrap(true);
    interfaceLayout->addRow("接口配置:", lblInterfaceConfig);
    lblPowerSupply = new QLabel("-"); interfaceLayout->addRow("供电方式:", lblPowerSupply);
    lblProtectionLevel = new QLabel("-"); interfaceLayout->addRow("防护等级:", lblProtectionLevel);
    lblCost = new QLabel("-"); lblCost->setStyleSheet("color: #e74c3c; font-weight: bold; font-size: 14px;");
    interfaceLayout->addRow("成本:", lblCost);
    scrollLayout->addWidget(interfaceGroup);
    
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
    connect(btnExport, &QPushButton::clicked, this, &Principe_UpperCondition_DeviceDetail::onExportClicked);
    btnLayout->addWidget(btnExport);
    btnPrint = new QPushButton("🖨️ 打印");
    connect(btnPrint, &QPushButton::clicked, this, &Principe_UpperCondition_DeviceDetail::onPrintClicked);
    btnLayout->addWidget(btnPrint);
    btnLayout->addStretch();
    btnClose = new QPushButton("关闭"); btnClose->setMinimumWidth(100);
    connect(btnClose, &QPushButton::clicked, this, &Principe_UpperCondition_DeviceDetail::onCloseClicked);
    btnLayout->addWidget(btnClose);
    mainLayout->addLayout(btnLayout);
}

void Principe_UpperCondition_DeviceDetail::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_uppercondition_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    if (query.exec() && query.next()) {
        lblDeviceId->setText(query.value("device_id").toString());
        lblUpperModel->setText(query.value("upper_model").toString());
        lblConditionModel->setText(query.value("condition_model").toString());
        lblChannelType->setText(query.value("channel_type").toString());
        lblChannelCount->setText(query.value("channel_count").toString());
        lblSampleRate->setText(query.value("sample_rate").toString());
        lblInterfaceConfig->setText(query.value("interface_config").toString());
        lblPowerSupply->setText(query.value("power_supply").toString());
        lblProtectionLevel->setText(query.value("protection_level").toString());
        lblCost->setText(QString("¥ %1").arg(query.value("cost").toDouble(), 0, 'f', 2));
        lblDescription->setText(query.value("description").toString());
        m_imagePath1 = query.value("image_path1").toString();
        m_imagePath2 = query.value("image_path2").toString();
        m_imagePath3 = query.value("image_path3").toString();
        m_imagePath4 = query.value("image_path4").toString();
    }
    loadImages(); loadParameters(); loadProjects();
}

void Principe_UpperCondition_DeviceDetail::loadImages()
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

void Principe_UpperCondition_DeviceDetail::loadParameters()
{
    paramTable->setRowCount(0);
    QSqlQuery query(db);
    query.prepare("SELECT param_group, param_name, param_value, param_unit, remarks FROM principe_uppercondition_detail_table WHERE device_id = ?");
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

void Principe_UpperCondition_DeviceDetail::loadProjects()
{
    projectTable->setRowCount(0);
    QSqlQuery query(db);
    query.prepare("SELECT project_id, project_name, project_code, customer_name, project_location, start_date, end_date, status "
                 "FROM principe_uppercondition_project_table WHERE device_id = ? ORDER BY start_date DESC");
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

void Principe_UpperCondition_DeviceDetail::onExportClicked()
{
    QString fn = QFileDialog::getSaveFileName(this, "导出", QDir::homePath() + QString("/上位机调理箱_%1.pdf").arg(m_deviceId), "PDF (*.pdf)");
    if (fn.isEmpty()) return;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat); printer.setOutputFileName(fn);
    QTextDocument doc;
    doc.setHtml(QString("<h1>上位机+调理箱详情 - %1</h1><p>导出时间: %2</p><hr>"
                       "<p><b>上位机型号:</b> %3</p><p><b>调理箱型号:</b> %4</p>"
                       "<p><b>通道类型:</b> %5</p><p><b>通道数量:</b> %6</p><p><b>成本:</b> %7</p>")
        .arg(m_deviceId).arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"))
        .arg(lblUpperModel->text()).arg(lblConditionModel->text())
        .arg(lblChannelType->text()).arg(lblChannelCount->text()).arg(lblCost->text()));
    doc.print(&printer);
    QMessageBox::information(this, "成功", "导出完成: " + fn);
}

void Principe_UpperCondition_DeviceDetail::onPrintClicked()
{
    QPrinter printer; QPrintDialog dlg(&printer, this);
    if (dlg.exec() == QDialog::Accepted) {
        QTextDocument doc;
        doc.setHtml(QString("<h1>%1</h1><p>%2</p>").arg(m_deviceId).arg(lblUpperModel->text()));
        doc.print(&printer);
    }
}

void Principe_UpperCondition_DeviceDetail::onCloseClicked() { accept(); }
