-- ============================================================
-- 故障/问题清单模块 数据库表结构
-- 数据库: Measurement_ControlManager.db
-- 创建日期: 2024
-- ============================================================

-- ============================================================
-- 1. 故障/问题主表 (malfunction_main_table)
-- ============================================================
CREATE TABLE IF NOT EXISTS malfunction_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    
    -- 问题标识
    issue_id TEXT UNIQUE NOT NULL,          -- 问题ID (如 ISSUE-2024-0001)
    title TEXT NOT NULL,                     -- 问题标题
    description TEXT,                        -- 问题描述
    
    -- 分类信息
    category TEXT DEFAULT 'Bug',             -- 分类: Bug/需求/优化/咨询/任务
    module TEXT,                             -- 所属模块
    labels TEXT,                             -- 标签 (逗号分隔)
    
    -- 优先级与严重程度
    priority TEXT DEFAULT '普通',            -- 优先级: 紧急/高/普通/低
    severity TEXT DEFAULT '一般',            -- 严重程度: 致命/严重/一般/轻微
    
    -- 状态与进度
    status TEXT DEFAULT '待处理',            -- 状态: 待处理/处理中/待验证/已解决/已关闭/已拒绝
    progress INTEGER DEFAULT 0,              -- 处理进度 (0-100)
    
    -- 人员信息
    reporter TEXT,                           -- 报告人
    assignee TEXT,                           -- 责任人/指派人
    
    -- 时间信息
    report_date DATE,                        -- 报告日期
    due_date DATE,                           -- 预期解决日期
    resolved_date DATE,                      -- 实际解决日期
    
    -- 来源信息 (关联其他模块)
    source_type TEXT,                        -- 来源类型: 项目清单/极光板卡/凯瑞板卡/机柜产品等
    source_id TEXT,                          -- 来源ID
    source_name TEXT,                        -- 来源名称
    
    -- 解决方案
    solution TEXT,                           -- 解决方案
    impact_assessment TEXT,                  -- 影响评估
    
    -- 相关文档
    related_docs TEXT,                       -- 相关文档路径 (多个用换行分隔)
    
    -- 其他
    remarks TEXT,                            -- 备注
    
    -- 软删除标记
    is_deleted INTEGER DEFAULT 0,            -- 是否已删除 (0-否, 1-是)
    
    -- 时间戳
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    update_time DATETIME DEFAULT (datetime('now', 'localtime'))
);

-- 创建索引
CREATE INDEX IF NOT EXISTS idx_malfunction_issue_id ON malfunction_main_table(issue_id);
CREATE INDEX IF NOT EXISTS idx_malfunction_status ON malfunction_main_table(status);
CREATE INDEX IF NOT EXISTS idx_malfunction_priority ON malfunction_main_table(priority);
CREATE INDEX IF NOT EXISTS idx_malfunction_assignee ON malfunction_main_table(assignee);
CREATE INDEX IF NOT EXISTS idx_malfunction_category ON malfunction_main_table(category);
CREATE INDEX IF NOT EXISTS idx_malfunction_report_date ON malfunction_main_table(report_date);
CREATE INDEX IF NOT EXISTS idx_malfunction_due_date ON malfunction_main_table(due_date);
CREATE INDEX IF NOT EXISTS idx_malfunction_source ON malfunction_main_table(source_type, source_id);


-- ============================================================
-- 2. 问题时间线/操作日志表 (malfunction_timeline)
-- ============================================================
CREATE TABLE IF NOT EXISTS malfunction_timeline (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id TEXT NOT NULL,                  -- 关联的问题ID
    action_type TEXT NOT NULL,               -- 操作类型: 创建/更新/状态变更/指派/进度更新/备注/关闭
    content TEXT,                            -- 操作内容/描述
    operator TEXT,                           -- 操作人
    action_time DATETIME DEFAULT (datetime('now', 'localtime')),
    
    FOREIGN KEY (issue_id) REFERENCES malfunction_main_table(issue_id)
);

CREATE INDEX IF NOT EXISTS idx_timeline_issue_id ON malfunction_timeline(issue_id);
CREATE INDEX IF NOT EXISTS idx_timeline_action_time ON malfunction_timeline(action_time);


