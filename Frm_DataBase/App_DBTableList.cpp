#include "App_DBTableList.h"

// ========== 机柜主表 ==========
QString App_DBTableList::Composition_ColumnName = QString::fromUtf8("选择,序号,产品ID,机柜名称,作者,产品图片,定制公司,创建时间,机柜类型,产品组成,应用项目,产品详情,产品描述,操作");
QString App_DBTableList::Composition_ColumnWidth = "50,50,100,150,100,100,150,150,100,80,80,100,400,80";

// 机柜-产品组成
QString App_DBTableList::ChanZ_ColumnName = QString::fromUtf8("序号,产品配件,生产厂家,产品编号,备注");
QString App_DBTableList::ChanZ_ColumnWidth = "50,200,150,150,300";

// 机柜-应用项目
QString App_DBTableList::YingX_ColumnName = QString::fromUtf8("序号,项目,项目编号,项目描述,备注");
QString App_DBTableList::YingX_ColumnWidth = "50,200,150,300,300";

// 机柜-产品详情
QString App_DBTableList::ProductDetail_ColumnName = QString::fromUtf8("序号,组成部分,规格型号,数量,单位,备注说明");
QString App_DBTableList::ProductDetail_ColumnWidth = "50,200,150,80,80,300";

// 机柜-更改记录
QString App_DBTableList::ChangeRecord_ColumnName = QString    ::fromUtf8("序号,版本,修改时间,修改内容,修改人,审核状态");
QString App_DBTableList::ChangeRecord_ColumnWidth = "50,80,120,300,100,80";

// 机柜-编辑对话框
QString App_DBTableList::EditDialog_ColumnName = QString::fromUtf8("序号,字段名称,字段值,字段类型,备注");
QString App_DBTableList::EditDialog_ColumnWidth = "50,150,300,100,200";

// ========== 便携式工控机相关表（去除作者字段）==========
// 便携式工控机主表：选择,序号,产品ID,工控机名称,产品图片,定制公司,创建时间,工控机型号,产品组成,应用项目,产品详情,产品描述,操作
QString App_DBTableList::Industrial_ColumnName = QString::fromUtf8("选择,序号,产品ID,工控机名称,产品图片,定制公司,创建时间,工控机型号,产品组成,应用项目,产品详情,产品描述,操作");
QString App_DBTableList::Industrial_ColumnWidth = "50,50,100,150,100,150,150,120,80,80,100,400,80";

// 便携式工控机-产品组成
QString App_DBTableList::Industrial_ChanZ_ColumnName = QString::fromUtf8("序号,硬件组件,生产厂家,组件编号,组件类型,规格型号,数量,单位,备注");
QString App_DBTableList::Industrial_ChanZ_ColumnWidth = "50,150,120,100,100,120,60,60,200";

// 便携式工控机-应用项目
QString App_DBTableList::Industrial_YingX_ColumnName = QString::fromUtf8("序号,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注");
QString App_DBTableList::Industrial_YingX_ColumnWidth = "50,150,120,200,100,100,80,150";

// 便携式工控机-产品详情
QString App_DBTableList::Industrial_ProductDetail_ColumnName = QString::fromUtf8("序号,硬件配置,软件配置,接口类型,防护等级,工作温度,工作湿度,电源要求,重量尺寸,备注说明");
QString App_DBTableList::Industrial_ProductDetail_ColumnWidth = "50,150,150,120,80,80,80,100,100,150";

// ========== 上位机+下位机工作原理列配置 ==========
// 主表: 选择,序号,原理ID,原理名称,作者,原理图片,定制公司,创建时间,原理类型,涉及模块,应用项目,原理详情,原理描述,操作
QString App_DBTableList::UpperLower_ColumnName = QString::fromUtf8("选择,序号,原理ID,原理名称,作者,原理图片,定制公司,创建时间,原理类型,涉及模块,应用项目,原理详情,原理描述,操作");
QString App_DBTableList::UpperLower_ColumnWidth = QString::fromUtf8("50,50,120,180,80,80,150,150,100,80,80,80,350,80");

// 涉及模块表: 序号,模块ID,模块名称,模块类型,功能描述,关键信号,接口类型,模块状态,备注
QString App_DBTableList::UpperLower_Module_ColumnName = QString::fromUtf8("序号,模块ID,模块名称,模块类型,功能描述,关键信号,接口类型,模块状态,备注");
QString App_DBTableList::UpperLower_Module_ColumnWidth = QString::fromUtf8("50,100,150,100,200,150,100,80,150");

