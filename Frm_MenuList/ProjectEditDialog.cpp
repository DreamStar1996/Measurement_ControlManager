#include "ProjectEditDialog.h"
#include "Frm_ProjectList.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDate>
#include <QScrollArea>

ProjectEditDialog::ProjectEditDialog(QWidget *parent, Mode mode)
    : QDialog(parent), m_mode(mode), m_projectDbId(-1)
{
    setWindowTitle(mode == AddMode ? "新增项目" : "编辑项目");
    setMinimumSize(700, 650);
    resize(750, 700);
    setupUI();
}

ProjectEditDialog::~ProjectEditDialog()
{
}

void ProjectEditDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    // 创建滚动区域
    QScrollArea *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollWidget);
    scrollLayout->setSpacing(12);
    
    // ========== 基本信息 ==========
    QGroupBox *basicGroup = new QGroupBox("基本信息");
    QGridLayout *basicLayout = new QGridLayout(basicGroup);
    basicLayout->setSpacing(8);
    
    basicLayout->addWidget(new QLabel("项目ID:"), 0, 0);
    editProjectId = new QLineEdit();
    editProjectId->setReadOnly(true);
    editProjectId->setPlaceholderText("自动生成");
    editProjectId->setStyleSheet("background: #f5f5f5;");
    basicLayout->addWidget(editProjectId, 0, 1);
    
    basicLayout->addWidget(new QLabel("项目编号:"), 0, 2);
    editProjectCode = new QLineEdit();
    editProjectCode->setPlaceholderText("如: HT-DAQ-2024-001");
    basicLayout->addWidget(editProjectCode, 0, 3);
    
    basicLayout->addWidget(new QLabel("项目名称:*"), 1, 0);
    editProjectName = new QLineEdit();
    editProjectName->setPlaceholderText("请输入项目名称（必填）");
    basicLayout->addWidget(editProjectName, 1, 1, 1, 3);
    
    basicLayout->addWidget(new QLabel("项目描述:"), 2, 0, Qt::AlignTop);
    editDescription = new QTextEdit();
    editDescription->setMaximumHeight(60);
    editDescription->setPlaceholderText("请输入项目描述...");
    basicLayout->addWidget(editDescription, 2, 1, 1, 3);
    
    scrollLayout->addWidget(basicGroup);
    
    // ========== 客户信息 ==========
    QGroupBox *customerGroup = new QGroupBox("客户信息");
    QGridLayout *customerLayout = new QGridLayout(customerGroup);
    customerLayout->setSpacing(8);
    
    customerLayout->addWidget(new QLabel("客户名称:"), 0, 0);
    comboCustomer = new QComboBox();
    comboCustomer->setEditable(true);
    comboCustomer->setMinimumWidth(200);
    customerLayout->addWidget(comboCustomer, 0, 1);
    
    customerLayout->addWidget(new QLabel("联系人:"), 0, 2);
    editContactPerson = new QLineEdit();
    customerLayout->addWidget(editContactPerson, 0, 3);
    
    customerLayout->addWidget(new QLabel("联系电话:"), 1, 0);
    editContactPhone = new QLineEdit();
    customerLayout->addWidget(editContactPhone, 1, 1);
    
    customerLayout->addWidget(new QLabel("项目地点:"), 1, 2);
    editLocation = new QLineEdit();
    editLocation->setPlaceholderText("如: 北京市海淀区");
    customerLayout->addWidget(editLocation, 1, 3);
    
    scrollLayout->addWidget(customerGroup);
    
    // ========== 时间与进度 ==========
    QGroupBox *timeGroup = new QGroupBox("时间与进度");
    QGridLayout *timeLayout = new QGridLayout(timeGroup);
    timeLayout->setSpacing(8);
    
    timeLayout->addWidget(new QLabel("开始日期:"), 0, 0);
    dateStart = new QDateEdit();
    dateStart->setCalendarPopup(true);
    dateStart->setDate(QDate::currentDate());
    timeLayout->addWidget(dateStart, 0, 1);
    
    timeLayout->addWidget(new QLabel("计划结束:"), 0, 2);
    dateEnd = new QDateEdit();
    dateEnd->setCalendarPopup(true);
    dateEnd->setDate(QDate::currentDate().addMonths(6));
    timeLayout->addWidget(dateEnd, 0, 3);
    
    timeLayout->addWidget(new QLabel("实际结束:"), 0, 4);
    dateActualEnd = new QDateEdit();
    dateActualEnd->setCalendarPopup(true);
    dateActualEnd->setSpecialValueText("未完成");
    timeLayout->addWidget(dateActualEnd, 0, 5);
    
    timeLayout->addWidget(new QLabel("项目状态:"), 1, 0);
    comboStatus = new QComboBox();
    comboStatus->addItems({"未开始", "进行中", "已暂停", "已完成", "已逾期", "已取消"});
    timeLayout->addWidget(comboStatus, 1, 1);
    
    timeLayout->addWidget(new QLabel("进度(%):"), 1, 2);
    spinProgress = new QSpinBox();
    spinProgress->setRange(0, 100);
    spinProgress->setSuffix(" %");
    timeLayout->addWidget(spinProgress, 1, 3);
    
    timeLayout->addWidget(new QLabel("优先级:"), 1, 4);
    comboPriority = new QComboBox();
    comboPriority->addItems({"低", "普通", "高", "紧急"});
    comboPriority->setCurrentIndex(1);
    timeLayout->addWidget(comboPriority, 1, 5);
    
    scrollLayout->addWidget(timeGroup);
    
    // ========== 财务信息 ==========
    QGroupBox *financeGroup = new QGroupBox("财务信息（单位：元）");
    QGridLayout *financeLayout = new QGridLayout(financeGroup);
    financeLayout->setSpacing(8);
    
    financeLayout->addWidget(new QLabel("项目预算:"), 0, 0);
    spinBudget = new QDoubleSpinBox();
    spinBudget->setRange(0, 999999999);
    spinBudget->setDecimals(2);
    spinBudget->setPrefix("¥ ");
    spinBudget->setSingleStep(10000);
    financeLayout->addWidget(spinBudget, 0, 1);
    
    financeLayout->addWidget(new QLabel("实际成本:"), 0, 2);
    spinActualCost = new QDoubleSpinBox();
    spinActualCost->setRange(0, 999999999);
    spinActualCost->setDecimals(2);
    spinActualCost->setPrefix("¥ ");
    financeLayout->addWidget(spinActualCost, 0, 3);
    
    financeLayout->addWidget(new QLabel("合同金额:"), 1, 0);
    spinContract = new QDoubleSpinBox();
    spinContract->setRange(0, 999999999);
    spinContract->setDecimals(2);
    spinContract->setPrefix("¥ ");
    spinContract->setSingleStep(10000);
    financeLayout->addWidget(spinContract, 1, 1);
    
    financeLayout->addWidget(new QLabel("已收款项:"), 1, 2);
    spinPayment = new QDoubleSpinBox();
    spinPayment->setRange(0, 999999999);
    spinPayment->setDecimals(2);
    spinPayment->setPrefix("¥ ");
    financeLayout->addWidget(spinPayment, 1, 3);
    
    scrollLayout->addWidget(financeGroup);
    
    // ========== 分类与来源 ==========
    QGroupBox *categoryGroup = new QGroupBox("分类与来源");
    QGridLayout *categoryLayout = new QGridLayout(categoryGroup);
    categoryLayout->setSpacing(8);
    
    categoryLayout->addWidget(new QLabel("项目分类:"), 0, 0);
    comboCategory = new QComboBox();
    comboCategory->addItems({"数据采集系统", "测控系统", "自动化改造", "软件开发", "系统集成", "技术服务", "维护保养"});
    categoryLayout->addWidget(comboCategory, 0, 1);
    
    categoryLayout->addWidget(new QLabel("数据来源:"), 0, 2);
    comboSourceType = new QComboBox();
    comboSourceType->addItems({"本地项目", "极光板卡", "凯瑞板卡", "机柜产品", "工控机产品", "集成产品", "上下位机原理"});
    categoryLayout->addWidget(comboSourceType, 0, 3);
    
    categoryLayout->addWidget(new QLabel("来源ID:"), 1, 0);
    editSourceId = new QLineEdit();
    editSourceId->setPlaceholderText("关联设备ID");
    categoryLayout->addWidget(editSourceId, 1, 1);
    
    categoryLayout->addWidget(new QLabel("来源名称:"), 1, 2);
    editSourceName = new QLineEdit();
    editSourceName->setPlaceholderText("关联设备名称");
    categoryLayout->addWidget(editSourceName, 1, 3);
    
    scrollLayout->addWidget(categoryGroup);
    
    // ========== 人员信息 ==========
    QGroupBox *personnelGroup = new QGroupBox("人员信息");
    QGridLayout *personnelLayout = new QGridLayout(personnelGroup);
    personnelLayout->setSpacing(8);
    
    personnelLayout->addWidget(new QLabel("项目经理:"), 0, 0);
    editManager = new QLineEdit();
    personnelLayout->addWidget(editManager, 0, 1);
    
    personnelLayout->addWidget(new QLabel("团队成员:"), 0, 2);
    editTeamMembers = new QTextEdit();
    editTeamMembers->setMaximumHeight(50);
    editTeamMembers->setPlaceholderText("多个成员用逗号分隔");
    personnelLayout->addWidget(editTeamMembers, 0, 3);
    
    scrollLayout->addWidget(personnelGroup);
    
    // ========== 其他信息 ==========
    QGroupBox *otherGroup = new QGroupBox("其他信息");
    QGridLayout *otherLayout = new QGridLayout(otherGroup);
    otherLayout->setSpacing(8);
    
    otherLayout->addWidget(new QLabel("标签:"), 0, 0);
    editTags = new QLineEdit();
    editTags->setPlaceholderText("多个标签用逗号分隔");
    otherLayout->addWidget(editTags, 0, 1);
    
    otherLayout->addWidget(new QLabel("备注:"), 1, 0, Qt::AlignTop);
    editRemarks = new QTextEdit();
    editRemarks->setMaximumHeight(60);
    otherLayout->addWidget(editRemarks, 1, 1);
    
    scrollLayout->addWidget(otherGroup);
    scrollLayout->addStretch();
    
    scrollArea->setWidget(scrollWidget);
    mainLayout->addWidget(scrollArea);
    
    // ========== 按钮区域 ==========
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    btnSave = new QPushButton(m_mode == AddMode ? "添加" : "保存");
    btnSave->setMinimumWidth(100);
    btnSave->setStyleSheet("QPushButton { background: #1976d2; color: white; padding: 8px 20px; border-radius: 4px; } QPushButton:hover { background: #1565c0; }");
    connect(btnSave, &QPushButton::clicked, this, &ProjectEditDialog::onSaveClicked);
    buttonLayout->addWidget(btnSave);
    
    btnCancel = new QPushButton("取消");
    btnCancel->setMinimumWidth(80);
    connect(btnCancel, &QPushButton::clicked, this, &ProjectEditDialog::onCancelClicked);
    buttonLayout->addWidget(btnCancel);
    
    mainLayout->addLayout(buttonLayout);
    
    // 生成项目ID
    if (m_mode == AddMode) {
        editProjectId->setText(generateProjectId());
    }
    
    loadCustomers();
}

