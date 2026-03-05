-- ============================================================
-- 凯瑞板卡模块 SQLite 数据库建表语句
-- 用于测控系统管理平台
-- 创建日期: 2025年1月
-- ============================================================

-- 删除已存在的表（如需重建）
-- DROP TABLE IF EXISTS board_kairui_main_table;
-- DROP TABLE IF EXISTS board_kairui_project_table;
-- DROP TABLE IF EXISTS board_kairui_detail_table;

-- ============================================================
-- 1. 凯瑞板卡主表 (board_kairui_main_table)
-- ============================================================
CREATE TABLE IF NOT EXISTS board_kairui_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    board_id VARCHAR(50) NOT NULL UNIQUE,           -- 板卡型号ID（如KR001, KR002）
    channel_type VARCHAR(20),                       -- 通道类型（AI/AO/DI/DO/混合/其他）
    channel_count INTEGER DEFAULT 0,                -- 通道数量
    bus_type VARCHAR(30),                           -- 总线类型（PCI/PCIe/USB/以太网/串口/CAN）
    board_type VARCHAR(50),                         -- 板卡类型（数据采集卡/控制输出卡等）
    connector_type VARCHAR(30),                     -- 连接器类型（DB37/DB25/RJ45等）
    cost DECIMAL(10,2) DEFAULT 0.00,                -- 板卡成本/单价
    description TEXT,                               -- 功能描述
    image_path1 VARCHAR(255),                       -- 图片路径1
    image_path2 VARCHAR(255),                       -- 图片路径2
    image_path3 VARCHAR(255),                       -- 图片路径3
    image_path4 VARCHAR(255),                       -- 图片路径4
    status INTEGER DEFAULT 1,                       -- 状态（1=有效，0=删除）
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    update_time DATETIME                            -- 更新时间
);

-- 创建索引
CREATE INDEX IF NOT EXISTS idx_kairui_main_board_id ON board_kairui_main_table(board_id);
CREATE INDEX IF NOT EXISTS idx_kairui_main_channel_type ON board_kairui_main_table(channel_type);
CREATE INDEX IF NOT EXISTS idx_kairui_main_bus_type ON board_kairui_main_table(bus_type);
CREATE INDEX IF NOT EXISTS idx_kairui_main_status ON board_kairui_main_table(status);

-- ============================================================
-- 2. 凯瑞板卡应用项目表 (board_kairui_project_table)
-- ============================================================
CREATE TABLE IF NOT EXISTS board_kairui_project_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    board_id VARCHAR(50) NOT NULL,                  -- 关联板卡ID
    project_id VARCHAR(50) NOT NULL,                -- 项目ID
    project_name VARCHAR(100),                      -- 项目名称
    project_code VARCHAR(50),                       -- 项目编号
    project_description TEXT,                       -- 项目描述
    customer_name VARCHAR(100),                     -- 客户名称
    project_location VARCHAR(100),                  -- 项目地点
    start_date DATE,                                -- 开始日期
    end_date DATE,                                  -- 结束日期
    status VARCHAR(20),                             -- 项目状态
    remarks TEXT,                                   -- 备注
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    FOREIGN KEY (board_id) REFERENCES board_kairui_main_table(board_id) ON DELETE CASCADE
);

-- 创建索引
CREATE INDEX IF NOT EXISTS idx_kairui_project_board_id ON board_kairui_project_table(board_id);
CREATE INDEX IF NOT EXISTS idx_kairui_project_project_id ON board_kairui_project_table(project_id);
CREATE INDEX IF NOT EXISTS idx_kairui_project_customer ON board_kairui_project_table(customer_name);

-- ============================================================
-- 3. 凯瑞板卡设备详情表 (board_kairui_detail_table)
-- ============================================================
CREATE TABLE IF NOT EXISTS board_kairui_detail_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    board_id VARCHAR(50) NOT NULL UNIQUE,           -- 关联板卡ID
    
    -- 基本参数
    input_range VARCHAR(100),                       -- 输入范围
    output_range VARCHAR(100),                      -- 输出范围
    resolution VARCHAR(50),                         -- 分辨率
    sampling_rate VARCHAR(50),                      -- 采样率
    accuracy VARCHAR(50),                           -- 精度
    
    -- 电气参数
    input_impedance VARCHAR(50),                    -- 输入阻抗
    output_impedance VARCHAR(50),                   -- 输出阻抗
    isolation_voltage VARCHAR(50),                  -- 隔离电压
    power_supply VARCHAR(100),                      -- 供电要求
    power_consumption VARCHAR(50),                  -- 功耗
    
    -- 物理参数
    dimensions VARCHAR(100),                        -- 尺寸
    weight VARCHAR(50),                             -- 重量
    operating_temperature VARCHAR(50),              -- 工作温度
    storage_temperature VARCHAR(50),                -- 存储温度
    humidity VARCHAR(50),                           -- 湿度
    
    -- 软件支持
    driver_support TEXT,                            -- 驱动支持
    sdk_support TEXT,                               -- SDK支持
    protocol_support TEXT,                          -- 协议支持
    
    -- 认证与标准
    certifications VARCHAR(200),                    -- 认证
    standards VARCHAR(200),                         -- 符合标准
    
    -- 其他信息
    technical_parameters TEXT,                      -- 技术参数
    features TEXT,                                  -- 特点与优势
    application_scenarios TEXT,                     -- 应用场景
    notes TEXT,                                     -- 备注说明
    current_version VARCHAR(20),                    -- 当前版本
    
    -- 详情图片
    detail_image1 VARCHAR(255),                     -- 详情图片1
    detail_image2 VARCHAR(255),                     -- 详情图片2
    detail_image3 VARCHAR(255),                     -- 详情图片3
    detail_image4 VARCHAR(255),                     -- 详情图片4
    
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP, -- 创建时间
    update_time DATETIME,                           -- 更新时间
    FOREIGN KEY (board_id) REFERENCES board_kairui_main_table(board_id) ON DELETE CASCADE
);

