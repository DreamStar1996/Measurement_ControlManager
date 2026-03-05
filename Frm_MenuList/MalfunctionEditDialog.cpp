#include "MalfunctionEditDialog.h"
#include "Frm_Malfunction.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QMessageBox>
#include <QFileDialog>
#include <QSqlQuery>
#include <QDate>

MalfunctionEditDialog::MalfunctionEditDialog(QWidget *parent, Mode mode)
    : QDialog(parent)
    , m_mode(mode)
    , m_issueDbId(0)
{
    setupUI();
    
    if (m_mode == AddMode) {
        setWindowTitle("新建问题");
        editIssueId->setText(generateIssueId());
        editReporter->setText("当前用户");
        dateReport->setDate(QDate::currentDate());
        dateDue->setDate(QDate::currentDate().addDays(7));
        comboStatus->setCurrentText("待处理");
        comboPriority->setCurrentText("普通");
        comboSeverity->setCurrentText("一般");
    } else {
        setWindowTitle("编辑问题");
    }
}

MalfunctionEditDialog::~MalfunctionEditDialog()
{
}

void MalfunctionEditDialog::setupUI()
{
    setMinimumSize(800, 650);
    resize(850, 700);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    tabWidget = new QTabWidget(this);
    
    // ==================== 基本信息标签页 ====================
    QWidget *basicTab = new QWidget();
    QVBoxLayout *basicLayout = new QVBoxLayout(basicTab);
    basicLayout->setSpacing(10);
    
    // 问题标识
    QGroupBox *identityGroup = new QGroupBox("问题标识");
    QFormLayout *identityLayout = new QFormLayout(identityGroup);
    identityLayout->setSpacing(8);
    
    editIssueId = new QLineEdit();
    editIssueId->setReadOnly(true);
    editIssueId->setStyleSheet("background: #f0f0f0;");
    identityLayout->addRow("问题ID:", editIssueId);
    
    editTitle = new QLineEdit();
    editTitle->setPlaceholderText("请输入问题标题 (必填)");
    identityLayout->addRow("问题标题*:", editTitle);
    
    comboCategory = new QComboBox();
    comboCategory->addItems({"Bug", "需求", "优化", "咨询", "任务"});
    identityLayout->addRow("问题分类:", comboCategory);
    
    comboModule = new QComboBox();
    comboModule->setEditable(true);
    comboModule->addItems({"通用", "项目管理", "板卡管理", "机柜管理", "报表模块", "数据库", "界面", "其他"});
    identityLayout->addRow("所属模块:", comboModule);
    
    editLabels = new QLineEdit();
    editLabels->setPlaceholderText("用逗号分隔多个标签，如: UI,紧急,待定");
    identityLayout->addRow("标签:", editLabels);
    
    basicLayout->addWidget(identityGroup);
    
    // 问题描述
    QGroupBox *descGroup = new QGroupBox("问题描述");
    QVBoxLayout *descLayout = new QVBoxLayout(descGroup);
    
    editDescription = new QTextEdit();
    editDescription->setPlaceholderText("请详细描述问题的内容、复现步骤、预期结果等...");
    editDescription->setMinimumHeight(120);
    descLayout->addWidget(editDescription);
    
    basicLayout->addWidget(descGroup);
    basicLayout->addStretch();
    
    tabWidget->addTab(basicTab, "📋 基本信息");
    
    // ==================== 状态与人员标签页 ====================
    QWidget *statusTab = new QWidget();
    QVBoxLayout *statusLayout = new QVBoxLayout(statusTab);
    statusLayout->setSpacing(10);
    
    // 状态信息
    QGroupBox *stateGroup = new QGroupBox("状态信息");
    QFormLayout *stateLayout = new QFormLayout(stateGroup);
    stateLayout->setSpacing(8);
    
    comboPriority = new QComboBox();
    comboPriority->addItems({"紧急", "高", "普通", "低"});
    comboPriority->setCurrentText("普通");
    stateLayout->addRow("优先级:", comboPriority);
    
    comboSeverity = new QComboBox();
    comboSeverity->addItems({"致命", "严重", "一般", "轻微"});
    comboSeverity->setCurrentText("一般");
    stateLayout->addRow("严重程度:", comboSeverity);
    
    comboStatus = new QComboBox();
    comboStatus->addItems({"待处理", "处理中", "待验证", "已解决", "已关闭", "已拒绝"});
    connect(comboStatus, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MalfunctionEditDialog::onStatusChanged);
    stateLayout->addRow("当前状态:", comboStatus);
    
    spinProgress = new QSpinBox();
    spinProgress->setRange(0, 100);
    spinProgress->setSuffix(" %");
    spinProgress->setSingleStep(10);
    stateLayout->addRow("处理进度:", spinProgress);
    
    statusLayout->addWidget(stateGroup);
    
    // 人员信息
    QGroupBox *personGroup = new QGroupBox("人员信息");
    QFormLayout *personLayout = new QFormLayout(personGroup);
    personLayout->setSpacing(8);
    
    editReporter = new QLineEdit();
    editReporter->setPlaceholderText("问题报告人");
    personLayout->addRow("报告人:", editReporter);
    
    comboAssignee = new QComboBox();
    comboAssignee->setEditable(true);
    comboAssignee->addItem("");
    personLayout->addRow("责任人:", comboAssignee);
    
    statusLayout->addWidget(personGroup);
    
    // 时间信息
    QGroupBox *timeGroup = new QGroupBox("时间信息");
    QFormLayout *timeLayout = new QFormLayout(timeGroup);
    timeLayout->setSpacing(8);
    
    dateReport = new QDateEdit();
    dateReport->setCalendarPopup(true);
    dateReport->setDate(QDate::currentDate());
    timeLayout->addRow("报告日期:", dateReport);
    
    dateDue = new QDateEdit();
    dateDue->setCalendarPopup(true);
    dateDue->setDate(QDate::currentDate().addDays(7));
    timeLayout->addRow("预期解决日期:", dateDue);
    
    dateResolved = new QDateEdit();
    dateResolved->setCalendarPopup(true);
    dateResolved->setSpecialValueText("未解决");
    dateResolved->setMinimumDate(QDate(2000, 1, 1));
    timeLayout->addRow("实际解决日期:", dateResolved);
    
    statusLayout->addWidget(timeGroup);
    statusLayout->addStretch();
    
    tabWidget->addTab(statusTab, "📊 状态与人员");
    
    // ==================== 解决方案标签页 ====================
    QWidget *solutionTab = new QWidget();
    QVBoxLayout *solutionLayout = new QVBoxLayout(solutionTab);
    solutionLayout->setSpacing(10);
    
    // 解决方案
    QGroupBox *solGroup = new QGroupBox("解决方案");
    QVBoxLayout *solLayout = new QVBoxLayout(solGroup);
    
    editSolution = new QTextEdit();
    editSolution->setPlaceholderText("描述为解决此问题所采取的具体措施和行动计划...");
    editSolution->setMinimumHeight(100);
    solLayout->addWidget(editSolution);
    
    solutionLayout->addWidget(solGroup);
    
    // 影响评估
    QGroupBox *impactGroup = new QGroupBox("影响评估");
    QVBoxLayout *impactLayout = new QVBoxLayout(impactGroup);
    
    editImpactAssessment = new QTextEdit();
    editImpactAssessment->setPlaceholderText("分析问题对项目进度、预算或质量可能造成的影响...");
    editImpactAssessment->setMinimumHeight(80);
    impactLayout->addWidget(editImpactAssessment);
    
    solutionLayout->addWidget(impactGroup);
    solutionLayout->addStretch();
    
    tabWidget->addTab(solutionTab, "💡 解决方案");
    
    // ==================== 相关文档标签页 ====================
    QWidget *docsTab = new QWidget();
    QVBoxLayout *docsLayout = new QVBoxLayout(docsTab);
    docsLayout->setSpacing(10);
    
    // 来源信息
    QGroupBox *sourceGroup = new QGroupBox("来源信息");
    QFormLayout *sourceLayout = new QFormLayout(sourceGroup);
    sourceLayout->setSpacing(8);
    
    comboSourceType = new QComboBox();
    comboSourceType->addItems({"", "项目清单", "极光板卡", "凯瑞板卡", "机柜产品", "工控机产品", "集成产品", "其他"});
    sourceLayout->addRow("来源类型:", comboSourceType);
    
    editSourceId = new QLineEdit();
    editSourceId->setPlaceholderText("关联的来源ID");
    sourceLayout->addRow("来源ID:", editSourceId);
    
    docsLayout->addWidget(sourceGroup);
    
    // 相关文档
    QGroupBox *relatedGroup = new QGroupBox("相关文档");
    QVBoxLayout *relatedLayout = new QVBoxLayout(relatedGroup);
    
    QHBoxLayout *docBtnLayout = new QHBoxLayout();
    btnBrowseDocs = new QPushButton("📎 添加附件...");
    connect(btnBrowseDocs, &QPushButton::clicked, this, &MalfunctionEditDialog::onBrowseDocsClicked);
    docBtnLayout->addWidget(btnBrowseDocs);
    docBtnLayout->addStretch();
    relatedLayout->addLayout(docBtnLayout);
    
    editRelatedDocs = new QTextEdit();
    editRelatedDocs->setPlaceholderText("链接或附加与问题相关的文档、图表或其他参考资料...\n每行一个文件路径或链接");
    editRelatedDocs->setMinimumHeight(80);
    relatedLayout->addWidget(editRelatedDocs);
    
    docsLayout->addWidget(relatedGroup);
    
    // 备注
    QGroupBox *remarksGroup = new QGroupBox("备注");
    QVBoxLayout *remarksLayout = new QVBoxLayout(remarksGroup);
    
    editRemarks = new QTextEdit();
    editRemarks->setPlaceholderText("提供额外的上下文信息或注意事项...");
    editRemarks->setMinimumHeight(80);
    remarksLayout->addWidget(editRemarks);
    
    docsLayout->addWidget(remarksGroup);
    docsLayout->addStretch();
    
    tabWidget->addTab(docsTab, "📎 相关文档");
    
    mainLayout->addWidget(tabWidget);
    
    // ==================== 按钮区域 ====================
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    btnLayout->addStretch();
    
    btnCancel = new QPushButton("取消");
    btnCancel->setMinimumWidth(80);
    connect(btnCancel, &QPushButton::clicked, this, &MalfunctionEditDialog::onCancelClicked);
    btnLayout->addWidget(btnCancel);
    
    btnSave = new QPushButton(m_mode == AddMode ? "创建问题" : "保存修改");
    btnSave->setMinimumWidth(100);
    btnSave->setStyleSheet("QPushButton { background: #2ea44f; color: white; font-weight: bold; "
                          "border-radius: 4px; padding: 8px 16px; } "
                          "QPushButton:hover { background: #22863a; }");
    connect(btnSave, &QPushButton::clicked, this, &MalfunctionEditDialog::onSaveClicked);
    btnLayout->addWidget(btnSave);
    
    mainLayout->addLayout(btnLayout);
}