// 应用项目表: 序号,项目ID,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注
QString App_DBTableList::UpperLower_Project_ColumnName = QString::fromUtf8("序号,项目ID,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注");
QString App_DBTableList::UpperLower_Project_ColumnWidth = QString::fromUtf8("50,100,150,120,200,120,100,80,150");

// 工作流程表: 步骤,流程阶段,功能描述,执行主体,关键数据/信号,目标模块/接口
QString App_DBTableList::UpperLower_Workflow_ColumnName = QString::fromUtf8("步骤,流程阶段,功能描述,执行主体,关键数据/信号,目标模块/接口");
QString App_DBTableList::UpperLower_Workflow_ColumnWidth = QString::fromUtf8("60,120,250,100,180,180");

// 更改记录表: 序号,版本号,更改日期,更改内容,更改人,更改类型,备注
QString App_DBTableList::UpperLower_ChangeRecord_ColumnName = QString::fromUtf8("序号,版本号,更改日期,更改内容,更改人,更改类型,备注");
QString App_DBTableList::UpperLower_ChangeRecord_ColumnWidth = QString::fromUtf8("50,80,100,250,80,100,150");

// ========== 极光板卡相关表 ==========
// 极光板卡主表：选择,序号,型号ID,通道类型,通道数,总线类型,板卡类型,连接器,成本,板卡图片,应用项目,设备详情,功能描述,操作
QString App_DBTableList::BoardJiGuang_ColumnName = QString::fromUtf8("选择,序号,型号ID,通道类型,通道数,总线类型,板卡类型,连接器,成本,板卡图片,应用项目,设备详情,功能描述,操作");
QString App_DBTableList::BoardJiGuang_ColumnWidth = "50,50,120,120,80,120,120,120,80,100,80,80,300,80";

// 极光板卡-应用项目
QString App_DBTableList::BoardJiGuang_Project_ColumnName = QString::fromUtf8("序号,项目ID,项目名称,项目编号,项目描述,客户名称,项目地点,状态,备注");
QString App_DBTableList::BoardJiGuang_Project_ColumnWidth = "50,100,150,120,200,120,100,80,150";


App_DBTableList::App_DBTableList(QObject *parent) : QObject{parent}
{

}

// ========== 机柜相关方法 ==========
QStringList App_DBTableList::getCompositionColumnNames()
{
    return Composition_ColumnName.split(",");
}

