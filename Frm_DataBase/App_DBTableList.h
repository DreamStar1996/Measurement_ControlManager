#ifndef APP_DBTABLELIST_H
#define APP_DBTABLELIST_H

#include <QObject>

class App_DBTableList : public QObject
{
    Q_OBJECT
public:
    explicit App_DBTableList(QObject *parent = nullptr);

public:
    // ========== 机柜相关表 ==========
    // 机柜主表
    static QString Composition_ColumnName;
    static QString Composition_ColumnWidth;

    // 机柜-产品组成
    static QString ChanZ_ColumnName;
    static QString ChanZ_ColumnWidth;

    // 机柜-应用项目
    static QString YingX_ColumnName;
    static QString YingX_ColumnWidth;

    // 机柜-产品详情
    static QString ProductDetail_ColumnName;
    static QString ProductDetail_ColumnWidth;

    // 机柜-更改记录
    static QString ChangeRecord_ColumnName;
    static QString ChangeRecord_ColumnWidth;

    // 机柜-编辑对话框
    static QString EditDialog_ColumnName;
    static QString EditDialog_ColumnWidth;

    // ========== 便携式工控机相关表（去除作者和更改记录）==========
    // 便携式工控机主表：选择,序号,产品ID,工控机名称,产品图片,定制公司,创建时间,工控机型号,产品组成,应用项目,产品详情,产品描述,操作
    static QString Industrial_ColumnName;
    static QString Industrial_ColumnWidth;

    // 便携式工控机-产品组成
    static QString Industrial_ChanZ_ColumnName;
    static QString Industrial_ChanZ_ColumnWidth;

    // 便携式工控机-应用项目
    static QString Industrial_YingX_ColumnName;
    static QString Industrial_YingX_ColumnWidth;

    // 便携式工控机-产品详情
    static QString Industrial_ProductDetail_ColumnName;
    static QString Industrial_ProductDetail_ColumnWidth;

    // ========== 上位机+下位机工作原理相关表 ==========
    // 工作原理主表：选择,序号,原理ID,原理名称,作者,原理图片,定制公司,创建时间,原理类型,涉及模块,应用项目,原理详情,原理描述,操作
    static QString UpperLower_ColumnName;
    static QString UpperLower_ColumnWidth;

    // 涉及模块表
    static QString UpperLower_Module_ColumnName;
    static QString UpperLower_Module_ColumnWidth;

    // 应用项目表
    static QString UpperLower_Project_ColumnName;
    static QString UpperLower_Project_ColumnWidth;

    // 工作流程表
    static QString UpperLower_Workflow_ColumnName;
    static QString UpperLower_Workflow_ColumnWidth;

    // 更改记录表
    static QString UpperLower_ChangeRecord_ColumnName;
    static QString UpperLower_ChangeRecord_ColumnWidth;

    // ========== 极光板卡相关表 ==========
    // 极光板卡主表：选择,序号,型号ID,通道类型,通道数,总线类型,板卡类型,连接器,成本,板卡图片,应用项目,设备详情,功能描述,操作
    static QString BoardJiGuang_ColumnName;
    static QString BoardJiGuang_ColumnWidth;

    // 极光板卡-应用项目
    static QString BoardJiGuang_Project_ColumnName;
    static QString BoardJiGuang_Project_ColumnWidth;


    // 在 App_DBTableList 类的 public 部分添加以下静态方法声明:

    // 凯瑞板卡主表列名和列宽
    static QStringList getBoardKaiRuiColumnNames();
    static QList<int> getBoardKaiRuiColumnWidths();

    // 凯瑞板卡应用项目列名和列宽
    static QStringList getBoardKaiRuiProjectColumnNames();
    static QList<int> getBoardKaiRuiProjectColumnWidths();

    // ========== 机柜-静态数据处理方法 ==========
    static QStringList getCompositionColumnNames();
    static QList<int> getCompositionColumnWidths();

    static QStringList getChanZColumnNames();
    static QList<int> getChanZColumnWidths();

    static QStringList getYingXColumnNames();
    static QList<int> getYingXColumnWidths();

    static QStringList getProductDetailColumnNames();
    static QList<int> getProductDetailColumnWidths();

    static QStringList getChangeRecordColumnNames();
    static QList<int> getChangeRecordColumnWidths();

    static QStringList getEditDialogColumnNames();
    static QList<int> getEditDialogColumnWidths();

    // ========== 便携式工控机-静态数据处理方法 ==========
    static QStringList getIndustrialColumnNames();
    static QList<int> getIndustrialColumnWidths();

    static QStringList getIndustrialChanZColumnNames();
    static QList<int> getIndustrialChanZColumnWidths();

    static QStringList getIndustrialYingXColumnNames();
    static QList<int> getIndustrialYingXColumnWidths();

    static QStringList getIndustrialProductDetailColumnNames();
    static QList<int> getIndustrialProductDetailColumnWidths();

    // =====================================================
    // App_DBTableList - 便携一体机部分
    // =====================================================

    // 便携一体机主表列配置
    static QStringList getIntegrationColumnNames();
    static QList<int> getIntegrationColumnWidths();

    // 便携一体机产品组成列配置
    static QStringList getIntegrationChanZColumnNames();
    static QList<int> getIntegrationChanZColumnWidths();

    // 便携一体机应用项目列配置
    static QStringList getIntegrationYingXColumnNames();
    static QList<int> getIntegrationYingXColumnWidths();

    // ========== 上位机+下位机工作原理 - 静态数据处理方法 ==========
    static QStringList getUpperLowerColumnNames();
    static QList<int> getUpperLowerColumnWidths();

    static QStringList getUpperLowerModuleColumnNames();
    static QList<int> getUpperLowerModuleColumnWidths();

    static QStringList getUpperLowerProjectColumnNames();
    static QList<int> getUpperLowerProjectColumnWidths();

    static QStringList getUpperLowerWorkflowColumnNames();
    static QList<int> getUpperLowerWorkflowColumnWidths();

    static QStringList getUpperLowerChangeRecordColumnNames();
    static QList<int> getUpperLowerChangeRecordColumnWidths();

    // ========== 极光板卡-静态数据处理方法 ==========
    static QStringList getBoardJiGuangColumnNames();
    static QList<int> getBoardJiGuangColumnWidths();

    static QStringList getBoardJiGuangProjectColumnNames();
    static QList<int> getBoardJiGuangProjectColumnWidths();

    // ===== 故障/问题清单模块 =====
    static QStringList getMalfunctionColumnNames();
    static QList<int> getMalfunctionColumnWidths();

    // ===== 工控机原理模块 (Principe_Upper) =====
    static QStringList getPrincipeUpperColumnNames();
    static QList<int> getPrincipeUpperColumnWidths();
    static QStringList getPrincipeUpperProjectColumnNames();
    static QList<int> getPrincipeUpperProjectColumnWidths();

    // ===== 便携式一体机原理模块 (Principe_Integration) =====
    static QStringList getPrincipeIntegrationColumnNames();
    static QList<int> getPrincipeIntegrationColumnWidths();
    static QStringList getPrincipeIntegrationProjectColumnNames();
    static QList<int> getPrincipeIntegrationProjectColumnWidths();

    // ===== 上位机+调理箱原理模块 (Principe_UpperCondition) =====
    static QStringList getPrincipeUpperConditionColumnNames();
    static QList<int> getPrincipeUpperConditionColumnWidths();
    static QStringList getPrincipeUpperConditionProjectColumnNames();
    static QList<int> getPrincipeUpperConditionProjectColumnWidths();

};

#endif // APP_DBTABLELIST_H