-- ============================================================
-- 3. 问题评论表 (malfunction_comments)
-- ============================================================
CREATE TABLE IF NOT EXISTS malfunction_comments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id TEXT NOT NULL,                  -- 关联的问题ID
    content TEXT NOT NULL,                   -- 评论内容
    author TEXT,                             -- 评论者
    parent_id INTEGER,                       -- 父评论ID (用于回复)
    is_deleted INTEGER DEFAULT 0,            -- 是否已删除
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    update_time DATETIME DEFAULT (datetime('now', 'localtime')),
    
    FOREIGN KEY (issue_id) REFERENCES malfunction_main_table(issue_id),
    FOREIGN KEY (parent_id) REFERENCES malfunction_comments(id)
);

CREATE INDEX IF NOT EXISTS idx_comments_issue_id ON malfunction_comments(issue_id);


-- ============================================================
-- 4. 问题附件表 (malfunction_attachments)
-- ============================================================
CREATE TABLE IF NOT EXISTS malfunction_attachments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id TEXT NOT NULL,                  -- 关联的问题ID
    file_name TEXT NOT NULL,                 -- 文件名
    file_path TEXT NOT NULL,                 -- 文件路径
    file_size INTEGER,                       -- 文件大小 (字节)
    file_type TEXT,                          -- 文件类型/扩展名
    uploader TEXT,                           -- 上传者
    upload_time DATETIME DEFAULT (datetime('now', 'localtime')),
    is_deleted INTEGER DEFAULT 0,
    
    FOREIGN KEY (issue_id) REFERENCES malfunction_main_table(issue_id)
);

CREATE INDEX IF NOT EXISTS idx_attachments_issue_id ON malfunction_attachments(issue_id);


-- ============================================================
-- 5. 问题关联表 (malfunction_relations)
-- ============================================================
CREATE TABLE IF NOT EXISTS malfunction_relations (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id TEXT NOT NULL,                  -- 主问题ID
    related_issue_id TEXT NOT NULL,          -- 关联问题ID
    relation_type TEXT DEFAULT '关联',       -- 关系类型: 关联/阻塞/被阻塞/重复/子问题
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    
    FOREIGN KEY (issue_id) REFERENCES malfunction_main_table(issue_id),
    FOREIGN KEY (related_issue_id) REFERENCES malfunction_main_table(issue_id)
);

CREATE INDEX IF NOT EXISTS idx_relations_issue_id ON malfunction_relations(issue_id);
CREATE INDEX IF NOT EXISTS idx_relations_related_id ON malfunction_relations(related_issue_id);


-- ============================================================
-- 6. 问题统计视图 (malfunction_statistics_view)
-- ============================================================
CREATE VIEW IF NOT EXISTS malfunction_statistics_view AS
SELECT 
    COUNT(*) as total_count,
    SUM(CASE WHEN status = '待处理' THEN 1 ELSE 0 END) as pending_count,
    SUM(CASE WHEN status = '处理中' THEN 1 ELSE 0 END) as processing_count,
    SUM(CASE WHEN status = '待验证' THEN 1 ELSE 0 END) as verifying_count,
    SUM(CASE WHEN status = '已解决' THEN 1 ELSE 0 END) as resolved_count,
    SUM(CASE WHEN status = '已关闭' THEN 1 ELSE 0 END) as closed_count,
    SUM(CASE WHEN status = '已拒绝' THEN 1 ELSE 0 END) as rejected_count,
    SUM(CASE WHEN priority = '紧急' THEN 1 ELSE 0 END) as urgent_count,
    SUM(CASE WHEN priority = '高' THEN 1 ELSE 0 END) as high_count,
    SUM(CASE WHEN due_date < date('now') AND status NOT IN ('已解决', '已关闭', '已拒绝') THEN 1 ELSE 0 END) as overdue_count,
    AVG(progress) as avg_progress
FROM malfunction_main_table
WHERE is_deleted = 0;


