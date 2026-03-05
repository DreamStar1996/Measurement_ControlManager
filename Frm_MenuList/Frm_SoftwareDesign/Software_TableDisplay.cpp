#include "Software_TableDisplay.h"
#include "ui_Software_TableDisplay.h"
#include "Software_ProjectApplication.h"
#include "Software_ChangeRecord.h"
#include "Software_SoftwareDetail.h"
#include "Software_EditDialog.h"
#include "App_DBBase.h"
#include <QHeaderView>
#include <QDebug>
#include <QDir>
#include <QApplication>
#include <QPainter>
#include <QDateTime>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QCheckBox>
#include <QFileDialog>
#include <QStandardPaths>
#include <QProcess>
#include <QDesktopServices>
#include <QUrl>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

static QString checkBoxChecked = QString::fromUtf8("选中");
static QString checkBoxUnchecked = QString::fromUtf8("未选中");

Software_TableDisplay::Software_TableDisplay(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Software_TableDisplay),
    model(nullptr)
{
    ui->setupUi(this);
    initForm();
    initData();
    initDelegate();
    setupSearchBar();
    setupSubTableSearch();
    loadDataFromDatabase();

    // 连接导入导出按钮
    connect(ui->importButton, &QPushButton::clicked, this, &Software_TableDisplay::onImportExcelClicked);
    connect(ui->exportButton, &QPushButton::clicked, this, &Software_TableDisplay::onExportExcelClicked);
    connect(ui->downloadTemplateButton, &QPushButton::clicked, this, &Software_TableDisplay::onDownloadTemplateClicked);
}

Software_TableDisplay::~Software_TableDisplay()
{
    for (DbDelegate *delegate : delegates) {
        delete delegate;
    }

    delete model;
    delete ui;
}

void Software_TableDisplay::initForm()
{
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->verticalHeader()->setDefaultSectionSize(60);
    ui->tableView->setEditTriggers(QAbstractItemView::CurrentChanged);
    initDatabase();
}

void Software_TableDisplay::setupSearchBar()
{
    // 连接搜索按钮
    connect(ui->searchButton, &QPushButton::clicked, this, &Software_TableDisplay::onSearchButtonClicked);
    connect(ui->resetButton, &QPushButton::clicked, this, &Software_TableDisplay::onResetButtonClicked);
    connect(ui->addButton, &QPushButton::clicked, this, &Software_TableDisplay::onAddButtonClicked);
    connect(ui->editButton, &QPushButton::clicked, this, &Software_TableDisplay::onEditButtonClicked);
    connect(ui->deleteButton, &QPushButton::clicked, this, &Software_TableDisplay::onDeleteButtonClicked);

    // 设置搜索条件下拉框
    ui->searchConditionCombo->addItem(QString::fromUtf8("软件ID"), "software_id");
    ui->searchConditionCombo->addItem(QString::fromUtf8("软件名称"), "software_name");
    ui->searchConditionCombo->addItem(QString::fromUtf8("作者"), "author");
    ui->searchConditionCombo->addItem(QString::fromUtf8("编译器环境"), "compiler_env");
    ui->searchConditionCombo->addItem(QString::fromUtf8("软件类型"), "software_type");
    ui->searchConditionCombo->addItem(QString::fromUtf8("软件描述"), "description");

    // 全选复选框
    connect(ui->selectAllCheckBox, &QCheckBox::toggled, this, &Software_TableDisplay::onSelectAllClicked);
}

void Software_TableDisplay::setupSubTableSearch()
{
    // 连接子表搜索按钮
    connect(ui->subTableSearchButton, &QPushButton::clicked, this, &Software_TableDisplay::onSubTableSearchClicked);
    connect(ui->subTableResetButton, &QPushButton::clicked, this, &Software_TableDisplay::onSubTableResetClicked);

    // 设置子表搜索类型
    ui->subTableSearchTypeCombo->addItem(QString::fromUtf8("开发者信息"), "developer");
    ui->subTableSearchTypeCombo->addItem(QString::fromUtf8("应用项目"), "project");
    ui->subTableSearchTypeCombo->addItem(QString::fromUtf8("更改记录"), "change_record");

    // 连接类型变化信号，动态更新字段下拉菜单
    connect(ui->subTableSearchTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
                Q_UNUSED(index);
                updateSubTableFields();
            });

    // 初始化字段下拉菜单
    updateSubTableFields();
}

void Software_TableDisplay::updateSubTableFields()
{
    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    ui->subTableFieldCombo->clear();

    if (searchType == "developer") {
        // 开发者表字段
        ui->subTableFieldCombo->addItem(QString::fromUtf8("开发者姓名"), "developer_name");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("角色"), "developer_role");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("部门"), "department");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("所有字段"), "all");
    } else if (searchType == "project") {
        // 应用项目表字段
        ui->subTableFieldCombo->addItem(QString::fromUtf8("项目名称"), "project_name");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("项目编号"), "project_code");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("项目描述"), "project_description");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("客户名称"), "customer_name");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("所有字段"), "all");
    } else if (searchType == "change_record") {
        // 更改记录表字段
        ui->subTableFieldCombo->addItem(QString::fromUtf8("版本号"), "version");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("更改内容"), "change_content");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("更改人"), "change_author");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("更改类型"), "change_type");
        ui->subTableFieldCombo->addItem(QString::fromUtf8("所有字段"), "all");
    }
}

QString Software_TableDisplay::buildSubTableSearchCondition()
{
    QString keyword = ui->subTableKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    // 防止SQL注入
    keyword = keyword.replace("'", "''");

    QString searchType = ui->subTableSearchTypeCombo->currentData().toString();
    QString field = ui->subTableFieldCombo->currentData().toString();
    QString condition;

    if (searchType == "developer") {
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_developer_table "
                "WHERE (developer_name LIKE '%%1%' OR developer_role LIKE '%%1%' OR department LIKE '%%1%') AND status = 1"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_developer_table "
                "WHERE %1 LIKE '%%2%' AND status = 1"
                ")"
            ).arg(field).arg(keyword);
        }
    } else if (searchType == "project") {
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_project_table "
                "WHERE (project_name LIKE '%%1%' OR project_code LIKE '%%1%' OR project_description LIKE '%%1%' OR customer_name LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_project_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else if (searchType == "change_record") {
        if (field == "all") {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_change_record_table "
                "WHERE (version LIKE '%%1%' OR change_content LIKE '%%1%' OR change_author LIKE '%%1%' OR change_type LIKE '%%1%')"
                ")"
            ).arg(keyword);
        } else {
            condition = QString(
                "WHERE status = 1 AND software_id IN ("
                "SELECT DISTINCT software_id FROM software_change_record_table "
                "WHERE %1 LIKE '%%2%'"
                ")"
            ).arg(field).arg(keyword);
        }
    } else {
        condition = "WHERE status = 1";
    }

    return condition;
}

void Software_TableDisplay::initDatabase()
{
    db = App_DBBase::getDatabase("Software_TableDisplay");
    if (!db.open()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), 
                         QString::fromUtf8("数据库连接失败: ") + db.lastError().text());
    } else {
        qDebug() << "软件表格显示模块数据库连接成功";
    }
}

void Software_TableDisplay::initData()
{
    model = new QStandardItemModel(this);
    
    // 表头：选择、序号、软件ID、软件名称、作者、软件图片、编译器环境、应用项目、更改记录、软件详情、软件演示、软件描述
    QStringList headers;
    headers << QString::fromUtf8("选择")
            << QString::fromUtf8("序号")
            << QString::fromUtf8("软件ID")
            << QString::fromUtf8("软件名称")
            << QString::fromUtf8("作者")
            << QString::fromUtf8("软件图片")
            << QString::fromUtf8("编译器环境")
            << QString::fromUtf8("应用项目")
            << QString::fromUtf8("更改记录")
            << QString::fromUtf8("软件详情")
            << QString::fromUtf8("软件演示")
            << QString::fromUtf8("软件描述");
    
    model->setHorizontalHeaderLabels(headers);
    ui->tableView->setModel(model);

    // 设置列宽
    QList<int> widths = {50, 50, 80, 150, 80, 80, 150, 80, 80, 80, 80, 200};
    for (int i = 0; i < widths.size() && i < model->columnCount(); ++i) {
        ui->tableView->setColumnWidth(i, widths.at(i));
    }
}

