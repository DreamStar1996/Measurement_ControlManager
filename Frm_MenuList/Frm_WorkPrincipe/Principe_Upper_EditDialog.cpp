#include "Principe_Upper_EditDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QFileDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QPixmap>

Principe_Upper_EditDialog::Principe_Upper_EditDialog(const QString &deviceId, const QString &brand,
                                                       QStandardItemModel *model, int row,
                                                       QWidget *parent)
    : QDialog(parent)
    , m_deviceId(deviceId)
    , m_brand(brand)
    , m_model(model)
    , m_row(row)
    , m_isEditMode(!deviceId.isEmpty() && row >= 0)
{
    db = QSqlDatabase::database();
    setupUI();
    
    if (m_isEditMode) {
        setWindowTitle("编辑工控机 - " + deviceId);
        loadDeviceData();
    } else {
        setWindowTitle("新增工控机");
        editDeviceId->setText(generateDeviceId());
    }
}

Principe_Upper_EditDialog::~Principe_Upper_EditDialog() {}

void Principe_Upper_EditDialog::setupUI()
{
    setMinimumSize(750, 650);
    resize(800, 700);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    tabWidget = new QTabWidget(this);
    
    // ==================== 基本信息 ====================
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    
    QGroupBox *identityGroup = new QGroupBox("设备标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    editDeviceId = new QLineEdit(); editDeviceId->setReadOnly(true);
    editDeviceId->setStyleSheet("background: #f0f0f0;");
    identityLayout->addRow("型号ID*:", editDeviceId);
    editBrand = new QLineEdit(); editBrand->setPlaceholderText("如: 研华/华北工控");
    editBrand->setText(m_brand);
    identityLayout->addRow("品牌厂家*:", editBrand);
    basicLayout->addWidget(identityGroup);
    
    QGroupBox *cpuGroup = new QGroupBox("处理器与存储");
    QFormLayout *cpuLayout = new QFormLayout(cpuGroup);
    editCpuModel = new QLineEdit(); editCpuModel->setPlaceholderText("如: Intel Core i7-8700");
    cpuLayout->addRow("CPU型号:", editCpuModel);
    editMemoryCapacity = new QLineEdit(); editMemoryCapacity->setPlaceholderText("如: 16GB DDR4");
    cpuLayout->addRow("内存容量:", editMemoryCapacity);
    editStorageCapacity = new QLineEdit(); editStorageCapacity->setPlaceholderText("如: 256GB SSD");
    cpuLayout->addRow("硬盘容量:", editStorageCapacity);
    comboOsType = new QComboBox(); comboOsType->setEditable(true);
    comboOsType->addItems({"", "Windows 10", "Windows 11", "Ubuntu 20.04", "Ubuntu 22.04", "CentOS 7", "无操作系统"});
    cpuLayout->addRow("操作系统:", comboOsType);
    basicLayout->addWidget(cpuGroup);
    basicLayout->addStretch();
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // ==================== 规格参数 ====================
    QWidget *specTab = new QWidget();
    QVBoxLayout *specLayout = new QVBoxLayout(specTab);
    
    QGroupBox *expandGroup = new QGroupBox("扩展与接口");
    QFormLayout *expandLayout = new QFormLayout(expandGroup);
    editExpansionSlots = new QLineEdit(); editExpansionSlots->setPlaceholderText("如: PCIe x16, PCIe x4, PCI");
    expandLayout->addRow("扩展槽位:", editExpansionSlots);
    editInterfaceConfig = new QLineEdit(); editInterfaceConfig->setPlaceholderText("如: USB3.0x4, COM x2, LAN x2");
    expandLayout->addRow("接口配置:", editInterfaceConfig);
    specLayout->addWidget(expandGroup);
    
    QGroupBox *envGroup = new QGroupBox("环境参数");
    QFormLayout *envLayout = new QFormLayout(envGroup);
    editPowerConsumption = new QLineEdit(); editPowerConsumption->setPlaceholderText("如: 65W");
    envLayout->addRow("功耗:", editPowerConsumption);
    editWorkingTemp = new QLineEdit(); editWorkingTemp->setPlaceholderText("如: -20℃~60℃");
    envLayout->addRow("工作温度:", editWorkingTemp);
    spinCost = new QDoubleSpinBox(); spinCost->setRange(0, 9999999.99); spinCost->setDecimals(2); spinCost->setSuffix(" 元");
    envLayout->addRow("成本:", spinCost);
    specLayout->addWidget(envGroup);
    specLayout->addStretch();
    tabWidget->addTab(specTab, "📊 规格参数");
    
    // ==================== 产品图片 ====================
    QWidget *imageTab = new QWidget();
    QScrollArea *scrollArea = new QScrollArea(); scrollArea->setWidgetResizable(true);
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *imageLayout = new QVBoxLayout(scrollWidget);
    
    auto createImageGroup = [this](const QString &title, QLineEdit *&editPath, QLabel *&lblPreview,
                                   void (Principe_Upper_EditDialog::*slot)()) {
        QGroupBox *group = new QGroupBox(title);
        QVBoxLayout *layout = new QVBoxLayout(group);
        QHBoxLayout *pathLayout = new QHBoxLayout();
        editPath = new QLineEdit(); editPath->setPlaceholderText("图片路径");
        pathLayout->addWidget(editPath);
        QPushButton *btnBrowse = new QPushButton("浏览...");
        connect(btnBrowse, &QPushButton::clicked, this, slot);
        pathLayout->addWidget(btnBrowse);
        layout->addLayout(pathLayout);
        lblPreview = new QLabel("暂无图片");
        lblPreview->setFixedSize(200, 150); lblPreview->setAlignment(Qt::AlignCenter);
        lblPreview->setStyleSheet("border: 1px solid #ccc; background: #f9f9f9;");
        layout->addWidget(lblPreview, 0, Qt::AlignCenter);
        return group;
    };
    
    imageLayout->addWidget(createImageGroup("图片1 (主图)", editImagePath1, lblImagePreview1, &Principe_Upper_EditDialog::onBrowseImage1Clicked));
    imageLayout->addWidget(createImageGroup("图片2", editImagePath2, lblImagePreview2, &Principe_Upper_EditDialog::onBrowseImage2Clicked));
    imageLayout->addWidget(createImageGroup("图片3", editImagePath3, lblImagePreview3, &Principe_Upper_EditDialog::onBrowseImage3Clicked));
    imageLayout->addWidget(createImageGroup("图片4", editImagePath4, lblImagePreview4, &Principe_Upper_EditDialog::onBrowseImage4Clicked));
    imageLayout->addStretch();
    scrollArea->setWidget(scrollWidget);
    QVBoxLayout *imageTabLayout = new QVBoxLayout(imageTab);
    imageTabLayout->addWidget(scrollArea);
    tabWidget->addTab(imageTab, "🖼️ 产品图片");
    
    // ==================== 功能描述 ====================
    QWidget *descTab = new QWidget();
    QVBoxLayout *descLayout = new QVBoxLayout(descTab);
    QGroupBox *descGroup = new QGroupBox("功能描述");
    QVBoxLayout *descGroupLayout = new QVBoxLayout(descGroup);
    editDescription = new QTextEdit(); editDescription->setPlaceholderText("请输入设备功能描述...");
    editDescription->setMinimumHeight(300);
    descGroupLayout->addWidget(editDescription);
    descLayout->addWidget(descGroup);
    tabWidget->addTab(descTab, "📝 功能描述");
    
    mainLayout->addWidget(tabWidget);
    
    // 按钮
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnCancel = new QPushButton("取消"); btnCancel->setMinimumWidth(100);
    connect(btnCancel, &QPushButton::clicked, this, &Principe_Upper_EditDialog::onCancelClicked);
    btnLayout->addWidget(btnCancel);
    btnSave = new QPushButton(m_isEditMode ? "保存修改" : "添加设备"); btnSave->setMinimumWidth(100);
    btnSave->setStyleSheet("background: #2c5aa0; color: white; font-weight: bold;");
    connect(btnSave, &QPushButton::clicked, this, &Principe_Upper_EditDialog::onSaveClicked);
    btnLayout->addWidget(btnSave);
    mainLayout->addLayout(btnLayout);
}

void Principe_Upper_EditDialog::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_upper_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    if (query.exec() && query.next()) {
        editDeviceId->setText(query.value("device_id").toString());
        editBrand->setText(query.value("brand").toString());
        editCpuModel->setText(query.value("cpu_model").toString());
        editMemoryCapacity->setText(query.value("memory_capacity").toString());
        editStorageCapacity->setText(query.value("storage_capacity").toString());
        comboOsType->setCurrentText(query.value("os_type").toString());
        editExpansionSlots->setText(query.value("expansion_slots").toString());
        editInterfaceConfig->setText(query.value("interface_config").toString());
        editPowerConsumption->setText(query.value("power_consumption").toString());
        editWorkingTemp->setText(query.value("working_temp").toString());
        spinCost->setValue(query.value("cost").toDouble());
        editDescription->setPlainText(query.value("description").toString());
        editImagePath1->setText(query.value("image_path1").toString());
        editImagePath2->setText(query.value("image_path2").toString());
        editImagePath3->setText(query.value("image_path3").toString());
        editImagePath4->setText(query.value("image_path4").toString());
        updateImagePreview(lblImagePreview1, editImagePath1->text());
        updateImagePreview(lblImagePreview2, editImagePath2->text());
        updateImagePreview(lblImagePreview3, editImagePath3->text());
        updateImagePreview(lblImagePreview4, editImagePath4->text());
    }
}