void ProjectEditDialog::setDatabase(QSqlDatabase database)
{
    db = database;
    loadCustomers();
}

void ProjectEditDialog::loadCustomers()
{
    if (!db.isOpen()) return;
    
    comboCustomer->clear();
    comboCustomer->addItem("");
    
    QSqlQuery query(db);
    query.exec("SELECT customer_name FROM project_customer_table ORDER BY customer_name");
    while (query.next()) {
        comboCustomer->addItem(query.value(0).toString());
    }
}

void ProjectEditDialog::loadCategories()
{
    // 已在setupUI中静态添加
}

QString ProjectEditDialog::generateProjectId()
{
    if (!db.isOpen()) {
        return QString("PRJ%1001").arg(QDate::currentDate().year());
    }
    
    QSqlQuery query(db);
    query.exec("SELECT MAX(CAST(SUBSTR(project_id, 8) AS INTEGER)) FROM project_main_table WHERE project_id LIKE 'PRJ" + 
               QString::number(QDate::currentDate().year()) + "%'");
    
    int maxNum = 0;
    if (query.next() && !query.value(0).isNull()) {
        maxNum = query.value(0).toInt();
    }
    
    return QString("PRJ%1%2").arg(QDate::currentDate().year()).arg(maxNum + 1, 3, 10, QChar('0'));
}