void Software_TableDisplay::initDelegate()
{
    // 第0列：复选框委托
    DbDelegate *delegate_checkbox = new DbDelegate(ui->tableView);
    delegate_checkbox->setObjectName("d_checkbox");
    delegate_checkbox->setDelegateType("QCheckBox");
    delegate_checkbox->setCheckBoxText(checkBoxChecked, checkBoxUnchecked);
    delegate_checkbox->setDelegateColumn(0);
    ui->tableView->setItemDelegateForColumn(0, delegate_checkbox);
    connect(delegate_checkbox, SIGNAL(valueChanged(QString)), this, SLOT(onValueChanged(QString)));
    delegates.append(delegate_checkbox);

    // 第1列：序号委托
    DbDelegate *delegate_serial = new DbDelegate(ui->tableView);
    delegate_serial->setSerialNumberColumn(1);
    delegate_serial->setShowSerialNumber(true);
    delegate_serial->setDelegateColumn(1);
    ui->tableView->setItemDelegateForColumn(1, delegate_serial);
    delegates.append(delegate_serial);

    // 第2,3,4,6,11列：文本委托（禁用编辑）
    for (int col : {2, 3, 4, 6, 11}) {
        DbDelegate *delegate_text = new DbDelegate(ui->tableView);
        delegate_text->setDelegateType("QLineEdit");
        delegate_text->setDelegateEnable(false);
        delegate_text->setDelegateColumn(col);
        ui->tableView->setItemDelegateForColumn(col, delegate_text);
        delegates.append(delegate_text);
    }

    // 第5列：图片委托
    DbDelegate *delegate_image = new DbDelegate(ui->tableView);
    delegate_image->setDelegateType("QImagePath");
    delegate_image->setDelegateColumn(5);
    delegate_image->setCheckImageWidth(55);
    delegate_image->setCheckImageHeight(55);
    delegate_image->setImageKeepAspectRatio(true);
    delegate_image->setImageClickZoom(true);
    delegate_image->setImageZoomSize(400);
    ui->tableView->setItemDelegateForColumn(5, delegate_image);
    delegates.append(delegate_image);

    // 第7列：应用项目按钮
    DbDelegate *delegate_project = new DbDelegate(ui->tableView);
    delegate_project->setDelegateType("QPushButton");
    delegate_project->setDelegateColumn(7);
    ui->tableView->setItemDelegateForColumn(7, delegate_project);
    connect(delegate_project, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_project);

    // 第8列：更改记录按钮
    DbDelegate *delegate_change = new DbDelegate(ui->tableView);
    delegate_change->setDelegateType("QPushButton");
    delegate_change->setDelegateColumn(8);
    ui->tableView->setItemDelegateForColumn(8, delegate_change);
    connect(delegate_change, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_change);

    // 第9列：软件详情按钮
    DbDelegate *delegate_detail = new DbDelegate(ui->tableView);
    delegate_detail->setDelegateType("QPushButton");
    delegate_detail->setDelegateColumn(9);
    ui->tableView->setItemDelegateForColumn(9, delegate_detail);
    connect(delegate_detail, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_detail);

    // 第10列：软件演示按钮 ★核心功能★
    DbDelegate *delegate_demo = new DbDelegate(ui->tableView);
    delegate_demo->setDelegateType("QPushButton");
    delegate_demo->setDelegateColumn(10);
    ui->tableView->setItemDelegateForColumn(10, delegate_demo);
    connect(delegate_demo, SIGNAL(buttonClicked(int, QModelIndex)), this, SLOT(onButtonClicked(int, QModelIndex)));
    delegates.append(delegate_demo);
}

void Software_TableDisplay::onButtonClicked(int btnIndex, const QModelIndex &index)
{
    Q_UNUSED(btnIndex);
    int column = index.column();
    int row = index.row();

    QString softwareId = model->item(row, 2)->text();
    QString softwareName = model->item(row, 3)->text();

    switch (column) {
    case 7: // 应用项目
    {
        Software_ProjectApplication *dialog = new Software_ProjectApplication(softwareId, softwareName, this);
        dialog->show();
    }
    break;
    case 8: // 更改记录
    {
        Software_ChangeRecord *dialog = new Software_ChangeRecord(softwareId, softwareName, this);
        dialog->show();
    }
    break;
    case 9: // 软件详情
    {
        Software_SoftwareDetail *dialog = new Software_SoftwareDetail(softwareId, softwareName, this);
        dialog->show();
    }
    break;
    case 10: // 软件演示 ★核心功能★
    {
        // 从UserRole获取exe信息
        QStandardItem *item = model->item(row, 0);
        QString exePath = item->data(Qt::UserRole + 1).toString();
        int launchType = item->data(Qt::UserRole + 2).toInt();
        QString launchArgs = item->data(Qt::UserRole + 3).toString();
        QString workingDir = item->data(Qt::UserRole + 4).toString();

        if (exePath.isEmpty()) {
            showErrorMessage(QString::fromUtf8("启动失败"), QString::fromUtf8("程序路径为空！"));
            return;
        }

        if (!QFileInfo::exists(exePath)) {
            showErrorMessage(QString::fromUtf8("启动失败"), 
                QString::fromUtf8("程序文件不存在：\n%1\n\n请在编辑对话框中设置正确的exe路径。").arg(exePath));
            return;
        }

        qDebug() << QString::fromUtf8("启动软件:") << softwareName << QString::fromUtf8("路径:") << exePath;

        bool success = launchSoftware(exePath, launchType, launchArgs, workingDir);

        if (success) {
            showInfoMessage(QString::fromUtf8("启动成功"), 
                QString::fromUtf8("已启动: %1").arg(softwareName));
        } else {
            showErrorMessage(QString::fromUtf8("启动失败"), 
                QString::fromUtf8("无法启动程序: %1").arg(softwareName));
        }
    }
    break;
    }
}

void Software_TableDisplay::onValueChanged(const QString &value)
{
    Q_UNUSED(value);
    QModelIndex index = ui->tableView->currentIndex();
    if (index.column() == 0) {
        // 更新选中计数
        int selectedCount = getSelectedCount();
        ui->selectedCountLabel->setText(QString::fromUtf8("已选中: %1 项").arg(selectedCount));
    }
}

void Software_TableDisplay::loadDataFromDatabase()
{
    loadDataFromDatabase("WHERE status = 1");
}