void Principe_Upper_EditDialog::saveDeviceData()
{
    QSqlQuery query(db);
    if (m_isEditMode) {
        query.prepare("UPDATE principe_upper_main_table SET brand=?, cpu_model=?, memory_capacity=?, "
                     "storage_capacity=?, os_type=?, expansion_slots=?, interface_config=?, "
                     "power_consumption=?, working_temp=?, cost=?, description=?, "
                     "image_path1=?, image_path2=?, image_path3=?, image_path4=?, "
                     "update_time=datetime('now') WHERE device_id=?");
    } else {
        query.prepare("INSERT INTO principe_upper_main_table (device_id, brand, cpu_model, memory_capacity, "
                     "storage_capacity, os_type, expansion_slots, interface_config, power_consumption, "
                     "working_temp, cost, description, image_path1, image_path2, image_path3, image_path4, "
                     "create_time, update_time) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now'), datetime('now'))");
        query.addBindValue(editDeviceId->text());
    }
    query.addBindValue(editBrand->text());
    query.addBindValue(editCpuModel->text());
    query.addBindValue(editMemoryCapacity->text());
    query.addBindValue(editStorageCapacity->text());
    query.addBindValue(comboOsType->currentText());
    query.addBindValue(editExpansionSlots->text());
    query.addBindValue(editInterfaceConfig->text());
    query.addBindValue(editPowerConsumption->text());
    query.addBindValue(editWorkingTemp->text());
    query.addBindValue(spinCost->value());
    query.addBindValue(editDescription->toPlainText());
    query.addBindValue(editImagePath1->text());
    query.addBindValue(editImagePath2->text());
    query.addBindValue(editImagePath3->text());
    query.addBindValue(editImagePath4->text());
    if (m_isEditMode) query.addBindValue(m_deviceId);
    
    if (!query.exec()) {
        QMessageBox::warning(this, "保存失败", query.lastError().text());
        return;
    }
    
    if (m_model) {
        int row = m_isEditMode ? m_row : m_model->rowCount();
        if (!m_isEditMode) m_model->insertRow(row);
        m_model->setItem(row, 2, new QStandardItem(editDeviceId->text()));
        m_model->setItem(row, 3, new QStandardItem(editBrand->text()));
        m_model->setItem(row, 4, new QStandardItem(editCpuModel->text()));
        m_model->setItem(row, 5, new QStandardItem(editMemoryCapacity->text()));
        m_model->setItem(row, 6, new QStandardItem(editStorageCapacity->text()));
        m_model->setItem(row, 7, new QStandardItem(comboOsType->currentText()));
    }
}