-- ============================================================
-- 7. 插入示例数据
-- ============================================================
INSERT OR IGNORE INTO malfunction_main_table (
    issue_id, title, description, category, module, priority, severity, status, progress,
    reporter, assignee, report_date, due_date
) VALUES 
('ISSUE-2024-0001', '项目清单导出Excel格式异常', '导出的Excel文件中日期列格式显示不正确，需要修复', 'Bug', '项目管理', '高', '一般', '处理中', 30, '张三', '李四', '2024-01-15', '2024-01-22'),
('ISSUE-2024-0002', '新增批量导入功能', '需要支持从Excel批量导入项目数据', '需求', '项目管理', '普通', '一般', '待处理', 0, '王五', '', '2024-01-16', '2024-02-01'),
('ISSUE-2024-0003', '优化首页加载速度', '首页加载时间过长，需要优化数据库查询', '优化', '界面', '普通', '轻微', '已解决', 100, '赵六', '李四', '2024-01-10', '2024-01-17'),
('ISSUE-2024-0004', '板卡参数查询问题', '特定型号板卡查询时返回空结果', 'Bug', '板卡管理', '紧急', '严重', '待处理', 0, '张三', '王五', '2024-01-18', '2024-01-19');

-- 插入时间线示例数据
INSERT OR IGNORE INTO malfunction_timeline (issue_id, action_type, content, operator) VALUES
('ISSUE-2024-0001', '创建', '问题已创建', '张三'),
('ISSUE-2024-0001', '指派', '问题已指派给 李四', '张三'),
('ISSUE-2024-0001', '状态变更', '状态更新为 处理中', '李四'),
('ISSUE-2024-0001', '进度更新', '进度更新为 30%', '李四'),
('ISSUE-2024-0003', '创建', '问题已创建', '赵六'),
('ISSUE-2024-0003', '状态变更', '状态更新为 已解决', '李四'),
('ISSUE-2024-0003', '关闭', '问题已关闭', '李四');


-- ============================================================
-- 工控机原理模块表 (principe_upper)
-- ============================================================
CREATE TABLE IF NOT EXISTS principe_upper_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT UNIQUE NOT NULL,          -- 设备型号ID
    brand TEXT,                              -- 品牌厂家
    cpu_model TEXT,                          -- CPU型号
    memory_capacity TEXT,                    -- 内存容量
    storage_capacity TEXT,                   -- 硬盘容量
    os_type TEXT,                            -- 操作系统
    expansion_slots TEXT,                    -- 扩展槽位
    interface_config TEXT,                   -- 接口配置
    power_consumption TEXT,                  -- 功耗
    working_temp TEXT,                       -- 工作温度
    cost REAL DEFAULT 0,                     -- 成本
    image_path1 TEXT,                        -- 图片路径1
    image_path2 TEXT,                        -- 图片路径2
    image_path3 TEXT,                        -- 图片路径3
    image_path4 TEXT,                        -- 图片路径4
    description TEXT,                        -- 功能描述
    status INTEGER DEFAULT 1,                -- 状态 (1-有效, 0-删除)
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    update_time DATETIME DEFAULT (datetime('now', 'localtime'))
);

CREATE TABLE IF NOT EXISTS principe_upper_project_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT UNIQUE NOT NULL,
    device_id TEXT NOT NULL,
    project_name TEXT,
    project_code TEXT,
    project_description TEXT,
    customer_name TEXT,
    project_location TEXT,
    start_date DATE,
    end_date DATE,
    status TEXT DEFAULT '进行中',
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_upper_main_table(device_id)
);

CREATE TABLE IF NOT EXISTS principe_upper_detail_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT NOT NULL,
    param_group TEXT,
    param_name TEXT,
    param_value TEXT,
    param_unit TEXT,
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_upper_main_table(device_id)
);