void Software_TableDisplay::loadDataFromDatabase(const QString &whereClause)
{
    if (!checkDatabaseConnection()) {
        return;
    }

    // 清空现有数据
    model->removeRows(0, model->rowCount());

    QSqlQuery query(db);
    QString sql = QString("SELECT software_id, software_name, author, image_path, compiler_env, "
                  "software_type, description, current_version, exe_path, launch_type, launch_args, working_dir "
                  "FROM software_main_table %1 ORDER BY create_time DESC").arg(whereClause);

    if (!query.exec(sql)) {
        showErrorMessage(QString::fromUtf8("查询错误"), 
                         QString::fromUtf8("查询软件数据失败: ") + query.lastError().text());
        return;
    }

    int row = 0;
    while (query.next()) {
        QString softwareId = query.value("software_id").toString();
        QString softwareName = query.value("software_name").toString();

        // 第0列：复选框 + 存储exe信息到UserRole
        QStandardItem *item0 = new QStandardItem(checkBoxUnchecked);
        item0->setData(softwareId, Qt::UserRole);
        item0->setData(query.value("exe_path").toString(), Qt::UserRole + 1);
        item0->setData(query.value("launch_type").toInt(), Qt::UserRole + 2);
        item0->setData(query.value("launch_args").toString(), Qt::UserRole + 3);
        item0->setData(query.value("working_dir").toString(), Qt::UserRole + 4);
        model->setItem(row, 0, item0);

        // 第1列：序号
        model->setItem(row, 1, new QStandardItem(QString::number(row + 1)));

        // 第2列：软件ID
        model->setItem(row, 2, new QStandardItem(softwareId));

        // 第3列：软件名称
        model->setItem(row, 3, new QStandardItem(softwareName));

        // 第4列：作者
        model->setItem(row, 4, new QStandardItem(query.value("author").toString()));

        // 第5列：软件图片路径
        QString dbImagePath = query.value("image_path").toString();
        QString imagePath = "";

        if (!dbImagePath.isEmpty()) {
            imagePath = QApplication::applicationDirPath() + dbImagePath;
            if (!QFile::exists(imagePath)) {
                imagePath = "";
            }
        }

        if (imagePath.isEmpty()) {
            imagePath = findImageFromOtherLocations(softwareId, softwareName);
        }

        QStandardItem *imageItem = new QStandardItem(imagePath);
        imageItem->setToolTip(imagePath.isEmpty() ? QString::fromUtf8("暂无图片") : QString::fromUtf8("图片路径: ") + imagePath);
        model->setItem(row, 5, imageItem);

        // 第6列：编译器环境
        model->setItem(row, 6, new QStandardItem(query.value("compiler_env").toString()));

        // 第7列：应用项目按钮
        model->setItem(row, 7, new QStandardItem(QString::fromUtf8("查看")));

        // 第8列：更改记录按钮
        model->setItem(row, 8, new QStandardItem(QString::fromUtf8("查看")));

        // 第9列：软件详情按钮
        model->setItem(row, 9, new QStandardItem(QString::fromUtf8("详情")));

        // 第10列：软件演示按钮 ★核心功能★
        model->setItem(row, 10, new QStandardItem(QString::fromUtf8("▶ 运行")));

        // 第11列：软件描述
        model->setItem(row, 11, new QStandardItem(query.value("description").toString()));

        setItemAlignment(row);
        row++;
    }

    if (row == 0) {
        showInfoMessage(QString::fromUtf8("数据提示"), QString::fromUtf8("数据库中没有软件数据，请先添加软件信息"));
    }

    // 更新选中计数
    ui->selectedCountLabel->setText(QString::fromUtf8("已选中: 0 项"));
    ui->selectAllCheckBox->setChecked(false);
}

QString Software_TableDisplay::findImageFromOtherLocations(const QString &softwareId, const QString &softwareName)
{
    QString imagesPath = QApplication::applicationDirPath() + "/images";
    QDir imagesDir(imagesPath);

    if (imagesDir.exists()) {
        QStringList imageFilters;
        imageFilters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";

        QStringList files = imagesDir.entryList(imageFilters, QDir::Files);

        // 尝试按软件ID精确匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.compare(softwareId, Qt::CaseInsensitive) == 0) {
                return imagesDir.absoluteFilePath(file);
            }
        }

        // 尝试按软件名称模糊匹配
        for (const QString &file : files) {
            QString fileNameWithoutExt = QFileInfo(file).completeBaseName();
            if (fileNameWithoutExt.contains(softwareName, Qt::CaseInsensitive) ||
                softwareName.contains(fileNameWithoutExt, Qt::CaseInsensitive)) {
                return imagesDir.absoluteFilePath(file);
            }
        }
    }

    return "";
}

void Software_TableDisplay::setItemAlignment(int row)
{
    for (int col = 0; col < model->columnCount(); ++col) {
        QStandardItem *item = model->item(row, col);
        if (item) {
            // 居中：选择、序号、软件ID、作者、图片、应用项目、更改记录、详情、演示
            if (col <= 2 || col == 4 || col == 5 || col == 7 || col == 8 || col == 9 || col == 10) {
                item->setTextAlignment(Qt::AlignCenter);
            } else {
                item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            }
        }
    }
}

// ==================== 软件演示核心功能 ★★★ ====================

bool Software_TableDisplay::launchSoftware(const QString &exePath, int launchType, 
                                           const QString &launchArgs, const QString &workingDir)
{
    switch (launchType) {
        case 0: // 直接运行
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
        
        case 1: // 带参数运行
        {
            QProcess *process = new QProcess(this);
            QStringList argList = launchArgs.split(" ", Qt::SkipEmptyParts);
            process->start(exePath, argList);
            return process->waitForStarted(3000);
        }
        
        case 2: // 管理员权限
        {
#ifdef Q_OS_WIN
            HINSTANCE result = ShellExecuteW(nullptr, L"runas",
                reinterpret_cast<LPCWSTR>(exePath.utf16()),
                launchArgs.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(launchArgs.utf16()),
                nullptr, SW_SHOWNORMAL);
            return (intptr_t)result > 32;
#else
            QProcess *process = new QProcess(this);
            QStringList argList;
            argList << exePath;
            if (!launchArgs.isEmpty()) argList << launchArgs.split(" ", Qt::SkipEmptyParts);
            process->start("pkexec", argList);
            return process->waitForStarted(3000);
#endif
        }
        
        case 3: // 指定工作目录
        {
            QProcess *process = new QProcess(this);
            process->setWorkingDirectory(workingDir.isEmpty() ? QFileInfo(exePath).absolutePath() : workingDir);
            if (launchArgs.isEmpty()) {
                process->start(exePath);
            } else {
                process->start(exePath, launchArgs.split(" ", Qt::SkipEmptyParts));
            }
            return process->waitForStarted(3000);
        }
        
        case 4: // 分离运行
        {
            qint64 pid;
            QStringList argList = launchArgs.isEmpty() ? QStringList() : launchArgs.split(" ", Qt::SkipEmptyParts);
            return QProcess::startDetached(exePath, argList, QString(), &pid);
        }
        
        case 5: // 隐藏运行
        {
#ifdef Q_OS_WIN
            STARTUPINFOW si = { sizeof(si) };
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            PROCESS_INFORMATION pi;
            QString cmdLine = QString("\"%1\" %2").arg(exePath).arg(launchArgs);
            BOOL result = CreateProcessW(nullptr, (LPWSTR)cmdLine.utf16(), 
                                          nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                                          nullptr, nullptr, &si, &pi);
            if (result) {
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                return true;
            }
            return false;
#else
            qint64 pid;
            QStringList argList = launchArgs.isEmpty() ? QStringList() : launchArgs.split(" ", Qt::SkipEmptyParts);
            return QProcess::startDetached(exePath, argList, QString(), &pid);
#endif
        }
        
        case 6: // 最大化运行
        {
#ifdef Q_OS_WIN
            HINSTANCE result = ShellExecuteW(nullptr, L"open",
                reinterpret_cast<LPCWSTR>(exePath.utf16()),
                launchArgs.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(launchArgs.utf16()),
                nullptr, SW_SHOWMAXIMIZED);
            return (intptr_t)result > 32;
#else
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
#endif
        }
        
        default:
            return QDesktopServices::openUrl(QUrl::fromLocalFile(exePath));
    }
}

// ==================== 搜索功能 ====================

void Software_TableDisplay::onSearchButtonClicked()
{
    QString whereClause = buildSearchCondition();
    loadDataFromDatabase(whereClause);
}

void Software_TableDisplay::onResetButtonClicked()
{
    ui->searchKeywordEdit->clear();
    loadDataFromDatabase();
}

QString Software_TableDisplay::buildSearchCondition()
{
    QString keyword = ui->searchKeywordEdit->text().trimmed();
    if (keyword.isEmpty()) {
        return "WHERE status = 1";
    }

    // 防止SQL注入
    keyword = keyword.replace("'", "''");

    QString field = ui->searchConditionCombo->currentData().toString();
    return QString("WHERE status = 1 AND %1 LIKE '%%2%'").arg(field).arg(keyword);
}

void Software_TableDisplay::onSubTableSearchClicked()
{
    QString whereClause = buildSubTableSearchCondition();
    loadDataFromDatabase(whereClause);
}

void Software_TableDisplay::onSubTableResetClicked()
{
    ui->subTableKeywordEdit->clear();
    loadDataFromDatabase();
}

// ==================== 新增/编辑/删除功能 ====================

