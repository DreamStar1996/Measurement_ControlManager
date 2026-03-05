-- ============================================================
-- 软件表格显示模块 - SQLite数据库DDL
-- 完全参考Composition_Cabinet架构
-- ============================================================
-- 功能：软件/表格设计展示管理
-- 表结构：主表 + 4个子表（开发者、应用项目、更改记录、软件详情）
-- 作者：徐泽鹏
-- 时间：2023.03
-- 项目：2305
-- ============================================================

-- ============================================================
-- 1. 主表：软件信息表 (software_main_table)
-- ============================================================
DROP TABLE IF EXISTS software_main_table;
CREATE TABLE software_main_table (
    software_id TEXT PRIMARY KEY,           -- 软件ID (SID001格式)
    software_name TEXT NOT NULL,            -- 软件名称
    author TEXT DEFAULT '',                 -- 作者
    image_path TEXT DEFAULT '',             -- 软件图片路径
    compiler_env TEXT DEFAULT '',           -- 编译器环境 (VS2019/Qt5.15/GCC等)
    software_type TEXT DEFAULT '',          -- 软件类型
    description TEXT DEFAULT '',            -- 软件描述
    current_version TEXT DEFAULT 'V1.0',    -- 当前版本
    exe_path TEXT DEFAULT '',               -- exe程序路径
    launch_type INTEGER DEFAULT 0,          -- 启动方式 (0-6)
    launch_args TEXT DEFAULT '',            -- 启动参数
    working_dir TEXT DEFAULT '',            -- 工作目录
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    status INTEGER DEFAULT 1                -- 状态 (1=启用, 0=禁用)
);

-- ============================================================
-- 启动方式枚举 (launch_type):
-- 0 = 直接运行
-- 1 = 带参数运行
-- 2 = 管理员权限
-- 3 = 指定工作目录
-- 4 = 分离运行
-- 5 = 隐藏运行
-- 6 = 最大化运行
-- ============================================================

-- ============================================================
-- 2. 子表：开发者信息表 (software_developer_table)
-- ============================================================
DROP TABLE IF EXISTS software_developer_table;
CREATE TABLE software_developer_table (
    software_id TEXT NOT NULL,              -- 软件ID (外键)
    developer_id TEXT NOT NULL,             -- 开发者ID (DEV001格式)
    developer_name TEXT NOT NULL,           -- 开发者姓名
    developer_role TEXT DEFAULT '',         -- 角色 (主开发/协助开发/测试)
    department TEXT DEFAULT '',             -- 所属部门
    contact TEXT DEFAULT '',                -- 联系方式
    join_date DATE,                         -- 加入日期
    contribution TEXT DEFAULT '',           -- 贡献说明
    remarks TEXT DEFAULT '',                -- 备注
    status INTEGER DEFAULT 1,
    PRIMARY KEY (software_id, developer_id),
    FOREIGN KEY (software_id) REFERENCES software_main_table(software_id)
);

-- ============================================================
-- 3. 子表：应用项目表 (software_project_table)
-- 参考Cabinet的cabinet_project_table
-- ============================================================
DROP TABLE IF EXISTS software_project_table;
CREATE TABLE software_project_table (
    software_id TEXT NOT NULL,              -- 软件ID (外键)
    project_id TEXT NOT NULL,               -- 项目ID (PROJ001格式)
    project_name TEXT NOT NULL,             -- 项目名称
    project_code TEXT DEFAULT '',           -- 项目编号
    project_description TEXT DEFAULT '',    -- 项目描述
    customer_name TEXT DEFAULT '',          -- 客户名称
    project_location TEXT DEFAULT '',       -- 项目地点
    start_date DATE,                        -- 开始日期
    end_date DATE,                          -- 结束日期
    budget REAL DEFAULT 0,                  -- 项目预算
    status TEXT DEFAULT '进行中',           -- 项目状态
    remarks TEXT DEFAULT '',                -- 备注
    PRIMARY KEY (software_id, project_id),
    FOREIGN KEY (software_id) REFERENCES software_main_table(software_id)
);