void MalfunctionEditDialog::setDatabase(QSqlDatabase database)
{
    db = database;
    loadAssignees();
    loadModules();
}

void MalfunctionEditDialog::loadAssignees()
{
    if (!db.isOpen()) return;
    
    QSqlQuery query(db);
    query.exec("SELECT DISTINCT assignee FROM malfunction_main_table "
               "WHERE assignee IS NOT NULL AND assignee != '' ORDER BY assignee");
    
    while (query.next()) {
        QString assignee = query.value(0).toString();
        if (comboAssignee->findText(assignee) == -1) {
            comboAssignee->addItem(assignee);
        }
    }
}

void MalfunctionEditDialog::loadModules()
{
    if (!db.isOpen()) return;
    
    QSqlQuery query(db);
    query.exec("SELECT DISTINCT module FROM malfunction_main_table "
               "WHERE module IS NOT NULL AND module != '' ORDER BY module");
    
    while (query.next()) {
        QString module = query.value(0).toString();
        if (comboModule->findText(module) == -1) {
            comboModule->addItem(module);
        }
    }
}

QString MalfunctionEditDialog::generateIssueId()
{
    QString prefix = "ISSUE";
    QString year = QDate::currentDate().toString("yyyy");
    
    if (!db.isOpen()) {
        return QString("%1-%2-0001").arg(prefix).arg(year);
    }
    
    QSqlQuery query(db);
    query.exec(QString("SELECT MAX(CAST(SUBSTR(issue_id, -4) AS INTEGER)) FROM malfunction_main_table "
                      "WHERE issue_id LIKE '%1-%2-%'").arg(prefix).arg(year));
    
    int maxNum = 0;
    if (query.next()) {
        maxNum = query.value(0).toInt();
    }
    
    return QString("%1-%2-%3").arg(prefix).arg(year).arg(maxNum + 1, 4, 10, QChar('0'));
}