void Software_TableDisplay::onAddButtonClicked()
{
    QString newId = generateNewSoftwareId();
    Software_EditDialog *dialog = new Software_EditDialog(newId, "", model, -1, this);
    if (dialog->exec() == QDialog::Accepted) {
        showInfoMessage(QString::fromUtf8("操作成功"), QString::fromUtf8("软件信息已添加: ") + newId);
        loadDataFromDatabase();
    }
}

void Software_TableDisplay::onEditButtonClicked()
{
    // 编辑只能选一个
    QList<QString> ids = getSelectedSoftwareIds();
    if (ids.isEmpty()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先勾选要编辑的记录"));
        return;
    }
    if (ids.count() > 1) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("编辑只能选择一条记录，请取消多余的勾选"));
        return;
    }

    // 找到选中的行
    QString softwareId = ids.first();
    int selectedRow = -1;
    QString softwareName;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->item(row, 0)->data(Qt::UserRole).toString() == softwareId) {
            selectedRow = row;
            softwareName = model->item(row, 3)->text();
            break;
        }
    }

    if (selectedRow >= 0) {
        Software_EditDialog *dialog = new Software_EditDialog(softwareId, softwareName, model, selectedRow, this);
        if (dialog->exec() == QDialog::Accepted) {
            showInfoMessage(QString::fromUtf8("操作成功"), QString::fromUtf8("软件信息已更新: ") + softwareId);
            loadDataFromDatabase();
        }
    }
}

void Software_TableDisplay::onDeleteButtonClicked()
{
    QList<QString> ids = getSelectedSoftwareIds();
    if (ids.isEmpty()) {
        showInfoMessage(QString::fromUtf8("提示"), QString::fromUtf8("请先勾选要删除的记录"));
        return;
    }

    if (QMessageBox::question(this, QString::fromUtf8("确认删除"),
        QString::fromUtf8("确定要删除选中的 %1 条记录吗？").arg(ids.count()),
        QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(db);
    db.transaction();
    
    for (const QString &id : ids) {
        query.prepare("UPDATE software_main_table SET status = 0 WHERE software_id = ?");
        query.addBindValue(id);
        if (!query.exec()) {
            db.rollback();
            showErrorMessage(QString::fromUtf8("删除失败"), query.lastError().text());
            return;
        }
    }
    
    db.commit();
    showInfoMessage(QString::fromUtf8("删除成功"), QString::fromUtf8("已删除 %1 条记录").arg(ids.count()));
    loadDataFromDatabase();
}

void Software_TableDisplay::onSelectAllClicked(bool checked)
{
    QString text = checked ? checkBoxChecked : checkBoxUnchecked;
    for (int row = 0; row < model->rowCount(); ++row) {
        model->item(row, 0)->setText(text);
    }
    ui->selectedCountLabel->setText(QString::fromUtf8("已选中: %1 项").arg(checked ? model->rowCount() : 0));
}

QString Software_TableDisplay::generateNewSoftwareId()
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
    return QString("SID%1").arg(timestamp);
}

int Software_TableDisplay::getSelectedCount()
{
    int count = 0;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->item(row, 0)->text() == checkBoxChecked) count++;
    }
    return count;
}

QList<QString> Software_TableDisplay::getSelectedSoftwareIds()
{
    QList<QString> ids;
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->item(row, 0)->text() == checkBoxChecked) {
            ids.append(model->item(row, 0)->data(Qt::UserRole).toString());
        }
    }
    return ids;
}

// ==================== 辅助方法 ====================

bool Software_TableDisplay::checkDatabaseConnection()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("数据库连接已断开"));
            return false;
        }
    }
    return true;
}

void Software_TableDisplay::showErrorMessage(const QString &title, const QString &message)
{
    QMessageBox::critical(this, title, message);
}

void Software_TableDisplay::showInfoMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

void Software_TableDisplay::refreshTable()
{
    loadDataFromDatabase();
}
// ============================================================
// Software_TableDisplay 导入导出功能实现
// 本文件需要合并到 Software_TableDisplay.cpp 末尾
// ============================================================

// ==================== 导入Excel ====================

void Software_TableDisplay::onImportExcelClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, QString::fromUtf8("选择Excel文件"),
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                   QString::fromUtf8("Excel文件 (*.xlsx *.xls)"));
    if (fileName.isEmpty()) {
        return;
    }

    if (!QFile::exists(fileName)) {
        showErrorMessage(QString::fromUtf8("文件错误"), QString::fromUtf8("选择的文件不存在！"));
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (importFromExcel(fileName)) {
            showInfoMessage(QString::fromUtf8("导入成功"), QString::fromUtf8("Excel数据导入成功！"));
            loadDataFromDatabase();
        } else {
            showErrorMessage(QString::fromUtf8("导入失败"), QString::fromUtf8("Excel数据导入失败！"));
        }
    } catch (const std::exception& e) {
        showErrorMessage(QString::fromUtf8("导入异常"), QString::fromUtf8("导入过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

bool Software_TableDisplay::importFromExcel(const QString &fileName)
{
    if (!checkDatabaseConnection()) {
        return false;
    }

    QXlsx::Document xlsx(fileName);
    if (!xlsx.load()) {
        showErrorMessage(QString::fromUtf8("文件错误"), QString::fromUtf8("无法打开Excel文件，请检查文件格式！"));
        return false;
    }

    QString errorMsg;
    if (!validateImportData(xlsx, errorMsg)) {
        showErrorMessage(QString::fromUtf8("数据验证失败"), errorMsg);
        return false;
    }

    if (!db.transaction()) {
        showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("无法开始事务: ") + db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool success = true;
    int totalImported = 0;

    try {
        int mainCount = 0, devCount = 0, projCount = 0, detailCount = 0, changeCount = 0;

        if (!importMainTableData(xlsx, db, query, mainCount)) {
            success = false;
        } else {
            totalImported += mainCount;
        }

        if (success && !importDeveloperData(xlsx, db, query, devCount)) {
            success = false;
        } else {
            totalImported += devCount;
        }

        if (success && !importProjectData(xlsx, db, query, projCount)) {
            success = false;
        } else {
            totalImported += projCount;
        }

        if (success && !importDetailData(xlsx, db, query, detailCount)) {
            success = false;
        } else {
            totalImported += detailCount;
        }

        if (success && !importChangeRecordData(xlsx, db, query, changeCount)) {
            success = false;
        } else {
            totalImported += changeCount;
        }

        qDebug() << QString("导入统计 - 软件:%1, 开发者:%2, 项目:%3, 详情:%4, 记录:%5, 总计:%6")
                    .arg(mainCount).arg(devCount).arg(projCount).arg(detailCount).arg(changeCount).arg(totalImported);

    } catch (const std::exception& e) {
        success = false;
        showErrorMessage(QString::fromUtf8("导入异常"), QString::fromUtf8("导入过程中发生异常: %1").arg(e.what()));
    }

    if (success) {
        if (db.commit()) {
            showInfoMessage(QString::fromUtf8("导入成功"), QString::fromUtf8("成功导入 %1 条数据").arg(totalImported));
            return true;
        } else {
            showErrorMessage(QString::fromUtf8("提交失败"), QString::fromUtf8("提交事务失败: ") + db.lastError().text());
            db.rollback();
            return false;
        }
    } else {
        db.rollback();
        return false;
    }
}

bool Software_TableDisplay::importMainTableData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("软件基本信息")));
    if (!sheet) {
        showErrorMessage(QString::fromUtf8("数据错误"), QString::fromUtf8("Excel文件中缺少'软件基本信息'工作表！"));
        return false;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString softwareId = safeReadString(sheet, row, 1);
        if (softwareId.isEmpty()) {
            break;
        }

        if (!softwareId.startsWith("SID")) {
            showErrorMessage(QString::fromUtf8("数据错误"), QString::fromUtf8("第%1行: 软件ID格式不正确，应以SID开头").arg(row));
            return false;
        }

        QString softwareName = safeReadString(sheet, row, 2);
        if (softwareName.isEmpty()) {
            showErrorMessage(QString::fromUtf8("数据错误"), QString::fromUtf8("第%1行: 软件名称不能为空").arg(row));
            return false;
        }

        // 检查是否已存在
        query.prepare("SELECT COUNT(*) FROM software_main_table WHERE software_id = ?");
        query.addBindValue(softwareId);
        if (!query.exec()) {
            showErrorMessage(QString::fromUtf8("数据库错误"), QString::fromUtf8("检查软件ID失败: ") + query.lastError().text());
            return false;
        }
        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE software_main_table SET "
                  "software_name = ?, author = ?, image_path = ?, compiler_env = ?, "
                  "software_type = ?, description = ?, current_version = ?, "
                  "exe_path = ?, launch_type = ?, status = 1, updated_at = CURRENT_TIMESTAMP "
                  "WHERE software_id = ?";
        } else {
            sql = "INSERT INTO software_main_table "
                  "(software_id, software_name, author, image_path, compiler_env, "
                  "software_type, description, current_version, exe_path, launch_type, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(softwareName);
            query.addBindValue(safeReadString(sheet, row, 3)); // author
            query.addBindValue(safeReadString(sheet, row, 4)); // image_path
            query.addBindValue(safeReadString(sheet, row, 5)); // compiler_env
            query.addBindValue(safeReadString(sheet, row, 6)); // software_type
            query.addBindValue(safeReadString(sheet, row, 7)); // description
            query.addBindValue(safeReadString(sheet, row, 8)); // current_version
            query.addBindValue(safeReadString(sheet, row, 9)); // exe_path
            query.addBindValue(safeReadInt(sheet, row, 10));   // launch_type
            query.addBindValue(softwareId);
        } else {
            query.addBindValue(softwareId);
            query.addBindValue(softwareName);
            query.addBindValue(safeReadString(sheet, row, 3));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
            query.addBindValue(safeReadString(sheet, row, 8));
            query.addBindValue(safeReadString(sheet, row, 9));
            query.addBindValue(safeReadInt(sheet, row, 10));
        }

        if (!query.exec()) {
            showErrorMessage(QString::fromUtf8("导入失败"),
                QString::fromUtf8("第%1行: 导入软件 '%2' 失败: %3").arg(row).arg(softwareId).arg(query.lastError().text()));
            return false;
        }

        importedCount++;
        row++;
    }

    qDebug() << "成功导入" << importedCount << "条软件基本信息";
    return true;
}