-- ============================================================
-- 4. 子表：更改记录表 (software_change_record_table)
-- 参考Cabinet的cabinet_change_record_table
-- ============================================================
DROP TABLE IF EXISTS software_change_record_table;
CREATE TABLE software_change_record_table (
    software_id TEXT NOT NULL,              -- 软件ID (外键)
    version TEXT NOT NULL,                  -- 版本号 (V1.0, V1.1...)
    change_date DATE NOT NULL,              -- 更改日期
    change_content TEXT NOT NULL,           -- 更改内容
    change_author TEXT DEFAULT '',          -- 更改人
    change_type TEXT DEFAULT '',            -- 更改类型 (设计变更/Bug修复/功能新增/优化改进)
    remarks TEXT DEFAULT '',                -- 备注
    PRIMARY KEY (software_id, version),
    FOREIGN KEY (software_id) REFERENCES software_main_table(software_id)
);

-- ============================================================
-- 5. 子表：软件详情表 (software_detail_table)
-- ============================================================
DROP TABLE IF EXISTS software_detail_table;
CREATE TABLE software_detail_table (
    software_id TEXT PRIMARY KEY,           -- 软件ID (外键)
    technical_parameters TEXT DEFAULT '',   -- 技术参数
    design_features TEXT DEFAULT '',        -- 设计特点
    application_scenarios TEXT DEFAULT '',  -- 应用场景
    maintenance_info TEXT DEFAULT '',       -- 维护信息
    safety_requirements TEXT DEFAULT '',    -- 安全要求
    installation_guide TEXT DEFAULT '',     -- 安装指南
    operation_manual TEXT DEFAULT '',       -- 操作手册
    dependencies TEXT DEFAULT '',           -- 依赖项
    known_issues TEXT DEFAULT '',           -- 已知问题
    FOREIGN KEY (software_id) REFERENCES software_main_table(software_id)
);

-- ============================================================
-- 6. 子表：软件图片表 (software_image_table)
-- 用于存储软件的多张截图，不限数量
-- ============================================================
DROP TABLE IF EXISTS software_image_table;
CREATE TABLE software_image_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    software_id TEXT NOT NULL,              -- 软件ID (外键)
    image_path TEXT NOT NULL,               -- 图片路径
    image_description TEXT DEFAULT '',      -- 图片描述
    sort_order INTEGER DEFAULT 0,           -- 排序顺序
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (software_id) REFERENCES software_main_table(software_id)
);

-- ============================================================
-- 7. 创建索引
-- ============================================================
CREATE INDEX IF NOT EXISTS idx_software_name ON software_main_table(software_name);
CREATE INDEX IF NOT EXISTS idx_software_type ON software_main_table(software_type);
CREATE INDEX IF NOT EXISTS idx_software_status ON software_main_table(status);
CREATE INDEX IF NOT EXISTS idx_software_compiler ON software_main_table(compiler_env);
CREATE INDEX IF NOT EXISTS idx_developer_software ON software_developer_table(software_id);
CREATE INDEX IF NOT EXISTS idx_project_software ON software_project_table(software_id);
CREATE INDEX IF NOT EXISTS idx_change_software ON software_change_record_table(software_id);

-- ============================================================
-- 7. 插入示例数据 - 主表
-- ============================================================

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type)
VALUES 
('SID001', '动态数据显示', '张三', '/images/dynamic_display.png', 'Qt 5.15 + MSVC2019', '数据显示', 
 '用于显示实时通信数据，支持过滤和排序功能', 'V2.1', 'D:/Software/DynamicDisplay.exe', 0);

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, launch_args)
VALUES 
('SID002', '协议数据显示', '王五', '/images/protocol_viewer.png', 'Qt 5.15 + MinGW', '数据显示',
 '以表格方式显示各总线原始协议数据', 'V1.5', 'D:/Software/ProtocolViewer.exe', 1, '--mode table');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, launch_args)