void ProjectEditDialog::setProjectData(const ProjectInfo &project)
{
    m_projectDbId = project.id;
    editProjectId->setText(project.projectId);
    editProjectName->setText(project.projectName);
    editProjectCode->setText(project.projectCode);
    editDescription->setPlainText(project.projectDescription);
    
    comboCustomer->setCurrentText(project.customerName);
    editContactPerson->setText(project.contactPerson);
    editContactPhone->setText(project.contactPhone);
    editLocation->setText(project.projectLocation);
    
    if (!project.startDate.isEmpty())
        dateStart->setDate(QDate::fromString(project.startDate, "yyyy-MM-dd"));
    if (!project.endDate.isEmpty())
        dateEnd->setDate(QDate::fromString(project.endDate, "yyyy-MM-dd"));
    
    comboStatus->setCurrentText(project.status);
    spinProgress->setValue(project.progress);
    comboPriority->setCurrentText(project.priority);
    
    spinBudget->setValue(project.budget);
    spinActualCost->setValue(project.actualCost);
    spinContract->setValue(project.contractAmount);
    spinPayment->setValue(project.paymentReceived);
    
    comboCategory->setCurrentText(project.categoryName);
    comboSourceType->setCurrentText(project.sourceType);
    editSourceId->setText(project.sourceId);
    editSourceName->setText(project.sourceName);
    
    editManager->setText(project.projectManager);
    editTeamMembers->setPlainText(project.teamMembers);
    editTags->setText(project.tags);
    editRemarks->setPlainText(project.remarks);
}