bool Software_TableDisplay::importDeveloperData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("开发者信息")));
    if (!sheet) {
        qDebug() << "Excel文件中没有'开发者信息'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString softwareId = safeReadString(sheet, row, 1);
        QString developerId = safeReadString(sheet, row, 2);

        if (softwareId.isEmpty() || developerId.isEmpty()) {
            break;
        }

        // 检查是否已存在
        query.prepare("SELECT COUNT(*) FROM software_developer_table WHERE software_id = ? AND developer_id = ?");
        query.addBindValue(softwareId);
        query.addBindValue(developerId);
        if (!query.exec()) {
            return false;
        }
        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE software_developer_table SET "
                  "developer_name = ?, developer_role = ?, department = ?, contact = ?, "
                  "join_date = ?, contribution = ?, remarks = ?, status = 1 "
                  "WHERE software_id = ? AND developer_id = ?";
        } else {
            sql = "INSERT INTO software_developer_table "
                  "(software_id, developer_id, developer_name, developer_role, department, "
                  "contact, join_date, contribution, remarks, status) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(safeReadString(sheet, row, 3)); // developer_name
            query.addBindValue(safeReadString(sheet, row, 4)); // developer_role
            query.addBindValue(safeReadString(sheet, row, 5)); // department
            query.addBindValue(safeReadString(sheet, row, 6)); // contact
            query.addBindValue(safeReadDate(sheet, row, 7).toString("yyyy-MM-dd")); // join_date
            query.addBindValue(safeReadString(sheet, row, 8)); // contribution
            query.addBindValue(safeReadString(sheet, row, 9)); // remarks
            query.addBindValue(softwareId);
            query.addBindValue(developerId);
        } else {
            query.addBindValue(softwareId);
            query.addBindValue(developerId);
            query.addBindValue(safeReadString(sheet, row, 3));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadDate(sheet, row, 7).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadString(sheet, row, 8));
            query.addBindValue(safeReadString(sheet, row, 9));
        }

        if (!query.exec()) {
            qDebug() << "导入开发者失败:" << query.lastError().text();
        } else {
            importedCount++;
        }
        row++;
    }

    return true;
}

bool Software_TableDisplay::importProjectData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("应用项目")));
    if (!sheet) {
        qDebug() << "Excel文件中没有'应用项目'工作表，跳过导入";
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString softwareId = safeReadString(sheet, row, 1);
        QString projectId = safeReadString(sheet, row, 2);

        if (softwareId.isEmpty() || projectId.isEmpty()) {
            break;
        }

        query.prepare("SELECT COUNT(*) FROM software_project_table WHERE software_id = ? AND project_id = ?");
        query.addBindValue(softwareId);
        query.addBindValue(projectId);
        if (!query.exec()) return false;
        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE software_project_table SET "
                  "project_name = ?, project_code = ?, project_description = ?, customer_name = ?, "
                  "project_location = ?, start_date = ?, end_date = ?, budget = ?, status = ?, remarks = ? "
                  "WHERE software_id = ? AND project_id = ?";
        } else {
            sql = "INSERT INTO software_project_table "
                  "(software_id, project_id, project_name, project_code, project_description, "
                  "customer_name, project_location, start_date, end_date, budget, status, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(safeReadString(sheet, row, 3));  // project_name
            query.addBindValue(safeReadString(sheet, row, 4));  // project_code
            query.addBindValue(safeReadString(sheet, row, 5));  // project_description
            query.addBindValue(safeReadString(sheet, row, 6));  // customer_name
            query.addBindValue(safeReadString(sheet, row, 7));  // project_location
            query.addBindValue(safeReadDate(sheet, row, 8).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadDate(sheet, row, 9).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadDouble(sheet, row, 10)); // budget
            query.addBindValue(safeReadString(sheet, row, 11)); // status
            query.addBindValue(safeReadString(sheet, row, 12)); // remarks
            query.addBindValue(softwareId);
            query.addBindValue(projectId);
        } else {
            query.addBindValue(softwareId);
            query.addBindValue(projectId);
            query.addBindValue(safeReadString(sheet, row, 3));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
            query.addBindValue(safeReadDate(sheet, row, 8).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadDate(sheet, row, 9).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadDouble(sheet, row, 10));
            query.addBindValue(safeReadString(sheet, row, 11));
            query.addBindValue(safeReadString(sheet, row, 12));
        }

        if (!query.exec()) {
            qDebug() << "导入项目失败:" << query.lastError().text();
        } else {
            importedCount++;
        }
        row++;
    }

    return true;
}

bool Software_TableDisplay::importDetailData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("软件详情")));
    if (!sheet) {
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString softwareId = safeReadString(sheet, row, 1);
        if (softwareId.isEmpty()) break;

        query.prepare("SELECT COUNT(*) FROM software_detail_table WHERE software_id = ?");
        query.addBindValue(softwareId);
        if (!query.exec()) return false;
        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE software_detail_table SET "
                  "technical_parameters = ?, design_features = ?, application_scenarios = ?, "
                  "maintenance_info = ?, safety_requirements = ?, installation_guide = ?, "
                  "operation_manual = ?, dependencies = ? "
                  "WHERE software_id = ?";
        } else {
            sql = "INSERT INTO software_detail_table "
                  "(software_id, technical_parameters, design_features, application_scenarios, "
                  "maintenance_info, safety_requirements, installation_guide, operation_manual, dependencies) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(safeReadString(sheet, row, 2));
            query.addBindValue(safeReadString(sheet, row, 3));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
            query.addBindValue(safeReadString(sheet, row, 8));
            query.addBindValue(safeReadString(sheet, row, 9));
            query.addBindValue(softwareId);
        } else {
            query.addBindValue(softwareId);
            query.addBindValue(safeReadString(sheet, row, 2));
            query.addBindValue(safeReadString(sheet, row, 3));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
            query.addBindValue(safeReadString(sheet, row, 8));
            query.addBindValue(safeReadString(sheet, row, 9));
        }

        if (query.exec()) importedCount++;
        row++;
    }

    return true;
}

