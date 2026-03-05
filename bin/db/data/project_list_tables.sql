-- =====================================================
-- 项目清单管理表 (在现有 Measurement_ControlManager.db 中创建)
-- 使用 App_DBBase::executeQuery() 执行
-- =====================================================

-- =====================================================
-- 1. 项目状态字典表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_status_table (
    status_id INTEGER PRIMARY KEY AUTOINCREMENT,
    status_name TEXT NOT NULL UNIQUE,
    status_color TEXT DEFAULT '#999999',
    status_icon TEXT DEFAULT '⚪',
    sort_order INTEGER DEFAULT 0,
    is_active INTEGER DEFAULT 1,
    description TEXT
);

-- 插入默认状态
INSERT OR IGNORE INTO project_status_table (status_name, status_color, status_icon, sort_order, description) VALUES
('未开始', '#9E9E9E', '⚪', 1, '项目尚未启动'),
('进行中', '#4CAF50', '🟢', 2, '项目正在执行中'),
('已暂停', '#FF9800', '🟡', 3, '项目暂时搁置'),
('已完成', '#2196F3', '🔵', 4, '项目已顺利完成'),
('已逾期', '#F44336', '🔴', 5, '项目超过预定结束日期'),
('已取消', '#795548', '⚫', 6, '项目已取消');

-- =====================================================
-- 2. 项目客户表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_customer_table (
    customer_id INTEGER PRIMARY KEY AUTOINCREMENT,
    customer_code TEXT UNIQUE,
    customer_name TEXT NOT NULL,
    contact_person TEXT,
    contact_phone TEXT,
    contact_email TEXT,
    address TEXT,
    industry TEXT,
    level TEXT DEFAULT '普通',
    credit_rating TEXT DEFAULT 'A',
    total_projects INTEGER DEFAULT 0,
    total_amount REAL DEFAULT 0,
    notes TEXT,
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP,
    update_time DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- 插入示例客户
INSERT OR IGNORE INTO project_customer_table (customer_code, customer_name, contact_person, contact_phone, industry, level) VALUES
('CUST001', '中国航天科技集团', '张工', '010-88888888', '航空航天', 'VIP'),
('CUST002', '中国船舶工业集团', '李经理', '021-66666666', '船舶制造', 'VIP'),
('CUST003', '中国兵器工业集团', '王主任', '010-77777777', '国防军工', 'VIP'),
('CUST004', '国家电网公司', '赵工', '010-95598', '电力能源', '重要'),
('CUST005', '中国石油天然气集团', '刘经理', '010-59986114', '石油化工', '重要'),
('CUST006', '华为技术有限公司', '陈工', '0755-28780808', '通信电子', '重要'),
('CUST007', '中车集团', '孙经理', '010-51849999', '轨道交通', '重要'),
('CUST008', '比亚迪股份有限公司', '周工', '0755-89888888', '新能源汽车', '普通');

-- =====================================================
-- 3. 项目分类表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_category_table (
    category_id INTEGER PRIMARY KEY AUTOINCREMENT,
    category_name TEXT NOT NULL UNIQUE,
    category_code TEXT UNIQUE,
    parent_id INTEGER DEFAULT 0,
    icon TEXT,
    color TEXT DEFAULT '#3498db',
    sort_order INTEGER DEFAULT 0,
    description TEXT
);

-- 插入项目分类
INSERT OR IGNORE INTO project_category_table (category_name, category_code, icon, color, sort_order, description) VALUES
('数据采集系统', 'DAQ', '📊', '#3498db', 1, '数据采集相关项目'),
('测控系统', 'MCS', '🔬', '#2ecc71', 2, '测量控制系统项目'),
('自动化改造', 'AUTO', '🤖', '#e74c3c', 3, '自动化改造升级项目'),
('软件开发', 'SOFT', '💻', '#9b59b6', 4, '软件开发定制项目'),
('系统集成', 'INTEG', '🔗', '#f39c12', 5, '系统集成项目'),
('技术服务', 'SERVICE', '🛠️', '#1abc9c', 6, '技术支持服务项目'),
('维护保养', 'MAINT', '🔧', '#34495e', 7, '设备维护保养项目');

-- =====================================================
-- 4. 项目主表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT NOT NULL UNIQUE,
    project_name TEXT NOT NULL,
    project_code TEXT,
    project_description TEXT,
    customer_id INTEGER,
    customer_name TEXT,
    contact_person TEXT,
    contact_phone TEXT,
    project_location TEXT,
    province TEXT,
    city TEXT,
    start_date DATE,
    end_date DATE,
    actual_end_date DATE,
    status TEXT DEFAULT '未开始',
    progress INTEGER DEFAULT 0,
    priority TEXT DEFAULT '普通',
    budget REAL DEFAULT 0,
    actual_cost REAL DEFAULT 0,
    contract_amount REAL DEFAULT 0,
    payment_received REAL DEFAULT 0,
    category_id INTEGER,
    category_name TEXT,
    source_type TEXT,
    source_id TEXT,
    source_name TEXT,
    project_manager TEXT,
    team_members TEXT,
    tags TEXT,
    attachments TEXT,
    remarks TEXT,
    is_synced INTEGER DEFAULT 0,
    sync_source TEXT,
    sync_time DATETIME,
    create_time DATETIME DEFAULT CURRENT_TIMESTAMP,
    update_time DATETIME DEFAULT CURRENT_TIMESTAMP,
    created_by TEXT,
    updated_by TEXT
);

