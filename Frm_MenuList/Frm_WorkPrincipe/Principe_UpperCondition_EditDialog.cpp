#include "Principe_UpperCondition_EditDialog.h"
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

Principe_UpperCondition_EditDialog::Principe_UpperCondition_EditDialog(const QString &deviceId, const QString &upperModel,
                                                                         QStandardItemModel *model, int row,
                                                                         QWidget *parent)
    : QDialog(parent), m_deviceId(deviceId), m_upperModel(upperModel), m_model(model), m_row(row)
    , m_isEditMode(!deviceId.isEmpty() && row >= 0)
{
    db = QSqlDatabase::database();
    setupUI();
    if (m_isEditMode) {
        setWindowTitle("编辑上位机+调理箱 - " + deviceId);
        loadDeviceData();
    } else {
        setWindowTitle("新增上位机+调理箱");
        editDeviceId->setText(generateDeviceId());
    }
}

Principe_UpperCondition_EditDialog::~Principe_UpperCondition_EditDialog() {}

void Principe_UpperCondition_EditDialog::setupUI()
{
    setMinimumSize(750, 650);
    resize(800, 700);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    tabWidget = new QTabWidget(this);
    
    // 基本信息
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    
    QGroupBox *identityGroup = new QGroupBox("设备标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    editDeviceId = new QLineEdit(); editDeviceId->setReadOnly(true);
    editDeviceId->setStyleSheet("background: #f0f0f0;");
    identityLayout->addRow("型号ID*:", editDeviceId);
    editUpperModel = new QLineEdit(); editUpperModel->setPlaceholderText("如: NI-9234");
    editUpperModel->setText(m_upperModel);
    identityLayout->addRow("上位机型号*:", editUpperModel);
    editConditionModel = new QLineEdit(); editConditionModel->setPlaceholderText("如: SC-2345");
    identityLayout->addRow("调理箱型号:", editConditionModel);
    basicLayout->addWidget(identityGroup);
    
    QGroupBox *channelGroup = new QGroupBox("通道配置");
    QFormLayout *channelLayout = new QFormLayout(channelGroup);
    comboChannelType = new QComboBox(); comboChannelType->setEditable(true);
    comboChannelType->addItems({"", "模拟输入", "模拟输出", "数字输入", "数字输出", "混合"});
    channelLayout->addRow("通道类型:", comboChannelType);
    spinChannelCount = new QSpinBox(); spinChannelCount->setRange(0, 256);
    channelLayout->addRow("通道数量:", spinChannelCount);
    editSampleRate = new QLineEdit(); editSampleRate->setPlaceholderText("如: 100kS/s");
    channelLayout->addRow("采样率:", editSampleRate);
    basicLayout->addWidget(channelGroup);
    basicLayout->addStretch();
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // 规格参数
    QWidget *specTab = new QWidget();
    QVBoxLayout *specLayout = new QVBoxLayout(specTab);
    QGroupBox *interfaceGroup = new QGroupBox("接口与电源");
    QFormLayout *interfaceLayout = new QFormLayout(interfaceGroup);
    editInterfaceConfig = new QLineEdit(); editInterfaceConfig->setPlaceholderText("如: USB3.0, Ethernet");
    interfaceLayout->addRow("接口配置:", editInterfaceConfig);
    editPowerSupply = new QLineEdit(); editPowerSupply->setPlaceholderText("如: DC 24V");
    interfaceLayout->addRow("供电方式:", editPowerSupply);
    comboProtectionLevel = new QComboBox(); comboProtectionLevel->setEditable(true);
    comboProtectionLevel->addItems({"", "IP54", "IP65", "IP66", "IP67", "IP68"});
    interfaceLayout->addRow("防护等级:", comboProtectionLevel);
    spinCost = new QDoubleSpinBox(); spinCost->setRange(0, 9999999.99); spinCost->setDecimals(2); spinCost->setSuffix(" 元");
    interfaceLayout->addRow("成本:", spinCost);
    specLayout->addWidget(interfaceGroup);
    specLayout->addStretch();
    tabWidget->addTab(specTab, "📊 规格参数");
    
    // 产品图片
    QWidget *imageTab = new QWidget();
    QScrollArea *scrollArea = new QScrollArea(); scrollArea->setWidgetResizable(true);
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *imageLayout = new QVBoxLayout(scrollWidget);
    
    auto createImageGroup = [this](const QString &title, QLineEdit *&editPath, QLabel *&lblPreview,
                                   void (Principe_UpperCondition_EditDialog::*slot)()) {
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
    
    imageLayout->addWidget(createImageGroup("图片1 (主图)", editImagePath1, lblImagePreview1, &Principe_UpperCondition_EditDialog::onBrowseImage1Clicked));
    imageLayout->addWidget(createImageGroup("图片2", editImagePath2, lblImagePreview2, &Principe_UpperCondition_EditDialog::onBrowseImage2Clicked));
    imageLayout->addWidget(createImageGroup("图片3", editImagePath3, lblImagePreview3, &Principe_UpperCondition_EditDialog::onBrowseImage3Clicked));
    imageLayout->addWidget(createImageGroup("图片4", editImagePath4, lblImagePreview4, &Principe_UpperCondition_EditDialog::onBrowseImage4Clicked));
    imageLayout->addStretch();
    scrollArea->setWidget(scrollWidget);
    QVBoxLayout *imageTabLayout = new QVBoxLayout(imageTab);
    imageTabLayout->addWidget(scrollArea);
    tabWidget->addTab(imageTab, "🖼️ 产品图片");
    
    // 功能描述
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
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    btnCancel = new QPushButton("取消"); btnCancel->setMinimumWidth(100);
    connect(btnCancel, &QPushButton::clicked, this, &Principe_UpperCondition_EditDialog::onCancelClicked);
    btnLayout->addWidget(btnCancel);
    btnSave = new QPushButton(m_isEditMode ? "保存修改" : "添加设备"); btnSave->setMinimumWidth(100);
    btnSave->setStyleSheet("background: #2c5aa0; color: white; font-weight: bold;");
    connect(btnSave, &QPushButton::clicked, this, &Principe_UpperCondition_EditDialog::onSaveClicked);
    btnLayout->addWidget(btnSave);
    mainLayout->addLayout(btnLayout);
}

void Principe_UpperCondition_EditDialog::loadDeviceData()
{
    if (!db.isOpen() || m_deviceId.isEmpty()) return;
    QSqlQuery query(db);
    query.prepare("SELECT * FROM principe_uppercondition_main_table WHERE device_id = ?");
    query.addBindValue(m_deviceId);
    if (query.exec() && query.next()) {
        editDeviceId->setText(query.value("device_id").toString());
        editUpperModel->setText(query.value("upper_model").toString());
        editConditionModel->setText(query.value("condition_model").toString());
        comboChannelType->setCurrentText(query.value("channel_type").toString());
        spinChannelCount->setValue(query.value("channel_count").toInt());
        editSampleRate->setText(query.value("sample_rate").toString());
        editInterfaceConfig->setText(query.value("interface_config").toString());
        editPowerSupply->setText(query.value("power_supply").toString());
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

void Principe_UpperCondition_EditDialog::saveDeviceData()
{
    QSqlQuery query(db);
    if (m_isEditMode) {
        query.prepare("UPDATE principe_uppercondition_main_table SET upper_model=?, condition_model=?, "
                     "channel_type=?, channel_count=?, sample_rate=?, interface_config=?, power_supply=?, "
                     "protection_level=?, cost=?, description=?, image_path1=?, image_path2=?, image_path3=?, "
                     "image_path4=?, update_time=datetime('now') WHERE device_id=?");
    } else {
        query.prepare("INSERT INTO principe_uppercondition_main_table (device_id, upper_model, condition_model, "
                     "channel_type, channel_count, sample_rate, interface_config, power_supply, protection_level, "
                     "cost, description, image_path1, image_path2, image_path3, image_path4, create_time, update_time) "
                     "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, datetime('now'), datetime('now'))");
        query.addBindValue(editDeviceId->text());
    }
    query.addBindValue(editUpperModel->text());
    query.addBindValue(editConditionModel->text());
    query.addBindValue(comboChannelType->currentText());
    query.addBindValue(spinChannelCount->value());
    query.addBindValue(editSampleRate->text());
    query.addBindValue(editInterfaceConfig->text());
    query.addBindValue(editPowerSupply->text());
    query.addBindValue(comboProtectionLevel->currentText());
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
        m_model->setItem(row, 3, new QStandardItem(editUpperModel->text()));
        m_model->setItem(row, 4, new QStandardItem(editConditionModel->text()));
        m_model->setItem(row, 5, new QStandardItem(comboChannelType->currentText()));
        m_model->setItem(row, 6, new QStandardItem(QString::number(spinChannelCount->value())));
    }
}

void Principe_UpperCondition_EditDialog::updateImagePreview(QLabel *label, const QString &path)
{
    if (path.isEmpty()) { label->setText("暂无图片"); return; }
    QPixmap pix(path);
    if (!pix.isNull()) label->setPixmap(pix.scaled(190, 140, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else label->setText("图片加载失败");
}

QString Principe_UpperCondition_EditDialog::generateDeviceId()
{
    if (!db.isOpen()) return "UCB0001";
    QSqlQuery query(db);
    query.exec("SELECT MAX(CAST(SUBSTR(device_id, 4) AS INTEGER)) FROM principe_uppercondition_main_table");
    int maxNum = (query.next() && !query.value(0).isNull()) ? query.value(0).toInt() : 0;
    return QString("UCB%1").arg(maxNum + 1, 4, 10, QChar('0'));
}

void Principe_UpperCondition_EditDialog::onSaveClicked()
{
    if (editUpperModel->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入上位机型号！");
        tabWidget->setCurrentIndex(0); editUpperModel->setFocus(); return;
    }
    saveDeviceData();
    accept();
}

void Principe_UpperCondition_EditDialog::onCancelClicked() { reject(); }

void Principe_UpperCondition_EditDialog::onBrowseImage1Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片1", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath1->setText(fn); updateImagePreview(lblImagePreview1, fn); }
}
void Principe_UpperCondition_EditDialog::onBrowseImage2Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片2", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath2->setText(fn); updateImagePreview(lblImagePreview2, fn); }
}
void Principe_UpperCondition_EditDialog::onBrowseImage3Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片3", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath3->setText(fn); updateImagePreview(lblImagePreview3, fn); }
}
void Principe_UpperCondition_EditDialog::onBrowseImage4Clicked()
{
    QString fn = QFileDialog::getOpenFileName(this, "选择图片4", QDir::homePath(), "图片 (*.png *.jpg *.jpeg *.bmp)");
    if (!fn.isEmpty()) { editImagePath4->setText(fn); updateImagePreview(lblImagePreview4, fn); }
}