bool Software_TableDisplay::importChangeRecordData(QXlsx::Document &xlsx, QSqlDatabase &db, QSqlQuery &query, int &importedCount)
{
    Q_UNUSED(db);
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("更改记录")));
    if (!sheet) {
        return true;
    }

    int row = 2;
    importedCount = 0;

    while (true) {
        QString softwareId = safeReadString(sheet, row, 1);
        QString version = safeReadString(sheet, row, 2);
        if (softwareId.isEmpty() || version.isEmpty()) break;

        query.prepare("SELECT COUNT(*) FROM software_change_record_table WHERE software_id = ? AND version = ?");
        query.addBindValue(softwareId);
        query.addBindValue(version);
        if (!query.exec()) return false;
        query.next();
        bool exists = query.value(0).toInt() > 0;

        QString sql;
        if (exists) {
            sql = "UPDATE software_change_record_table SET "
                  "change_date = ?, change_content = ?, change_author = ?, change_type = ?, remarks = ? "
                  "WHERE software_id = ? AND version = ?";
        } else {
            sql = "INSERT INTO software_change_record_table "
                  "(software_id, version, change_date, change_content, change_author, change_type, remarks) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)";
        }

        query.prepare(sql);

        if (exists) {
            query.addBindValue(safeReadDate(sheet, row, 3).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
            query.addBindValue(softwareId);
            query.addBindValue(version);
        } else {
            query.addBindValue(softwareId);
            query.addBindValue(version);
            query.addBindValue(safeReadDate(sheet, row, 3).toString("yyyy-MM-dd"));
            query.addBindValue(safeReadString(sheet, row, 4));
            query.addBindValue(safeReadString(sheet, row, 5));
            query.addBindValue(safeReadString(sheet, row, 6));
            query.addBindValue(safeReadString(sheet, row, 7));
        }

        if (query.exec()) importedCount++;
        row++;
    }

    return true;
}

// ==================== 导出Excel ====================