-- =====================================================
-- 5. 项目成员表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_member_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT NOT NULL,
    member_name TEXT NOT NULL,
    member_role TEXT,
    department TEXT,
    phone TEXT,
    email TEXT,
    workload_percent INTEGER DEFAULT 100,
    join_date DATE,
    leave_date DATE,
    is_active INTEGER DEFAULT 1,
    notes TEXT
);

-- =====================================================
-- 6. 项目进度日志表
-- =====================================================
CREATE TABLE IF NOT EXISTS project_progress_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT NOT NULL,
    log_date DATETIME DEFAULT CURRENT_TIMESTAMP,
    old_progress INTEGER,
    new_progress INTEGER,
    old_status TEXT,
    new_status TEXT,
    log_type TEXT DEFAULT '进度更新',
    description TEXT,
    operator TEXT
);

-- =====================================================
-- 创建索引
-- =====================================================
CREATE INDEX IF NOT EXISTS idx_project_status ON project_main_table(status);
CREATE INDEX IF NOT EXISTS idx_project_customer ON project_main_table(customer_id);
CREATE INDEX IF NOT EXISTS idx_project_source ON project_main_table(source_type, source_id);
CREATE INDEX IF NOT EXISTS idx_project_date ON project_main_table(start_date, end_date);
CREATE INDEX IF NOT EXISTS idx_project_manager ON project_main_table(project_manager);

-- =====================================================
-- 插入示例项目数据
-- =====================================================
INSERT OR IGNORE INTO project_main_table (
    project_id, project_name, project_code, project_description,
    customer_name, contact_person, project_location,
    start_date, end_date, status, progress, priority,
    budget, contract_amount, category_name, source_type,
    project_manager, remarks
) VALUES
('PRJ2024001', '航天测控数据采集系统', 'HT-DAQ-2024-001', '为航天科技集团研发的高精度数据采集系统',
 '中国航天科技集团', '张工', '北京市海淀区',
 '2024-01-15', '2024-12-31', '进行中', 65, '高',
 2500000, 2800000, '数据采集系统', '极光板卡', '李明', '重点项目'),

('PRJ2024002', '船舶动力监测系统', 'CB-MCS-2024-001', '大型船舶动力系统实时监测平台',
 '中国船舶工业集团', '李经理', '上海市浦东新区',
 '2024-02-01', '2024-10-31', '进行中', 45, '高',
 1800000, 2000000, '测控系统', '凯瑞板卡', '王强', '技术难度较高'),

('PRJ2024003', '智能电网监控升级', 'DW-AUTO-2024-001', '国家电网智能监控系统升级改造',
 '国家电网公司', '赵工', '北京市西城区',
 '2024-03-01', '2024-11-30', '进行中', 30, '普通',
 1200000, 1500000, '自动化改造', '机柜产品', '张伟', NULL),

('PRJ2024004', '石油管道监测系统', 'SY-MCS-2024-001', '长输管道安全监测系统',
 '中国石油天然气集团', '刘经理', '新疆乌鲁木齐',
 '2024-04-15', '2025-03-31', '进行中', 20, '紧急',
 3500000, 4000000, '测控系统', '工控机产品', '陈刚', '现场环境恶劣'),

('PRJ2023001', '轨道交通信号系统', 'GT-INTEG-2023-001', '城市轨道交通信号控制系统集成',
 '中车集团', '孙经理', '北京市丰台区',
 '2023-06-01', '2024-03-31', '已完成', 100, '高',
 2200000, 2500000, '系统集成', '集成产品', '李明', '项目圆满完成'),

('PRJ2023002', '通信基站监控平台', 'TX-SOFT-2023-001', '5G基站远程监控管理平台',
 '华为技术有限公司', '陈工', '深圳市龙岗区',
 '2023-08-01', '2024-02-28', '已完成', 100, '普通',
 800000, 950000, '软件开发', '上下位机原理', '王强', NULL),

('PRJ2024005', '新能源汽车测试平台', 'NY-DAQ-2024-001', '电动汽车电池测试数据采集平台',
 '比亚迪股份有限公司', '周工', '深圳市坪山区',
 '2024-05-01', '2024-12-31', '已暂停', 15, '普通',
 600000, 750000, '数据采集系统', '极光板卡', '张伟', '客户预算调整暂停'),

('PRJ2024006', '兵器试验数据系统', 'BQ-MCS-2024-001', '武器装备试验数据采集与分析系统',
 '中国兵器工业集团', '王主任', '内蒙古包头',
 '2024-06-01', '2024-12-15', '进行中', 85, '紧急',
 4200000, 5000000, '测控系统', '凯瑞板卡', '陈刚', '保密项目');