void MalfunctionEditDialog::setIssueData(const MalfunctionInfo &issue)
{
    m_issueDbId = issue.id;
    
    editIssueId->setText(issue.issueId);
    editTitle->setText(issue.title);
    editDescription->setPlainText(issue.description);
    
    int categoryIndex = comboCategory->findText(issue.category);
    if (categoryIndex >= 0) comboCategory->setCurrentIndex(categoryIndex);
    
    comboModule->setCurrentText(issue.module);
    editLabels->setText(issue.labels);
    
    int priorityIndex = comboPriority->findText(issue.priority);
    if (priorityIndex >= 0) comboPriority->setCurrentIndex(priorityIndex);
    
    int severityIndex = comboSeverity->findText(issue.severity);
    if (severityIndex >= 0) comboSeverity->setCurrentIndex(severityIndex);
    
    int statusIndex = comboStatus->findText(issue.status);
    if (statusIndex >= 0) comboStatus->setCurrentIndex(statusIndex);
    
    spinProgress->setValue(issue.progress);
    
    editReporter->setText(issue.reporter);
    comboAssignee->setCurrentText(issue.assignee);
    
    QDate reportDate = QDate::fromString(issue.reportDate, "yyyy-MM-dd");
    if (reportDate.isValid()) dateReport->setDate(reportDate);
    
    QDate dueDate = QDate::fromString(issue.dueDate, "yyyy-MM-dd");
    if (dueDate.isValid()) dateDue->setDate(dueDate);
    
    QDate resolvedDate = QDate::fromString(issue.resolvedDate, "yyyy-MM-dd");
    if (resolvedDate.isValid()) dateResolved->setDate(resolvedDate);
    
    int sourceTypeIndex = comboSourceType->findText(issue.sourceType);
    if (sourceTypeIndex >= 0) comboSourceType->setCurrentIndex(sourceTypeIndex);
    
    editSourceId->setText(issue.sourceId);
    editSolution->setPlainText(issue.solution);
    editImpactAssessment->setPlainText(issue.impactAssessment);
    editRelatedDocs->setPlainText(issue.relatedDocs);
    editRemarks->setPlainText(issue.remarks);
}