ProjectInfo ProjectEditDialog::getProjectData() const
{
    ProjectInfo project;
    project.id = m_projectDbId;
    project.projectId = editProjectId->text();
    project.projectName = editProjectName->text();
    project.projectCode = editProjectCode->text();
    project.projectDescription = editDescription->toPlainText();
    
    project.customerName = comboCustomer->currentText();
    project.contactPerson = editContactPerson->text();
    project.contactPhone = editContactPhone->text();
    project.projectLocation = editLocation->text();
    
    project.startDate = dateStart->date().toString("yyyy-MM-dd");
    project.endDate = dateEnd->date().toString("yyyy-MM-dd");
    
    project.status = comboStatus->currentText();
    project.progress = spinProgress->value();
    project.priority = comboPriority->currentText();
    
    project.budget = spinBudget->value();
    project.actualCost = spinActualCost->value();
    project.contractAmount = spinContract->value();
    project.paymentReceived = spinPayment->value();
    
    project.categoryName = comboCategory->currentText();
    project.sourceType = comboSourceType->currentText();
    project.sourceId = editSourceId->text();
    project.sourceName = editSourceName->text();
    
    project.projectManager = editManager->text();
    project.teamMembers = editTeamMembers->toPlainText();
    project.tags = editTags->text();
    project.remarks = editRemarks->toPlainText();
    
    return project;
}

void ProjectEditDialog::onSaveClicked()
{
    if (editProjectName->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入项目名称！");
        editProjectName->setFocus();
        return;
    }
    
    accept();
}

void ProjectEditDialog::onCancelClicked()
{
    reject();
}

void ProjectEditDialog::onSelectCustomer()
{
    // 可扩展：弹出客户选择对话框
}