VALUES 
('SID003', '串口协议数据', '徐泽鹏', '/images/serial_protocol.png', 'Qt 5.15 + MSVC2019', '协议分析',
 '串口协议数据采集与分析', 'V3.0', 'D:/Software/SerialProtocol.exe', 1, '-port COM3 -baud 115200');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, launch_args)
VALUES 
('SID004', '1553B协议数据', '吴九', '/images/1553b_analyzer.png', 'VS2019 + MFC', '协议分析',
 '1553B总线协议数据监控与分析', 'V2.0', 'D:/Software/1553B_Analyzer.exe', 1, '--channel A');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type)
VALUES 
('SID005', 'ARINC429协议数据', '郑十', '/images/arinc429.png', 'Qt 5.15 + GCC', '协议分析',
 'ARINC429协议数据显示与分析，最大化窗口显示', 'V1.8', 'D:/Software/ARINC429_Tool.exe', 6);

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, working_dir)
VALUES 
('SID006', '数据过滤工具', '李四', '/images/data_filter.png', 'Python 3.9 + PyQt5', '数据处理',
 '支持多条件数据过滤，指定工作目录运行', 'V1.2', 'D:/Software/DataFilter.exe', 3, 'D:/Software');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type)
VALUES 
('SID007', '配置管理工具', '赵六', '/images/config_manager.png', 'C# + .NET 6.0', '配置工具',
 '系统配置管理工具，需要管理员权限', 'V2.5', 'D:/Software/ConfigManager.exe', 2);

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, launch_args)
VALUES 
('SID008', '数据导出工具', '陈七', '/images/data_exporter.png', 'Qt 5.15 + MSVC2019', '数据处理',
 '数据自动导出工具，隐藏运行', 'V1.3', 'D:/Software/DataExporter.exe', 5, '--silent --auto');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type, launch_args)
VALUES 
('SID009', '飞控仿真平台', '周八', '/images/flight_sim.png', 'VS2019 + Qt 5.15', '仿真软件',
 '飞行控制系统仿真平台', 'V4.2', 'D:/Simulation/FlightSim.exe', 1, '-scene test -aircraft A320');

INSERT INTO software_main_table 
(software_id, software_name, author, image_path, compiler_env, software_type, description, current_version, exe_path, launch_type)
VALUES 
('SID010', '测试数据管理', '孙九', '/images/test_data.png', 'Java 17 + JavaFX', '数据处理',
 '测试数据统一管理平台', 'V1.0', 'D:/Software/TestDataManager.exe', 0);

-- ============================================================
-- 8. 插入示例数据 - 开发者表
-- ============================================================

-- SID001 开发者
INSERT INTO software_developer_table VALUES 
('SID001', 'DEV001', '张三', '主开发', '测控部', '13800138001', '2023-01-15', '核心功能开发', '', 1);
INSERT INTO software_developer_table VALUES 
('SID001', 'DEV002', '李四', '协助开发', '测控部', '13800138002', '2023-02-01', 'UI界面开发', '', 1);
INSERT INTO software_developer_table VALUES 
('SID001', 'DEV003', '王五', '测试', '测试部', '13800138003', '2023-03-01', '功能测试', '', 1);

-- SID002 开发者
INSERT INTO software_developer_table VALUES 
('SID002', 'DEV001', '王五', '主开发', '软件部', '13800138003', '2022-11-20', '协议解析模块', '', 1);
INSERT INTO software_developer_table VALUES 
('SID002', 'DEV002', '赵六', '测试', '测试部', '13800138004', '2023-01-05', '功能测试', '', 1);

-- SID003 开发者
INSERT INTO software_developer_table VALUES 
('SID003', 'DEV001', '徐泽鹏', '主开发', '测控部', '13800138005', '2022-06-01', '整体架构设计与开发', '', 1);
INSERT INTO software_developer_table VALUES 
('SID003', 'DEV002', '陈七', '协助开发', '测控部', '13800138006', '2022-08-15', '串口通信模块', '', 1);
INSERT INTO software_developer_table VALUES 
('SID003', 'DEV003', '周八', '测试', '测试部', '13800138007', '2022-10-01', '接口测试', '', 1);

