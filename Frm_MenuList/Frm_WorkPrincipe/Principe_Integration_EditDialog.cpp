#include "Principe_Integration_EditDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QPixmap>
#include <QScrollArea>

Principe_Integration_EditDialog::Principe_Integration_EditDialog(const QString &deviceId, const QString &brand,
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
        setWindowTitle("编辑便携式一体机 - " + deviceId);
        loadDeviceData();
    } else {
        setWindowTitle("新增便携式一体机");
        editDeviceId->setText(generateDeviceId());
    }
}

Principe_Integration_EditDialog::~Principe_Integration_EditDialog()
{
}

void Principe_Integration_EditDialog::setupUI()
{
    setMinimumSize(750, 650);
    resize(800, 700);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    tabWidget = new QTabWidget(this);
    
    // ==================== 基本信息标签页 ====================
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    
    QGroupBox *identityGroup = new QGroupBox("设备标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    identityLayout->setSpacing(10);
    
    editDeviceId = new QLineEdit();
    editDeviceId->setReadOnly(true);
    editDeviceId->setStyleSheet("background: #f0f0f0;");
    identityLayout->addRow("型号ID*:", editDeviceId);
    
    editBrand = new QLineEdit();
    editBrand->setPlaceholderText("请输入品牌厂家，如：联想、戴尔");
    editBrand->setText(m_brand);
    identityLayout->addRow("品牌厂家*:", editBrand);
    
    basicLayout->addWidget(identityGroup);
    
    QGroupBox *screenGroup = new QGroupBox("屏幕参数");
    QFormLayout *screenLayout = new QFormLayout(screenGroup);
    screenLayout->setSpacing(10);
    
    editScreenSize = new QLineEdit();
    editScreenSize->setPlaceholderText("如: 15.6英寸、17.3英寸");
    screenLayout->addRow("屏幕尺寸:", editScreenSize);
    
    editResolution = new QLineEdit();
    editResolution->setPlaceholderText("如: 1920x1080、2560x1440");
    screenLayout->addRow("分辨率:", editResolution);
    
    basicLayout->addWidget(screenGroup);
    
    QGroupBox *cpuGroup = new QGroupBox("处理器");
    QFormLayout *cpuLayout = new QFormLayout(cpuGroup);
    
    editCpuModel = new QLineEdit();
    editCpuModel->setPlaceholderText("如: Intel Core i7-1165G7");
    cpuLayout->addRow("CPU型号:", editCpuModel);
    
    basicLayout->addWidget(cpuGroup);
    basicLayout->addStretch();
    
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // ==================== 规格参数标签页 ====================
    QWidget *specTab = new QWidget();
    QVBoxLayout *specLayout = new QVBoxLayout(specTab);
    
    QGroupBox *storageGroup = new QGroupBox("存储配置");
    QFormLayout *storageLayout = new QFormLayout(storageGroup);
    storageLayout->setSpacing(10);
    
    editMemoryCapacity = new QLineEdit();
    editMemoryCapacity->setPlaceholderText("如: 16GB DDR4");
    storageLayout->addRow("内存容量:", editMemoryCapacity);
    
    editStorageCapacity = new QLineEdit();
    editStorageCapacity->setPlaceholderText("如: 512GB SSD");
    storageLayout->addRow("硬盘容量:", editStorageCapacity);
    
    specLayout->addWidget(storageGroup);
    
    QGroupBox *powerGroup = new QGroupBox("电源与接口");
    QFormLayout *powerLayout = new QFormLayout(powerGroup);
    powerLayout->setSpacing(10);
    
    editBatteryCapacity = new QLineEdit();
    editBatteryCapacity->setPlaceholderText("如: 6000mAh、72Wh");
    powerLayout->addRow("电池容量:", editBatteryCapacity);
    
    editInterfaceConfig = new QLineEdit();
    editInterfaceConfig->setPlaceholderText("如: USB3.0x2, HDMI, RJ45, Type-C");
    powerLayout->addRow("接口配置:", editInterfaceConfig);
    
    specLayout->addWidget(powerGroup);
    
    QGroupBox *physicalGroup = new QGroupBox("物理特性");
    QFormLayout *physicalLayout = new QFormLayout(physicalGroup);
    physicalLayout->setSpacing(10);
    
    editWeight = new QLineEdit();
    editWeight->setPlaceholderText("如: 2.5kg");
    physicalLayout->addRow("重量:", editWeight);
    
    comboProtectionLevel = new QComboBox();
    comboProtectionLevel->addItems({"", "IP54", "IP65", "IP66", "IP67", "IP68", "MIL-STD-810G", "MIL-STD-810H"});
    comboProtectionLevel->setEditable(true);
    physicalLayout->addRow("防护等级:", comboProtectionLevel);
    
    spinCost = new QDoubleSpinBox();
    spinCost->setRange(0, 9999999.99);
    spinCost->setDecimals(2);
    spinCost->setSuffix(" 元");
    spinCost->setGroupSeparatorShown(true);
    physicalLayout->addRow("成本:", spinCost);
    
    specLayout->addWidget(physicalGroup);
    specLayout->addStretch();
    
    tabWidget->addTab(specTab, "📊 规格参数");
    
    // ==================== 产品图片标签页 ====================
    QWidget *imageTab = new QWidget();
    QScrollArea *imageScrollArea = new QScrollArea();
    imageScrollArea->setWidgetResizable(true);
    QWidget *imageScrollWidget = new QWidget();
    QVBoxLayout *imageLayout = new QVBoxLayout(imageScrollWidget);
    
    auto createImageGroup = [this](const QString &title, QLineEdit *&editPath, QLabel *&lblPreview, 
                                   QPushButton *&btnBrowse, void (Principe_Integration_EditDialog::*slot)()) {
        QGroupBox *group = new QGroupBox(title);
        QVBoxLayout *layout = new QVBoxLayout(group);
        
        QHBoxLayout *pathLayout = new QHBoxLayout();
        editPath = new QLineEdit();
        editPath->setPlaceholderText("图片路径");
        pathLayout->addWidget(editPath);
        
        btnBrowse = new QPushButton("浏览...");
        connect(btnBrowse, &QPushButton::clicked, this, slot);
        pathLayout->addWidget(btnBrowse);
        layout->addLayout(pathLayout);
        
        lblPreview = new QLabel("暂无图片");
        lblPreview->setFixedSize(200, 150);
        lblPreview->setAlignment(Qt::AlignCenter);
        lblPreview->setStyleSheet("QLabel { border: 1px solid #ccc; background: #f9f9f9; }");
        layout->addWidget(lblPreview, 0, Qt::AlignCenter);
        
        return group;
    };
    
    QPushButton *btnBrowse1, *btnBrowse2, *btnBrowse3, *btnBrowse4;
    imageLayout->addWidget(createImageGroup("图片1 (主图)", editImagePath1, lblImagePreview1, btnBrowse1, 
                                            &Principe_Integration_EditDialog::onBrowseImage1Clicked));
    imageLayout->addWidget(createImageGroup("图片2", editImagePath2, lblImagePreview2, btnBrowse2,
                                            &Principe_Integration_EditDialog::onBrowseImage2Clicked));
    imageLayout->addWidget(createImageGroup("图片3", editImagePath3, lblImagePreview3, btnBrowse3,
                                            &Principe_Integration_EditDialog::onBrowseImage3Clicked));
    imageLayout->addWidget(createImageGroup("图片4", editImagePath4, lblImagePreview4, btnBrowse4,
                                            &Principe_Integration_EditDialog::onBrowseImage4Clicked));
    imageLayout->addStretch();
    
    imageScrollArea->setWidget(imageScrollWidget);
    QVBoxLayout *imageTabLayout = new QVBoxLayout(imageTab);
    imageTabLayout->addWidget(imageScrollArea);
    
    tabWidget->addTab(imageTab, "🖼️ 产品图片");
    
    // ==================== 功能描述标签页 ====================
    QWidget *descTab = new QWidget();
    QVBoxLayout *descLayout = new QVBoxLayout(descTab);
    
    QGroupBox *descGroup = new QGroupBox("功能描述");
    QVBoxLayout *descGroupLayout = new QVBoxLayout(descGroup);
    
    editDescription = new QTextEdit();
    editDescription->setPlaceholderText("请输入设备功能描述、特点、应用场景等...");
    editDescription->setMinimumHeight(300);
    descGroupLayout->addWidget(editDescription);
    
    descLayout->addWidget(descGroup);
    
    tabWidget->addTab(descTab, "📝 功能描述");
    
    mainLayout->addWidget(tabWidget);
    
    // ==================== 按钮区域 ====================
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    
    btnCancel = new QPushButton("取消");
    btnCancel->setMinimumWidth(100);
    connect(btnCancel, &QPushButton::clicked, this, &Principe_Integration_EditDialog::onCancelClicked);
    btnLayout->addWidget(btnCancel);
    
    btnSave = new QPushButton(m_isEditMode ? "保存修改" : "添加设备");
    btnSave->setMinimumWidth(100);
    btnSave->setStyleSheet("QPushButton { background: #2c5aa0; color: white; font-weight: bold; }"
                          "QPushButton:hover { background: #1e4080; }");
    connect(btnSave, &QPushButton::clicked, this, &Principe_Integration_EditDialog::onSaveClicked);
    btnLayout->addWidget(btnSave);
    
    mainLayout->addLayout(btnLayout);
}

void Principe_Integration_EditDialog::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_integration_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    
    if (query.exec() && query.next()) {
        editDeviceId->setText(query.value("device_id").toString());
        editBrand->setText(query.value("brand").toString());
        editScreenSize->setText(query.value("screen_size").toString());
        editResolution->setText(query.value("resolution").toString());
        editCpuModel->setText(query.value("cpu_model").toString());
        editMemoryCapacity->setText(query.value("memory_capacity").toString());
        editStorageCapacity->setText(query.value("storage_capacity").toString());
        editBatteryCapacity->setText(query.value("battery_capacity").toString());
        editInterfaceConfig->setText(query.value("interface_config").toString());
        editWeight->setText(query.value("weight").toString());
        comboProtectionLevel->setCurrentText(query.value("protection_level").toString());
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

void Principe_Integration_EditDialog::saveDeviceData()
{
    QSqlQuery query(db);
    
    if (m_isEditMode) {
        query.prepare("UPDATE principe_integration_main_table SET "
                     "brand=?, screen_size=?, resolution=?, cpu_model=?, "
                     "memory_capacity=?, storage_capacity=?, battery_capacity=?, "
                     "interface_config=?, weight=?, protection_level=?, cost=?, description=?, "
                     "image_path1=?, image_path2=?, image_path3=?, image_path4=?, "
                     "update_time=datetime('now') WHERE device_id=?");
    } else {
        query.prepare("INSERT INTO principe_integration_main_table "
                     "(device_id, brand, screen_size, resolution, cpu_model, "
                     "memory_capacity, storage_capacity, battery_capacity, "
                     "interface_config, weight, protection_level, cost, description, "
                     "image_path1, image_path2, image_path3, image_path4, "
                     "create_time, update_time) VALUES "
                     "(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now'), datetime('now'))");
        query.addBindValue(editDeviceId->text());
    }
    
    query.addBindValue(editBrand->text());
    query.addBindValue(editScreenSize->text());
    query.addBindValue(editResolution->text());
    query.addBindValue(editCpuModel->text());
    query.addBindValue(editMemoryCapacity->text());
    query.addBindValue(editStorageCapacity->text());
    query.addBindValue(editBatteryCapacity->text());
    query.addBindValue(editInterfaceConfig->text());
    query.addBindValue(editWeight->text());
    query.addBindValue(comboProtectionLevel->currentText());
    query.addBindValue(spinCost->value());
    query.addBindValue(editDescription->toPlainText());
    query.addBindValue(editImagePath1->text());
    query.addBindValue(editImagePath2->text());
    query.addBindValue(editImagePath3->text());
    query.addBindValue(editImagePath4->text());
    
    if (m_isEditMode) {
        query.addBindValue(m_deviceId);
    }
    
    if (!query.exec()) {
        QMessageBox::warning(this, "保存失败", "数据保存失败: " + query.lastError().text());
        return;
    }
    
    // 更新表格模型
    if (m_model) {
        int row = m_isEditMode ? m_row : m_model->rowCount();
        if (!m_isEditMode) {
            m_model->insertRow(row);
        }
        
        m_model->setItem(row, 2, new QStandardItem(editDeviceId->text()));
        m_model->setItem(row, 3, new QStandardItem(editBrand->text()));
        m_model->setItem(row, 4, new QStandardItem(editScreenSize->text()));
        m_model->setItem(row, 5, new QStandardItem(editResolution->text()));
        m_model->setItem(row, 6, new QStandardItem(editCpuModel->text()));
        m_model->setItem(row, 7, new QStandardItem(editMemoryCapacity->text()));
        m_model->setItem(row, 8, new QStandardItem(editStorageCapacity->text()));
        m_model->setItem(row, 9, new QStandardItem(editBatteryCapacity->text()));
        m_model->setItem(row, 10, new QStandardItem(editInterfaceConfig->text()));
        m_model->setItem(row, 11, new QStandardItem(editWeight->text()));
        m_model->setItem(row, 12, new QStandardItem(comboProtectionLevel->currentText()));
        m_model->setItem(row, 13, new QStandardItem(QString::number(spinCost->value(), 'f', 2)));
    }
}

void Principe_Integration_EditDialog::updateImagePreview(QLabel *label, const QString &path)
{
    if (path.isEmpty()) {
        label->setText("暂无图片");
        return;
    }
    
    QPixmap pixmap(path);
    if (!pixmap.isNull()) {
        label->setPixmap(pixmap.scaled(190, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        label->setText("图片加载失败");
    }
}

QString Principe_Integration_EditDialog::generateDeviceId()
{
    QString prefix = "PIM";
    
    if (!db.isOpen()) {
        return QString("%1%2").arg(prefix).arg("0001");
    }
    
    QSqlQuery query(db);
    query.exec("SELECT MAX(CAST(SUBSTR(device_id, 4) AS INTEGER)) FROM principe_integration_main_table");
    
    int maxNum = 0;
    if (query.next() && !query.value(0).isNull()) {
        maxNum = query.value(0).toInt();
    }
    
    return QString("%1%2").arg(prefix).arg(maxNum + 1, 4, 10, QChar('0'));
}

void Principe_Integration_EditDialog::onSaveClicked()
{
    if (editBrand->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入品牌厂家！");
        tabWidget->setCurrentIndex(0);
        editBrand->setFocus();
        return;
    }
    
    saveDeviceData();
    accept();
}

void Principe_Integration_EditDialog::onCancelClicked()
{
    reject();
}

void Principe_Integration_EditDialog::onBrowseImage1Clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片1",
        QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        editImagePath1->setText(fileName);
        updateImagePreview(lblImagePreview1, fileName);
    }
}

void Principe_Integration_EditDialog::onBrowseImage2Clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片2",
        QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        editImagePath2->setText(fileName);
        updateImagePreview(lblImagePreview2, fileName);
    }
}

void Principe_Integration_EditDialog::onBrowseImage3Clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片3",
        QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        editImagePath3->setText(fileName);
        updateImagePreview(lblImagePreview3, fileName);
    }
}

void Principe_Integration_EditDialog::onBrowseImage4Clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "选择图片4",
        QDir::homePath(), "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif)");
    if (!fileName.isEmpty()) {
        editImagePath4->setText(fileName);
        updateImagePreview(lblImagePreview4, fileName);
    }
}