-- 创建索引
CREATE INDEX IF NOT EXISTS idx_kairui_detail_board_id ON board_kairui_detail_table(board_id);

-- ============================================================
-- 触发器：更新时自动设置update_time
-- ============================================================
CREATE TRIGGER IF NOT EXISTS trg_kairui_main_update 
AFTER UPDATE ON board_kairui_main_table
BEGIN
    UPDATE board_kairui_main_table SET update_time = CURRENT_TIMESTAMP WHERE id = NEW.id;
END;

CREATE TRIGGER IF NOT EXISTS trg_kairui_detail_update 
AFTER UPDATE ON board_kairui_detail_table
BEGIN
    UPDATE board_kairui_detail_table SET update_time = CURRENT_TIMESTAMP WHERE id = NEW.id;
END;

-- ============================================================
-- 插入示例数据（可选）
-- ============================================================

-- 示例板卡1：16通道AI采集卡
INSERT INTO board_kairui_main_table 
(board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, description, status) 
VALUES 
('KR001', 'AI', 16, 'PCIe', '数据采集卡', 'DB37', 3500.00, '16通道高精度模拟量输入采集卡，支持±10V输入范围，16位分辨率', 1);

INSERT INTO board_kairui_detail_table 
(board_id, input_range, output_range, resolution, sampling_rate, accuracy,
 input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption,
 dimensions, weight, operating_temperature, storage_temperature, humidity,
 driver_support, sdk_support, protocol_support, certifications, standards,
 technical_parameters, features, application_scenarios, notes, current_version) 
VALUES 
('KR001', 
'±10V, ±5V, ±2.5V, 0-10V',
'N/A',
'16位',
'250kS/s',
'0.01%FSR',
'1MΩ',
'N/A',
'1000V',
'+5V/+12V',
'<3W',
'120mm x 100mm',
'150g',
'-20°C ~ +70°C',
'-40°C ~ +85°C',
'5% ~ 95%（无凝结）',
'Windows 7/8/10/11 32/64位驱动
Linux内核驱动',
'C/C++ SDK
LabVIEW驱动
MATLAB接口',
'自定义协议',
'CE认证, RoHS',
'IEC 61010-1',
'采样率：250kS/s
分辨率：16位
输入范围：±10V, ±5V, ±2.5V, 0-10V
输入阻抗：1MΩ
精度：0.01%FSR', 
'高精度ADC芯片
多路输入范围可选
硬件触发功能
FIFO缓冲区', 
'工业自动化
航空航天测试
实验室数据采集',
'',
'V1.0');

INSERT INTO board_kairui_detail_table 
(board_id, input_range, output_range, resolution, sampling_rate, accuracy,
 input_impedance, output_impedance, isolation_voltage, power_supply, power_consumption,
 dimensions, weight, operating_temperature, storage_temperature, humidity,
 driver_support, sdk_support, protocol_support, certifications, standards,
 technical_parameters, features, application_scenarios, notes, current_version) 
VALUES 
('KR002', 
'N/A',
'±10V, 0-10V',
'16位',
'N/A',
'0.01%FSR',
'N/A',
'<1Ω',
'500V',
'+5V/±12V',
'<2.5W',
'100mm x 80mm',
'120g',
'-20°C ~ +70°C',
'-40°C ~ +85°C',
'5% ~ 95%（无凝结）',
'Windows全系列驱动',
'C/C++ SDK
Python接口',
'自定义协议',
'CE认证',
'IEC 61010-1',
'输出通道：8路
分辨率：16位
输出范围：±10V, 0-10V
建立时间：10μs
驱动能力：±10mA', 
'高精度DAC芯片
输出短路保护
同步更新功能', 
'闭环控制系统
信号发生
工业控制',
'',
'V1.0');

-- 示例板卡3：32通道DI输入卡
INSERT INTO board_kairui_main_table 
(board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, description, status) 
VALUES 
('KR003', 'DI', 32, 'PCI', '数据采集卡', '端子台', 1500.00, '32通道隔离数字量输入卡，光电隔离，支持24V/5V输入', 1);

-- 示例板卡4：16通道DO输出卡
INSERT INTO board_kairui_main_table 
(board_id, channel_type, channel_count, bus_type, board_type, connector_type, cost, description, status) 
VALUES 
('KR004', 'DO', 16, 'USB', '控制输出卡', 'DB37', 1200.00, '16通道隔离数字量输出卡，继电器输出，最大负载30V/1A', 1);

-- 示例应用项目
INSERT INTO board_kairui_project_table 
(board_id, project_id, project_name, project_code, project_description, customer_name, project_location, start_date, end_date, status, remarks) 
VALUES 
('KR001', 'KR001_P001', '某型发动机测试系统', 'PROJ-2024-001', '用于发动机性能测试的数据采集系统', '中国航发', '北京', '2024-01-15', '2024-06-30', '已完成', '项目验收通过'),
('KR001', 'KR001_P002', '风洞试验数据采集', 'PROJ-2024-002', '低速风洞试验数据采集系统', '航天五院', '上海', '2024-03-01', '2024-09-30', '进行中', ''),
('KR002', 'KR002_P001', '伺服控制系统', 'PROJ-2024-003', '多轴伺服电机控制系统', '某研究所', '西安', '2024-02-01', '2024-08-15', '进行中', '');

-- ============================================================
-- 查询验证
-- ============================================================
-- SELECT * FROM board_kairui_main_table;
-- SELECT * FROM board_kairui_project_table;
-- SELECT * FROM board_kairui_detail_table;