void Principe_Upper_EditDialog::updateImagePreview(QLabel *label, const QString &path)
{
    if (path.isEmpty()) { label->setText("暂无图片"); return; }
    QPixmap pix(path);
    if (!pix.isNull()) label->setPixmap(pix.scaled(190, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else label->setText("图片加载失败");
}

QString Principe_Upper_EditDialog::generateDeviceId()
{
    if (!db.isOpen()) return "IPC0001";
    QSqlQuery query(db);
    query.exec("SELECT MAX(CAST(SUBSTR(device_id, 4) AS INTEGER)) FROM principe_upper_main_table");
    int maxNum = (query.next() && !query.value(0).isNull()) ? query.value(0).toInt() : 0;
    return QString("IPC%1").arg(maxNum + 1, 4, 10, QChar('0'));
}

void Principe_Upper_EditDialog::onSaveClicked()
{
    if (editBrand->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入品牌厂家！");
        tabWidget->setCurrentIndex(0); editBrand->setFocus(); return;
    }
    saveDeviceData();
    accept();
}

void Principe_Upper_EditDialog::onCancelClicked() { reject(); }

void Principe_Upper_EditDialog::onBrowseImage1Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片1", QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath1->setText(fn); updateImagePreview(lblImagePreview1, fn); }
}
void Principe_Upper_EditDialog::onBrowseImage2Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片2", QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath2->setText(fn); updateImagePreview(lblImagePreview2, fn); }
}
void Principe_Upper_EditDialog::onBrowseImage3Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片3", QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath3->setText(fn); updateImagePreview(lblImagePreview3, fn); }
}
void Principe_Upper_EditDialog::onBrowseImage4Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片4", QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath4->setText(fn); updateImagePreview(lblImagePreview4, fn); }
}