-- SID004 开发者
INSERT INTO software_developer_table VALUES 
('SID004', 'DEV001', '吴九', '主开发', '软件部', '13800138008', '2022-03-10', '1553B协议解析', '', 1);

-- SID005 开发者
INSERT INTO software_developer_table VALUES 
('SID005', 'DEV001', '郑十', '主开发', '测控部', '13800138009', '2023-03-01', 'ARINC429协议开发', '', 1);

-- ============================================================
-- 9. 插入示例数据 - 应用项目表 (参考Cabinet)
-- ============================================================

-- SID001 应用项目
INSERT INTO software_project_table VALUES 
('SID001', 'PROJ001', '某型号飞机测试系统', 'PROJ-2023-001', '飞机综合测试系统数据显示模块', 
 '航空工业集团', '西安', '2023-01-01', '2023-12-31', 500000, '进行中', '重点项目');
INSERT INTO software_project_table VALUES 
('SID001', 'PROJ002', '无人机地面站', 'PROJ-2023-002', '无人机数据监控显示', 
 '某研究所', '北京', '2023-03-01', '2023-09-30', 200000, '已完成', '');

-- SID002 应用项目
INSERT INTO software_project_table VALUES 
('SID002', 'PROJ001', '卫星通信测试', 'PROJ-2022-010', '卫星协议数据分析', 
 '航天科技集团', '上海', '2022-06-01', '2023-06-30', 800000, '已完成', '');

-- SID003 应用项目
INSERT INTO software_project_table VALUES 
('SID003', 'PROJ001', '舰船通信系统', 'PROJ-2022-020', '串口通信数据采集', 
 '中船集团', '武汉', '2022-01-01', '2023-12-31', 1000000, '进行中', '长期合作项目');
INSERT INTO software_project_table VALUES 
('SID003', 'PROJ002', '雷达数据采集', 'PROJ-2023-005', '雷达串口数据解析', 
 '某雷达研究所', '南京', '2023-02-01', '2023-08-31', 300000, '进行中', '');

-- SID004 应用项目
INSERT INTO software_project_table VALUES 
('SID004', 'PROJ001', '航电综合测试', 'PROJ-2022-015', '1553B总线测试系统', 
 '航空工业集团', '成都', '2022-05-01', '2023-05-31', 600000, '已完成', '');

-- ============================================================
-- 10. 插入示例数据 - 更改记录表 (参考Cabinet)
-- ============================================================