QList<int> App_DBTableList::getCompositionColumnWidths()
{
    QStringList widthStrs = Composition_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getChanZColumnNames()
{
    return ChanZ_ColumnName.split(",");
}

QList<int> App_DBTableList::getChanZColumnWidths()
{
    QStringList widthStrs = ChanZ_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getYingXColumnNames()
{
    return YingX_ColumnName.split(",");
}

QList<int> App_DBTableList::getYingXColumnWidths()
{
    QStringList widthStrs = YingX_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getProductDetailColumnNames()
{
    return ProductDetail_ColumnName.split(",");
}

QList<int> App_DBTableList::getProductDetailColumnWidths()
{
    QStringList widthStrs = ProductDetail_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getChangeRecordColumnNames()
{
    return ChangeRecord_ColumnName.split(",");
}

QList<int> App_DBTableList::getChangeRecordColumnWidths()
{
    QStringList widthStrs = ChangeRecord_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getEditDialogColumnNames()
{
    return EditDialog_ColumnName.split(",");
}

QList<int> App_DBTableList::getEditDialogColumnWidths()
{
    QStringList widthStrs = EditDialog_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

// ========== 便携式工控机相关方法 ==========
QStringList App_DBTableList::getIndustrialColumnNames()
{
    return Industrial_ColumnName.split(",");
}

QList<int> App_DBTableList::getIndustrialColumnWidths()
{
    QStringList widthStrs = Industrial_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getIndustrialChanZColumnNames()
{
    return Industrial_ChanZ_ColumnName.split(",");
}

QList<int> App_DBTableList::getIndustrialChanZColumnWidths()
{
    QStringList widthStrs = Industrial_ChanZ_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getIndustrialYingXColumnNames()
{
    return Industrial_YingX_ColumnName.split(",");
}

QList<int> App_DBTableList::getIndustrialYingXColumnWidths()
{
    QStringList widthStrs = Industrial_YingX_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

QStringList App_DBTableList::getIndustrialProductDetailColumnNames()
{
    return Industrial_ProductDetail_ColumnName.split(",");
}

QList<int> App_DBTableList::getIndustrialProductDetailColumnWidths()
{
    QStringList widthStrs = Industrial_ProductDetail_ColumnWidth.split(",");
    QList<int> widths;
    for (const QString &widthStr : widthStrs) {
        widths << widthStr.toInt();
    }
    return widths;
}

// ========== 便携式一体机相关方法 ==========

// 便携一体机主表列名
QStringList App_DBTableList::getIntegrationColumnNames()
{
    QStringList headers;
    headers << "选择"           // 0  - 复选框
            << "序号"           // 1  - 序号
            << "产品ID"         // 2  - product_id
            << "一体机名称"      // 3  - product_name
            << "产品图片"       // 4  - image_path
            << "定制公司"       // 5  - company
            << "创建时间"       // 6  - create_time
            << "一体机型号"      // 7  - integration_model
            << "产品组成"       // 8  - 按钮
            << "应用项目"       // 9  - 按钮
            << "产品详情"       // 10 - 按钮
            << "产品描述"       // 11 - description
            << "操作";          // 12 - 按钮
    return headers;
}

// 便携一体机主表列宽
QList<int> App_DBTableList::getIntegrationColumnWidths()
{
    QList<int> widths;
    widths << 50     // 选择
           << 50     // 序号
           << 120    // 产品ID
           << 150    // 一体机名称
           << 80     // 产品图片
           << 150    // 定制公司
           << 150    // 创建时间
           << 120    // 一体机型号
           << 80     // 产品组成
           << 80     // 应用项目
           << 80     // 产品详情
           << 400    // 产品描述
           << 80;    // 操作
    return widths;
}

// 便携一体机产品组成列名
QStringList App_DBTableList::getIntegrationChanZColumnNames()
{
    QStringList headers;
    headers << "序号"           // 0  - 序号
            << "硬件组件"       // 1  - component_name
            << "生产厂家"       // 2  - supplier
            << "组件编号"       // 3  - component_id
            << "组件类型"       // 4  - component_type
            << "规格型号"       // 5  - model_spec
            << "数量"           // 6  - quantity
            << "单位"           // 7  - unit
            << "备注";          // 8  - description
    return headers;
}

// 便携一体机产品组成列宽
QList<int> App_DBTableList::getIntegrationChanZColumnWidths()
{
    QList<int> widths;
    widths << 50     // 序号
           << 150    // 硬件组件
           << 120    // 生产厂家
           << 100    // 组件编号
           << 100    // 组件类型
           << 150    // 规格型号
           << 60     // 数量
           << 50     // 单位
           << 200;   // 备注
    return widths;
}

// 便携一体机应用项目列名
QStringList App_DBTableList::getIntegrationYingXColumnNames()
{
    QStringList headers;
    headers << "序号"           // 0  - 序号
            << "项目名称"       // 1  - project_name
            << "项目编号"       // 2  - project_code
            << "项目描述"       // 3  - project_description
            << "客户名称"       // 4  - customer_name
            << "项目地点"       // 5  - project_location
            << "状态"           // 6  - status
            << "备注";          // 7  - remarks
    return headers;
}

// 便携一体机应用项目列宽
QList<int> App_DBTableList::getIntegrationYingXColumnWidths()
{
    QList<int> widths;
    widths << 50     // 序号
           << 200    // 项目名称
           << 150    // 项目编号
           << 250    // 项目描述
           << 150    // 客户名称
           << 100    // 项目地点
           << 80     // 状态
           << 200;   // 备注
    return widths;
}

// ========== 上位机+下位机工作原理 - 静态方法实现 ==========

QStringList App_DBTableList::getUpperLowerColumnNames()
{
    return UpperLower_ColumnName.split(",");
}

QList<int> App_DBTableList::getUpperLowerColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = UpperLower_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

QStringList App_DBTableList::getUpperLowerModuleColumnNames()
{
    return UpperLower_Module_ColumnName.split(",");
}

QList<int> App_DBTableList::getUpperLowerModuleColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = UpperLower_Module_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

QStringList App_DBTableList::getUpperLowerProjectColumnNames()
{
    return UpperLower_Project_ColumnName.split(",");
}

QList<int> App_DBTableList::getUpperLowerProjectColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = UpperLower_Project_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

QStringList App_DBTableList::getUpperLowerWorkflowColumnNames()
{
    return UpperLower_Workflow_ColumnName.split(",");
}

QList<int> App_DBTableList::getUpperLowerWorkflowColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = UpperLower_Workflow_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

QStringList App_DBTableList::getUpperLowerChangeRecordColumnNames()
{
    return UpperLower_ChangeRecord_ColumnName.split(",");
}

QList<int> App_DBTableList::getUpperLowerChangeRecordColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = UpperLower_ChangeRecord_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

// ========== 极光板卡-静态方法实现 ==========

QStringList App_DBTableList::getBoardJiGuangColumnNames()
{
    return BoardJiGuang_ColumnName.split(",");
}

QList<int> App_DBTableList::getBoardJiGuangColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = BoardJiGuang_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

QStringList App_DBTableList::getBoardJiGuangProjectColumnNames()
{
    return BoardJiGuang_Project_ColumnName.split(",");
}

QList<int> App_DBTableList::getBoardJiGuangProjectColumnWidths()
{
    QList<int> widths;
    QStringList widthStrs = BoardJiGuang_Project_ColumnWidth.split(",");
    for (const QString &w : widthStrs) {
        widths.append(w.toInt());
    }
    return widths;
}

// ============================================================
// App_DBTableList.cpp 中需要添加的凯瑞板卡相关方法实现
// ============================================================

QStringList App_DBTableList::getBoardKaiRuiColumnNames()
{
    QStringList names;
    names << "选择" << "序号" << "型号ID" << "通道类型" << "通道数"
          << "总线类型" << "板卡类型" << "连接器" << "成本"
          << "板卡图片" << "应用项目" << "设备详情" << "功能描述" << "操作";
    return names;
}

QList<int> App_DBTableList::getBoardKaiRuiColumnWidths()
{
    QList<int> widths;
    widths << 50 << 50 << 100 << 80 << 60
           << 80 << 100 << 80 << 80
           << 70 << 80 << 90 << 200 << 70;
    return widths;
}

QStringList App_DBTableList::getBoardKaiRuiProjectColumnNames()
{
    QStringList names;
    names << "序号" << "项目ID" << "项目名称" << "项目编号" << "项目描述"
          << "客户名称" << "项目地点" << "开始日期" << "结束日期" << "状态" << "备注";
    return names;
}

QList<int> App_DBTableList::getBoardKaiRuiProjectColumnWidths()
{
    QList<int> widths;
    widths << 50 << 100 << 150 << 120 << 200
           << 100 << 80 << 100 << 100 << 80 << 150;
    return widths;
}

// ===== 故障/问题清单模块 =====

QStringList App_DBTableList::getMalfunctionColumnNames()
{
    QStringList names;
    names << "序号" << "问题ID" << "标题" << "描述摘要" << "报告人" << "责任人"
          << "优先级" << "严重程度" << "报告日期" << "状态" << "进度" << "分类" << "截止日期" << "备注";
    return names;
}

QList<int> App_DBTableList::getMalfunctionColumnWidths()
{
    QList<int> widths;
    widths << 45 << 110 << 200 << 180 << 80 << 80
           << 70 << 70 << 90 << 80 << 80 << 70 << 90 << 150;
    return widths;
}


// ===== 工控机原理模块 (Principe_Upper) =====

QStringList App_DBTableList::getPrincipeUpperColumnNames()
{
    QStringList names;
    // 0-选择, 1-序号, 2-型号ID, 3-品牌厂家, 4-CPU型号, 5-内存容量,
    // 6-硬盘容量, 7-操作系统, 8-扩展槽位, 9-接口配置, 10-功耗,
    // 11-工作温度, 12-成本, 13-产品图片, 14-应用项目, 15-设备详情, 16-功能描述, 17-操作
    names << "选择" << "序号" << "型号ID" << "品牌厂家" << "CPU型号" << "内存容量"
          << "硬盘容量" << "操作系统" << "扩展槽位" << "接口配置" << "功耗"
          << "工作温度" << "成本" << "产品图片" << "应用项目" << "设备详情" << "功能描述" << "操作";
    return names;
}

QList<int> App_DBTableList::getPrincipeUpperColumnWidths()
{
    QList<int> widths;
    widths << 50 << 50 << 100 << 100 << 120 << 80
           << 80 << 100 << 100 << 120 << 70
           << 80 << 80 << 70 << 80 << 90 << 200 << 70;
    return widths;
}

QStringList App_DBTableList::getPrincipeUpperProjectColumnNames()
{
    QStringList names;
    names << "序号" << "项目ID" << "项目名称" << "项目编号" << "项目描述"
          << "客户名称" << "项目地点" << "开始日期" << "结束日期" << "状态" << "备注";
    return names;
}

QList<int> App_DBTableList::getPrincipeUpperProjectColumnWidths()
{
    QList<int> widths;
    widths << 50 << 100 << 150 << 120 << 200
           << 100 << 80 << 100 << 100 << 80 << 150;
    return widths;
}


// ===== 便携式一体机原理模块 (Principe_Integration) =====

QStringList App_DBTableList::getPrincipeIntegrationColumnNames()
{
    QStringList names;
    // 0-选择, 1-序号, 2-型号ID, 3-品牌厂家, 4-屏幕尺寸, 5-分辨率,
    // 6-CPU型号, 7-内存容量, 8-硬盘容量, 9-电池容量, 10-接口配置,
    // 11-重量, 12-防护等级, 13-成本, 14-产品图片, 15-应用项目, 16-设备详情, 17-功能描述, 18-操作
    names << "选择" << "序号" << "型号ID" << "品牌厂家" << "屏幕尺寸" << "分辨率"
          << "CPU型号" << "内存容量" << "硬盘容量" << "电池容量" << "接口配置"
          << "重量" << "防护等级" << "成本" << "产品图片" << "应用项目" << "设备详情" << "功能描述" << "操作";
    return names;
}

QList<int> App_DBTableList::getPrincipeIntegrationColumnWidths()
{
    QList<int> widths;
    widths << 50 << 50 << 100 << 100 << 80 << 100
           << 120 << 80 << 80 << 80 << 120
           << 60 << 80 << 80 << 70 << 80 << 90 << 200 << 70;
    return widths;
}

QStringList App_DBTableList::getPrincipeIntegrationProjectColumnNames()
{
    QStringList names;
    names << "序号" << "项目ID" << "项目名称" << "项目编号" << "项目描述"
          << "客户名称" << "项目地点" << "开始日期" << "结束日期" << "状态" << "备注";
    return names;
}

QList<int> App_DBTableList::getPrincipeIntegrationProjectColumnWidths()
{
    QList<int> widths;
    widths << 50 << 100 << 150 << 120 << 200
           << 100 << 80 << 100 << 100 << 80 << 150;
    return widths;
}


// ===== 上位机+调理箱原理模块 (Principe_UpperCondition) =====

QStringList App_DBTableList::getPrincipeUpperConditionColumnNames()
{
    QStringList names;
    // 0-选择, 1-序号, 2-型号ID, 3-上位机型号, 4-调理箱型号, 5-通道类型,
    // 6-通道数量, 7-采样率, 8-接口配置, 9-供电方式, 10-防护等级,
    // 11-成本, 12-产品图片, 13-应用项目, 14-设备详情, 15-功能描述, 16-操作
    names << "选择" << "序号" << "型号ID" << "上位机型号" << "调理箱型号" << "通道类型"
          << "通道数量" << "采样率" << "接口配置" << "供电方式" << "防护等级"
          << "成本" << "产品图片" << "应用项目" << "设备详情" << "功能描述" << "操作";
    return names;
}

QList<int> App_DBTableList::getPrincipeUpperConditionColumnWidths()
{
    QList<int> widths;
    widths << 50 << 50 << 100 << 100 << 100 << 80
           << 70 << 80 << 120 << 80 << 80
           << 80 << 70 << 80 << 90 << 200 << 70;
    return widths;
}

QStringList App_DBTableList::getPrincipeUpperConditionProjectColumnNames()
{
    QStringList names;
    names << "序号" << "项目ID" << "项目名称" << "项目编号" << "项目描述"
          << "客户名称" << "项目地点" << "开始日期" << "结束日期" << "状态" << "备注";
    return names;
}

QList<int> App_DBTableList::getPrincipeUpperConditionProjectColumnWidths()
{
    QList<int> widths;
    widths << 50 << 100 << 150 << 120 << 200
           << 100 << 80 << 100 << 100 << 80 << 150;
    return widths;
}