MalfunctionInfo MalfunctionEditDialog::getIssueData() const
{
    MalfunctionInfo issue;
    
    issue.id = m_issueDbId;
    issue.issueId = editIssueId->text();
    issue.title = editTitle->text().trimmed();
    issue.description = editDescription->toPlainText().trimmed();
    issue.category = comboCategory->currentText();
    issue.module = comboModule->currentText();
    issue.labels = editLabels->text().trimmed();
    
    issue.priority = comboPriority->currentText();
    issue.severity = comboSeverity->currentText();
    issue.status = comboStatus->currentText();
    issue.progress = spinProgress->value();
    
    issue.reporter = editReporter->text().trimmed();
    issue.assignee = comboAssignee->currentText().trimmed();
    
    issue.reportDate = dateReport->date().toString("yyyy-MM-dd");
    issue.dueDate = dateDue->date().toString("yyyy-MM-dd");
    issue.resolvedDate = dateResolved->date().toString("yyyy-MM-dd");
    
    issue.sourceType = comboSourceType->currentText();
    issue.sourceId = editSourceId->text().trimmed();
    
    issue.solution = editSolution->toPlainText().trimmed();
    issue.impactAssessment = editImpactAssessment->toPlainText().trimmed();
    issue.relatedDocs = editRelatedDocs->toPlainText().trimmed();
    issue.remarks = editRemarks->toPlainText().trimmed();
    
    return issue;
}

void MalfunctionEditDialog::onSaveClicked()
{
    // 验证必填字段
    if (editTitle->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入问题标题！");
        tabWidget->setCurrentIndex(0);
        editTitle->setFocus();
        return;
    }
    
    if (editDescription->toPlainText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "验证失败", "请输入问题描述！");
        tabWidget->setCurrentIndex(0);
        editDescription->setFocus();
        return;
    }
    
    accept();
}

void MalfunctionEditDialog::onCancelClicked()
{
    reject();
}

void MalfunctionEditDialog::onStatusChanged(int index)
{
    QString status = comboStatus->itemText(index);
    
    // 根据状态自动调整进度
    if (status == "待处理") {
        spinProgress->setValue(0);
    } else if (status == "处理中" && spinProgress->value() == 0) {
        spinProgress->setValue(10);
    } else if (status == "待验证") {
        spinProgress->setValue(80);
    } else if (status == "已解决" || status == "已关闭") {
        spinProgress->setValue(100);
        if (!dateResolved->date().isValid() || dateResolved->date() < QDate(2001, 1, 1)) {
            dateResolved->setDate(QDate::currentDate());
        }
    }
}

void MalfunctionEditDialog::onBrowseDocsClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(this, "选择相关文档", 
        QDir::homePath(), "所有文件 (*.*)");
    
    if (!files.isEmpty()) {
        QString currentText = editRelatedDocs->toPlainText();
        if (!currentText.isEmpty() && !currentText.endsWith('\n')) {
            currentText += '\n';
        }
        currentText += files.join('\n');
        editRelatedDocs->setPlainText(currentText);
    }
}