-- SID001 更改记录
INSERT INTO software_change_record_table VALUES 
('SID001', 'V1.0', '2023-01-20', '初始版本发布', '张三', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID001', 'V1.5', '2023-03-15', '添加数据过滤功能', '张三', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID001', 'V2.0', '2023-05-20', '添加数据排序功能，优化界面', '李四', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID001', 'V2.1', '2023-06-10', '修复排序时闪烁问题', '张三', 'Bug修复', '');

-- SID002 更改记录
INSERT INTO software_change_record_table VALUES 
('SID002', 'V1.0', '2022-12-01', '初始版本', '王五', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID002', 'V1.5', '2023-02-28', '支持多种协议格式', '王五', '功能新增', '');

-- SID003 更改记录
INSERT INTO software_change_record_table VALUES 
('SID003', 'V1.0', '2022-07-01', '初始版本，支持基本串口通信', '徐泽鹏', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID003', 'V2.0', '2022-10-15', '添加协议解析功能', '徐泽鹏', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID003', 'V2.5', '2023-01-10', '优化数据显示性能', '陈七', '优化改进', '');
INSERT INTO software_change_record_table VALUES 
('SID003', 'V3.0', '2023-04-01', '重构核心模块，添加多串口支持', '徐泽鹏', '设计变更', '重大版本更新');

-- SID004 更改记录
INSERT INTO software_change_record_table VALUES 
('SID004', 'V1.0', '2022-05-01', '初始版本', '吴九', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID004', 'V2.0', '2023-02-01', '支持双通道监控', '吴九', '功能新增', '');

-- SID005 更改记录
INSERT INTO software_change_record_table VALUES 
('SID005', 'V1.0', '2023-03-15', '初始版本', '郑十', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID005', 'V1.5', '2023-05-01', '增加数据导出功能', '郑十', '功能新增', '');
INSERT INTO software_change_record_table VALUES 
('SID005', 'V1.8', '2023-06-20', '界面优化，最大化显示', '郑十', '优化改进', '');

-- ============================================================
-- 11. 插入示例数据 - 软件详情表
-- ============================================================

INSERT INTO software_detail_table 
(software_id, technical_parameters, design_features, application_scenarios, maintenance_info, safety_requirements, installation_guide, operation_manual, dependencies, known_issues)
VALUES 
('SID001', 
 '开发语言：C++/Qt\n编译器：MSVC2019\n最低分辨率：1024x768\n内存需求：512MB',
 '模块化设计\n支持插件扩展\n多线程数据处理\n实时刷新机制',
 '航空测试系统\n数据监控平台\n实时数据展示',
 '每月检查日志文件\n定期清理缓存数据',
 '数据加密传输\n用户权限管理',
 '1. 安装Qt运行库\n2. 复制程序到目标目录\n3. 配置数据库连接',
 '1. 双击启动程序\n2. 选择数据源\n3. 配置显示参数\n4. 开始监控',
 'Qt5Core.dll, Qt5Gui.dll, Qt5Widgets.dll, Qt5Sql.dll',
 '大数据量时可能有延迟');

INSERT INTO software_detail_table 
(software_id, technical_parameters, design_features, application_scenarios, dependencies)
VALUES 
('SID002', 
 '开发语言：C++/Qt\n编译器：MinGW\n支持协议：1553B, ARINC429, RS422',
 '多协议支持\n表格化显示\n数据过滤功能',
 '协议分析\n数据验证\n故障诊断',
 'Qt5Core.dll, Qt5Gui.dll, Qt5Widgets.dll');

INSERT INTO software_detail_table 
(software_id, technical_parameters, design_features, application_scenarios, dependencies, known_issues)
VALUES 
('SID003', 
 '开发语言：C++/Qt\n编译器：MSVC2019\n支持串口：COM1-COM256\n波特率：300-921600',
 '多串口同时采集\n协议自动识别\n数据实时解析',
 '串口通信测试\n嵌入式设备调试\n协议开发验证',
 'Qt5Core.dll, Qt5Gui.dll, Qt5Widgets.dll, Qt5SerialPort.dll',
 '高波特率下可能丢包');

-- ============================================================
-- 12. 创建视图
-- ============================================================

CREATE VIEW IF NOT EXISTS v_software_with_info AS
SELECT 
    m.software_id,
    m.software_name,
    m.author,
    m.image_path,
    m.compiler_env,
    m.software_type,
    m.description,
    m.current_version,
    m.exe_path,
    m.launch_type,
    CASE m.launch_type
        WHEN 0 THEN '直接运行'
        WHEN 1 THEN '带参数运行'
        WHEN 2 THEN '管理员权限'
        WHEN 3 THEN '指定目录'
        WHEN 4 THEN '分离运行'
        WHEN 5 THEN '隐藏运行'
        WHEN 6 THEN '最大化运行'
    END AS launch_type_name,
    (SELECT COUNT(*) FROM software_project_table WHERE software_id = m.software_id) AS project_count,
    (SELECT COUNT(*) FROM software_change_record_table WHERE software_id = m.software_id) AS change_count,
    m.create_time
FROM software_main_table m
WHERE m.status = 1;

-- ============================================================
-- 13. 创建触发器
-- ============================================================

CREATE TRIGGER IF NOT EXISTS trg_software_update_time
AFTER UPDATE ON software_main_table
BEGIN
    UPDATE software_main_table 
    SET updated_at = CURRENT_TIMESTAMP 
    WHERE software_id = NEW.software_id;
END;

-- ============================================================
-- 完成
-- ============================================================