void Software_TableDisplay::onExportExcelClicked()
{
    QString defaultName = QString::fromUtf8("软件表格设计数据_%1.xlsx").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString fileName = QFileDialog::getSaveFileName(this, QString::fromUtf8("导出Excel文件"),
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
                                                   QString::fromUtf8("Excel文件 (*.xlsx)"));
    if (fileName.isEmpty()) return;

    if (!fileName.endsWith(".xlsx", Qt::CaseInsensitive)) {
        fileName += ".xlsx";
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (exportToExcel(fileName)) {
            showInfoMessage(QString::fromUtf8("导出成功"), QString::fromUtf8("数据已成功导出到: %1").arg(fileName));
        } else {
            showErrorMessage(QString::fromUtf8("导出失败"), QString::fromUtf8("数据导出失败！"));
        }
    } catch (const std::exception& e) {
        showErrorMessage(QString::fromUtf8("导出异常"), QString::fromUtf8("导出过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

bool Software_TableDisplay::exportToExcel(const QString &fileName)
{
    if (!checkDatabaseConnection()) return false;

    QXlsx::Document xlsx;
    int totalExported = 0;
    int mainCount = 0, devCount = 0, projCount = 0, detailCount = 0, changeCount = 0;

    exportMainTableData(xlsx, mainCount);
    exportDeveloperData(xlsx, devCount);
    exportProjectData(xlsx, projCount);
    exportDetailData(xlsx, detailCount);
    exportChangeRecordData(xlsx, changeCount);

    totalExported = mainCount + devCount + projCount + detailCount + changeCount;

    if (xlsx.saveAs(fileName)) {
        qDebug() << QString("导出统计 - 软件:%1, 开发者:%2, 项目:%3, 详情:%4, 记录:%5, 总计:%6")
                    .arg(mainCount).arg(devCount).arg(projCount).arg(detailCount).arg(changeCount).arg(totalExported);
        return true;
    } else {
        showErrorMessage(QString::fromUtf8("保存失败"), QString::fromUtf8("无法保存Excel文件！"));
        return false;
    }
}

void Software_TableDisplay::exportMainTableData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet(QString::fromUtf8("软件基本信息"));
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QStringList headers = {QString::fromUtf8("软件ID"), QString::fromUtf8("软件名称"), QString::fromUtf8("作者"), 
                           QString::fromUtf8("图片路径"), QString::fromUtf8("编译器环境"), QString::fromUtf8("软件类型"),
                           QString::fromUtf8("软件描述"), QString::fromUtf8("当前版本"), QString::fromUtf8("exe路径"), 
                           QString::fromUtf8("启动方式")};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    QSqlQuery query(db);
    QString sql = "SELECT software_id, software_name, author, image_path, compiler_env, "
                  "software_type, description, current_version, exe_path, launch_type "
                  "FROM software_main_table WHERE status = 1 ORDER BY create_time DESC";

    if (query.exec(sql)) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("software_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("software_name").toString(), dataFormat);
            sheet->write(row, 3, query.value("author").toString(), dataFormat);
            sheet->write(row, 4, query.value("image_path").toString(), dataFormat);
            sheet->write(row, 5, query.value("compiler_env").toString(), dataFormat);
            sheet->write(row, 6, query.value("software_type").toString(), dataFormat);
            sheet->write(row, 7, query.value("description").toString(), dataFormat);
            sheet->write(row, 8, query.value("current_version").toString(), dataFormat);
            sheet->write(row, 9, query.value("exe_path").toString(), dataFormat);
            sheet->write(row, 10, query.value("launch_type").toInt(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
    }
}

void Software_TableDisplay::exportDeveloperData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet(QString::fromUtf8("开发者信息"));
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {QString::fromUtf8("软件ID"), QString::fromUtf8("开发者ID"), QString::fromUtf8("姓名"),
                           QString::fromUtf8("角色"), QString::fromUtf8("部门"), QString::fromUtf8("联系方式"),
                           QString::fromUtf8("加入日期"), QString::fromUtf8("贡献说明"), QString::fromUtf8("备注")};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    QSqlQuery query(db);
    if (query.exec("SELECT * FROM software_developer_table WHERE status = 1 ORDER BY software_id, developer_id")) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("software_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("developer_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("developer_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("developer_role").toString(), dataFormat);
            sheet->write(row, 5, query.value("department").toString(), dataFormat);
            sheet->write(row, 6, query.value("contact").toString(), dataFormat);
            sheet->write(row, 7, query.value("join_date").toString(), dataFormat);
            sheet->write(row, 8, query.value("contribution").toString(), dataFormat);
            sheet->write(row, 9, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
    }
}

void Software_TableDisplay::exportProjectData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet(QString::fromUtf8("应用项目"));
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {QString::fromUtf8("软件ID"), QString::fromUtf8("项目ID"), QString::fromUtf8("项目名称"),
                           QString::fromUtf8("项目编号"), QString::fromUtf8("项目描述"), QString::fromUtf8("客户名称"),
                           QString::fromUtf8("项目地点"), QString::fromUtf8("开始日期"), QString::fromUtf8("结束日期"),
                           QString::fromUtf8("项目预算"), QString::fromUtf8("状态"), QString::fromUtf8("备注")};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }

    QSqlQuery query(db);
    if (query.exec("SELECT * FROM software_project_table ORDER BY software_id, start_date DESC")) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("software_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("project_id").toString(), dataFormat);
            sheet->write(row, 3, query.value("project_name").toString(), dataFormat);
            sheet->write(row, 4, query.value("project_code").toString(), dataFormat);
            sheet->write(row, 5, query.value("project_description").toString(), dataFormat);
            sheet->write(row, 6, query.value("customer_name").toString(), dataFormat);
            sheet->write(row, 7, query.value("project_location").toString(), dataFormat);
            sheet->write(row, 8, query.value("start_date").toString(), dataFormat);
            sheet->write(row, 9, query.value("end_date").toString(), dataFormat);
            sheet->write(row, 10, query.value("budget").toDouble(), dataFormat);
            sheet->write(row, 11, query.value("status").toString(), dataFormat);
            sheet->write(row, 12, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
    }
}

void Software_TableDisplay::exportDetailData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet(QString::fromUtf8("软件详情"));
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {QString::fromUtf8("软件ID"), QString::fromUtf8("技术参数"), QString::fromUtf8("设计特点"),
                           QString::fromUtf8("应用场景"), QString::fromUtf8("维护信息"), QString::fromUtf8("安全要求"),
                           QString::fromUtf8("安装指南"), QString::fromUtf8("操作手册"), QString::fromUtf8("依赖项")};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 20);
    }

    QSqlQuery query(db);
    if (query.exec("SELECT * FROM software_detail_table ORDER BY software_id")) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("software_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("technical_parameters").toString(), dataFormat);
            sheet->write(row, 3, query.value("design_features").toString(), dataFormat);
            sheet->write(row, 4, query.value("application_scenarios").toString(), dataFormat);
            sheet->write(row, 5, query.value("maintenance_info").toString(), dataFormat);
            sheet->write(row, 6, query.value("safety_requirements").toString(), dataFormat);
            sheet->write(row, 7, query.value("installation_guide").toString(), dataFormat);
            sheet->write(row, 8, query.value("operation_manual").toString(), dataFormat);
            sheet->write(row, 9, query.value("dependencies").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
    }
}

void Software_TableDisplay::exportChangeRecordData(QXlsx::Document &xlsx, int &exportedCount)
{
    xlsx.addSheet(QString::fromUtf8("更改记录"));
    QXlsx::Worksheet *sheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    if (!sheet) return;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(200, 200, 200));

    QStringList headers = {QString::fromUtf8("软件ID"), QString::fromUtf8("版本号"), QString::fromUtf8("更改日期"),
                           QString::fromUtf8("更改内容"), QString::fromUtf8("更改人"), QString::fromUtf8("更改类型"),
                           QString::fromUtf8("备注")};
    for (int col = 0; col < headers.size(); ++col) {
        sheet->write(1, col + 1, headers[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }

    QSqlQuery query(db);
    if (query.exec("SELECT * FROM software_change_record_table ORDER BY software_id, change_date DESC")) {
        int row = 2;
        QXlsx::Format dataFormat;
        dataFormat.setFontSize(10);

        while (query.next()) {
            sheet->write(row, 1, query.value("software_id").toString(), dataFormat);
            sheet->write(row, 2, query.value("version").toString(), dataFormat);
            sheet->write(row, 3, query.value("change_date").toString(), dataFormat);
            sheet->write(row, 4, query.value("change_content").toString(), dataFormat);
            sheet->write(row, 5, query.value("change_author").toString(), dataFormat);
            sheet->write(row, 6, query.value("change_type").toString(), dataFormat);
            sheet->write(row, 7, query.value("remarks").toString(), dataFormat);
            row++;
        }
        exportedCount = row - 2;
    }
}

// ==================== 下载模板 ====================

void Software_TableDisplay::onDownloadTemplateClicked()
{
    QString defaultName = QString::fromUtf8("软件表格设计_导入模板.xlsx");
    QString fileName = QFileDialog::getSaveFileName(this, QString::fromUtf8("保存导入模板"),
                                                   QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/" + defaultName,
                                                   QString::fromUtf8("Excel文件 (*.xlsx)"));
    if (fileName.isEmpty()) return;

    if (!fileName.endsWith(".xlsx", Qt::CaseInsensitive)) {
        fileName += ".xlsx";
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    try {
        if (createTemplateFile(fileName)) {
            showInfoMessage(QString::fromUtf8("下载成功"), QString::fromUtf8("模板文件已保存到: %1").arg(fileName));
        } else {
            showErrorMessage(QString::fromUtf8("下载失败"), QString::fromUtf8("模板文件创建失败！"));
        }
    } catch (const std::exception& e) {
        showErrorMessage(QString::fromUtf8("下载异常"), QString::fromUtf8("创建模板过程中发生异常: %1").arg(e.what()));
    }

    QApplication::restoreOverrideCursor();
}

bool Software_TableDisplay::createTemplateFile(const QString &fileName)
{
    QXlsx::Document xlsx;

    QXlsx::Format headerFormat;
    headerFormat.setFontBold(true);
    headerFormat.setFontSize(12);
    headerFormat.setFillPattern(QXlsx::Format::PatternSolid);
    headerFormat.setPatternBackgroundColor(QColor(180, 180, 180));
    headerFormat.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QXlsx::Format exampleFormat;
    exampleFormat.setFontSize(10);
    exampleFormat.setFontItalic(true);
    exampleFormat.setPatternBackgroundColor(QColor(240, 240, 240));

    // 1. 软件基本信息
    xlsx.addSheet(QString::fromUtf8("软件基本信息"));
    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QStringList mainHeaders = {QString::fromUtf8("软件ID"), QString::fromUtf8("软件名称"), QString::fromUtf8("作者"),
                               QString::fromUtf8("图片路径"), QString::fromUtf8("编译器环境"), QString::fromUtf8("软件类型"),
                               QString::fromUtf8("软件描述"), QString::fromUtf8("当前版本"), QString::fromUtf8("exe路径"),
                               QString::fromUtf8("启动方式(0-6)")};
    for (int col = 0; col < mainHeaders.size(); ++col) {
        if (mainSheet) mainSheet->write(1, col + 1, mainHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }
    if (mainSheet) {
        mainSheet->write(2, 1, "SID20231201001", exampleFormat);
        mainSheet->write(2, 2, QString::fromUtf8("示例软件"), exampleFormat);
        mainSheet->write(2, 3, QString::fromUtf8("张三"), exampleFormat);
        mainSheet->write(2, 4, "/images/example.png", exampleFormat);
        mainSheet->write(2, 5, "Qt 5.15 + MSVC2019", exampleFormat);
        mainSheet->write(2, 6, QString::fromUtf8("数据显示"), exampleFormat);
        mainSheet->write(2, 7, QString::fromUtf8("这是一个示例软件描述"), exampleFormat);
        mainSheet->write(2, 8, "V1.0", exampleFormat);
        mainSheet->write(2, 9, "D:/Software/Example.exe", exampleFormat);
        mainSheet->write(2, 10, 0, exampleFormat);
    }

    // 2. 开发者信息
    xlsx.addSheet(QString::fromUtf8("开发者信息"));
    QXlsx::Worksheet *devSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QStringList devHeaders = {QString::fromUtf8("软件ID"), QString::fromUtf8("开发者ID"), QString::fromUtf8("姓名"),
                              QString::fromUtf8("角色"), QString::fromUtf8("部门"), QString::fromUtf8("联系方式"),
                              QString::fromUtf8("加入日期"), QString::fromUtf8("贡献说明"), QString::fromUtf8("备注")};
    for (int col = 0; col < devHeaders.size(); ++col) {
        if (devSheet) devSheet->write(1, col + 1, devHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }
    if (devSheet) {
        devSheet->write(2, 1, "SID20231201001", exampleFormat);
        devSheet->write(2, 2, "DEV001", exampleFormat);
        devSheet->write(2, 3, QString::fromUtf8("张三"), exampleFormat);
        devSheet->write(2, 4, QString::fromUtf8("主开发"), exampleFormat);
        devSheet->write(2, 5, QString::fromUtf8("测控部"), exampleFormat);
        devSheet->write(2, 6, "13800138000", exampleFormat);
        devSheet->write(2, 7, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
        devSheet->write(2, 8, QString::fromUtf8("核心功能开发"), exampleFormat);
        devSheet->write(2, 9, "", exampleFormat);
    }

    // 3. 应用项目
    xlsx.addSheet(QString::fromUtf8("应用项目"));
    QXlsx::Worksheet *projSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QStringList projHeaders = {QString::fromUtf8("软件ID"), QString::fromUtf8("项目ID"), QString::fromUtf8("项目名称"),
                               QString::fromUtf8("项目编号"), QString::fromUtf8("项目描述"), QString::fromUtf8("客户名称"),
                               QString::fromUtf8("项目地点"), QString::fromUtf8("开始日期"), QString::fromUtf8("结束日期"),
                               QString::fromUtf8("项目预算"), QString::fromUtf8("状态"), QString::fromUtf8("备注")};
    for (int col = 0; col < projHeaders.size(); ++col) {
        if (projSheet) projSheet->write(1, col + 1, projHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 12);
    }
    if (projSheet) {
        projSheet->write(2, 1, "SID20231201001", exampleFormat);
        projSheet->write(2, 2, "PROJ001", exampleFormat);
        projSheet->write(2, 3, QString::fromUtf8("示例项目"), exampleFormat);
        projSheet->write(2, 4, "PROJ-2023-001", exampleFormat);
        projSheet->write(2, 5, QString::fromUtf8("这是一个示例项目"), exampleFormat);
        projSheet->write(2, 6, QString::fromUtf8("示例客户"), exampleFormat);
        projSheet->write(2, 7, QString::fromUtf8("北京"), exampleFormat);
        projSheet->write(2, 8, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
        projSheet->write(2, 9, QDate::currentDate().addDays(30).toString("yyyy-MM-dd"), exampleFormat);
        projSheet->write(2, 10, 100000.0, exampleFormat);
        projSheet->write(2, 11, QString::fromUtf8("进行中"), exampleFormat);
        projSheet->write(2, 12, QString::fromUtf8("示例备注"), exampleFormat);
    }

    // 4. 软件详情
    xlsx.addSheet(QString::fromUtf8("软件详情"));
    QXlsx::Worksheet *detailSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QStringList detailHeaders = {QString::fromUtf8("软件ID"), QString::fromUtf8("技术参数"), QString::fromUtf8("设计特点"),
                                 QString::fromUtf8("应用场景"), QString::fromUtf8("维护信息"), QString::fromUtf8("安全要求"),
                                 QString::fromUtf8("安装指南"), QString::fromUtf8("操作手册"), QString::fromUtf8("依赖项")};
    for (int col = 0; col < detailHeaders.size(); ++col) {
        if (detailSheet) detailSheet->write(1, col + 1, detailHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 20);
    }
    if (detailSheet) {
        detailSheet->write(2, 1, "SID20231201001", exampleFormat);
        detailSheet->write(2, 2, QString::fromUtf8("开发语言：C++/Qt"), exampleFormat);
        detailSheet->write(2, 3, QString::fromUtf8("模块化设计"), exampleFormat);
        detailSheet->write(2, 4, QString::fromUtf8("航空测试系统"), exampleFormat);
        detailSheet->write(2, 5, QString::fromUtf8("定期检查"), exampleFormat);
        detailSheet->write(2, 6, QString::fromUtf8("数据加密"), exampleFormat);
        detailSheet->write(2, 7, QString::fromUtf8("安装步骤说明"), exampleFormat);
        detailSheet->write(2, 8, QString::fromUtf8("操作手册说明"), exampleFormat);
        detailSheet->write(2, 9, "Qt5Core.dll", exampleFormat);
    }

    // 5. 更改记录
    xlsx.addSheet(QString::fromUtf8("更改记录"));
    QXlsx::Worksheet *changeSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.currentWorksheet());
    QStringList changeHeaders = {QString::fromUtf8("软件ID"), QString::fromUtf8("版本号"), QString::fromUtf8("更改日期"),
                                 QString::fromUtf8("更改内容"), QString::fromUtf8("更改人"), QString::fromUtf8("更改类型"),
                                 QString::fromUtf8("备注")};
    for (int col = 0; col < changeHeaders.size(); ++col) {
        if (changeSheet) changeSheet->write(1, col + 1, changeHeaders[col], headerFormat);
        xlsx.setColumnWidth(col + 1, col + 1, 15);
    }
    if (changeSheet) {
        changeSheet->write(2, 1, "SID20231201001", exampleFormat);
        changeSheet->write(2, 2, "V1.0", exampleFormat);
        changeSheet->write(2, 3, QDate::currentDate().toString("yyyy-MM-dd"), exampleFormat);
        changeSheet->write(2, 4, QString::fromUtf8("初始版本发布"), exampleFormat);
        changeSheet->write(2, 5, QString::fromUtf8("张三"), exampleFormat);
        changeSheet->write(2, 6, QString::fromUtf8("功能新增"), exampleFormat);
        changeSheet->write(2, 7, QString::fromUtf8("初始版本"), exampleFormat);
    }

    if (xlsx.saveAs(fileName)) {
        qDebug() << "模板文件创建成功:" << fileName;
        return true;
    }
    return false;
}

// ==================== 数据验证和辅助方法 ====================

bool Software_TableDisplay::validateImportData(QXlsx::Document &xlsx, QString &errorMsg)
{
    if (!xlsx.sheet(QString::fromUtf8("软件基本信息"))) {
        errorMsg = QString::fromUtf8("Excel文件中缺少'软件基本信息'工作表！");
        return false;
    }

    QXlsx::Worksheet *mainSheet = dynamic_cast<QXlsx::Worksheet*>(xlsx.sheet(QString::fromUtf8("软件基本信息")));
    QString firstSoftwareId = safeReadString(mainSheet, 2, 1);
    if (firstSoftwareId.isEmpty()) {
        errorMsg = QString::fromUtf8("软件基本信息表中没有数据！");
        return false;
    }

    if (!firstSoftwareId.startsWith("SID")) {
        errorMsg = QString::fromUtf8("软件ID格式不正确，应以SID开头！");
        return false;
    }

    return true;
}

QVariant Software_TableDisplay::safeReadCell(QXlsx::Worksheet *sheet, int row, int col)
{
    if (!sheet) return QVariant();
    return sheet->read(row, col);
}

QString Software_TableDisplay::safeReadString(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    return value.toString().trimmed();
}

int Software_TableDisplay::safeReadInt(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    int result = value.toInt(&ok);
    return ok ? result : 0;
}

double Software_TableDisplay::safeReadDouble(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);
    bool ok;
    double result = value.toDouble(&ok);
    return ok ? result : 0.0;
}

QDate Software_TableDisplay::safeReadDate(QXlsx::Worksheet *sheet, int row, int col)
{
    QVariant value = safeReadCell(sheet, row, col);

    if (value.canConvert<QDate>()) {
        return value.toDate();
    }

    QString dateStr = value.toString().trimmed();
    if (!dateStr.isEmpty()) {
        QDate date = QDate::fromString(dateStr, "yyyy-MM-dd");
        if (date.isValid()) return date;

        date = QDate::fromString(dateStr, "yyyy/MM/dd");
        if (date.isValid()) return date;
    }

    return QDate();
}

QString Software_TableDisplay::getNextProjectId(const QString &softwareId)
{
    QSqlQuery query(db);
    query.prepare("SELECT project_id FROM software_project_table WHERE software_id = ? ORDER BY project_id DESC LIMIT 1");
    query.addBindValue(softwareId);
    
    if (query.exec() && query.next()) {
        QString lastId = query.value(0).toString();
        int num = lastId.mid(4).toInt() + 1;
        return QString("PROJ%1").arg(num, 3, 10, QChar('0'));
    }
    return "PROJ001";
}

QString Software_TableDisplay::getNextVersion(const QString &softwareId)
{
    QSqlQuery query(db);
    query.prepare("SELECT version FROM software_change_record_table WHERE software_id = ? ORDER BY change_date DESC LIMIT 1");
    query.addBindValue(softwareId);
    
    if (query.exec() && query.next()) {
        QString lastVer = query.value(0).toString();
        if (lastVer.startsWith("V")) {
            QString numPart = lastVer.mid(1);
            QStringList parts = numPart.split(".");
            if (parts.size() >= 2) {
                int minor = parts[1].toInt() + 1;
                return QString("V%1.%2").arg(parts[0]).arg(minor);
            }
        }
    }
    return "V1.0";
}