-- ============================================================
-- 便携式一体机原理模块表 (principe_integration)
-- ============================================================
CREATE TABLE IF NOT EXISTS principe_integration_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT UNIQUE NOT NULL,          -- 设备型号ID
    brand TEXT,                              -- 品牌厂家
    screen_size TEXT,                        -- 屏幕尺寸
    resolution TEXT,                         -- 分辨率
    cpu_model TEXT,                          -- CPU型号
    memory_capacity TEXT,                    -- 内存容量
    storage_capacity TEXT,                   -- 硬盘容量
    battery_capacity TEXT,                   -- 电池容量
    interface_config TEXT,                   -- 接口配置
    weight TEXT,                             -- 重量
    protection_level TEXT,                   -- 防护等级
    cost REAL DEFAULT 0,                     -- 成本
    image_path1 TEXT,                        -- 图片路径
    image_path2 TEXT,
    image_path3 TEXT,
    image_path4 TEXT,
    description TEXT,                        -- 功能描述
    status INTEGER DEFAULT 1,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    update_time DATETIME DEFAULT (datetime('now', 'localtime'))
);

CREATE TABLE IF NOT EXISTS principe_integration_project_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT UNIQUE NOT NULL,
    device_id TEXT NOT NULL,
    project_name TEXT,
    project_code TEXT,
    project_description TEXT,
    customer_name TEXT,
    project_location TEXT,
    start_date DATE,
    end_date DATE,
    status TEXT DEFAULT '进行中',
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_integration_main_table(device_id)
);

CREATE TABLE IF NOT EXISTS principe_integration_detail_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT NOT NULL,
    param_group TEXT,
    param_name TEXT,
    param_value TEXT,
    param_unit TEXT,
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_integration_main_table(device_id)
);


-- ============================================================
-- 上位机+调理箱原理模块表 (principe_uppercondition)
-- ============================================================
CREATE TABLE IF NOT EXISTS principe_uppercondition_main_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT UNIQUE NOT NULL,          -- 设备型号ID
    upper_model TEXT,                        -- 上位机型号
    condition_model TEXT,                    -- 调理箱型号
    channel_type TEXT,                       -- 通道类型
    channel_count INTEGER DEFAULT 0,         -- 通道数量
    sample_rate TEXT,                        -- 采样率
    interface_config TEXT,                   -- 接口配置
    power_supply TEXT,                       -- 供电方式
    protection_level TEXT,                   -- 防护等级
    cost REAL DEFAULT 0,                     -- 成本
    image_path1 TEXT,                        -- 图片路径
    image_path2 TEXT,
    image_path3 TEXT,
    image_path4 TEXT,
    description TEXT,                        -- 功能描述
    status INTEGER DEFAULT 1,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    update_time DATETIME DEFAULT (datetime('now', 'localtime'))
);

CREATE TABLE IF NOT EXISTS principe_uppercondition_project_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    project_id TEXT UNIQUE NOT NULL,
    device_id TEXT NOT NULL,
    project_name TEXT,
    project_code TEXT,
    project_description TEXT,
    customer_name TEXT,
    project_location TEXT,
    start_date DATE,
    end_date DATE,
    status TEXT DEFAULT '进行中',
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_uppercondition_main_table(device_id)
);

CREATE TABLE IF NOT EXISTS principe_uppercondition_detail_table (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    device_id TEXT NOT NULL,
    param_group TEXT,
    param_name TEXT,
    param_value TEXT,
    param_unit TEXT,
    remarks TEXT,
    create_time DATETIME DEFAULT (datetime('now', 'localtime')),
    FOREIGN KEY (device_id) REFERENCES principe_uppercondition_main_table(device_id)
);


-- ============================================================
-- 创建索引
-- ============================================================
CREATE INDEX IF NOT EXISTS idx_upper_device_id ON principe_upper_main_table(device_id);
CREATE INDEX IF NOT EXISTS idx_upper_project_device ON principe_upper_project_table(device_id);

CREATE INDEX IF NOT EXISTS idx_integration_device_id ON principe_integration_main_table(device_id);
CREATE INDEX IF NOT EXISTS idx_integration_project_device ON principe_integration_project_table(device_id);

CREATE INDEX IF NOT EXISTS idx_uppercondition_device_id ON principe_uppercondition_main_table(device_id);
CREATE INDEX IF NOT EXISTS idx_uppercondition_project_device ON principe_uppercondition_project_table(device_id);
