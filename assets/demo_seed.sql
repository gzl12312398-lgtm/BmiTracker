-- BmiTracker 演示数据脚本（M4 交付物）
--
-- 用法（任选其一，都在 exe 同目录执行）：
--   1) 先启动一次程序，让它建好表结构，再执行本脚本；
--   2) 直接对已有的 bmi_tracker.db 执行。
--
--   sqlite3 bmi_tracker.db < assets/demo_seed.sql
--
-- 说明：
--   * 日期用相对当天计算，所以任何时候执行都是"最近 4 周"，不会过期；
--   * 脚本可重复执行：先清空两张表再写入；
--   * 8 条记录、跨度 28 天，满足说明书 §10.2 第 2 条"6 条跨度 4 周"的验收要求；
--   * 体重从 74.2 递减到 70.2，线性回归斜率为负，图表会画出向下的预测虚线。

BEGIN;

DELETE FROM measurements;
DELETE FROM profile;

-- 档案：身高 175 cm、目标体重 68 kg（图表上的绿色目标线）
INSERT INTO profile (id, height_cm, gender, birth_year, target_weight_kg)
VALUES (1, 175.0, '男', 1998, 68.0);

-- 8 条记录，每 4 天一条，跨 4 周
INSERT INTO measurements (date, weight_kg, height_cm, note) VALUES
    (date('now', 'localtime', '-28 day'), 74.2, 175.0, '第1天：开始记录'),
    (date('now', 'localtime', '-24 day'), 73.6, 175.0, '晨起空腹'),
    (date('now', 'localtime', '-20 day'), 73.1, 175.0, '晨起空腹'),
    (date('now', 'localtime', '-16 day'), 72.4, 175.0, '晚饭前'),
    (date('now', 'localtime', '-12 day'), 71.8, 175.0, '晨起空腹'),
    (date('now', 'localtime', '-8 day'),  71.6, 175.0, '出差，酒店体重秤'),
    (date('now', 'localtime', '-4 day'),  70.8, 175.0, '晨起空腹'),
    (date('now', 'localtime', '0 day'),   70.2, 175.0, '晨起空腹');

COMMIT;

-- 自检：应输出 8 条记录与 1 行档案
SELECT COUNT(*) AS 记录数 FROM measurements;
SELECT height_cm AS 身高, target_weight_kg AS 目标体重 FROM profile WHERE id = 1;
