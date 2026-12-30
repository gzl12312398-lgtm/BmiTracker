# BMI 体质评估与趋势预测系统 — 项目说明书

> 版本：v2.0　|　日期：2026-12-27　|　小组：耿宗链、郭瑨、韦恩琪
> 课程：软件开发实习（Vibe Coding）　|　技术栈：C++17 / Qt 6.8 (MinGW 64-bit) / CMake / SQLite
> 配套文档：[BMI体质评估与趋势预测系统-项目分工.md](BMI体质评估与趋势预测系统-项目分工.md)

**本文档定义"做成什么样、算不算通过"**；进度与人员分工在《项目分工》文档中维护，本文档不重复记录进度。

| 你想确认 | 看哪里 |
| --- | --- |
| 这个需求属于哪个阶段、谁做 | §2.2 需求表（含阶段与负责人列） |
| 这个模块要提供哪些函数、签名是什么 | §9 模块接口契约 |
| 我这个功能算不算完成 | §10 测试与验收 |
| 每个阶段的技术交付物 | §11 阶段交付物 |
| 界面长什么样、控件怎么命名 | §7 界面设计 |

---

## 1. 项目概述

### 1.1 项目定位

本项目是一款**单机桌面端体重与体质管理工具**。用户录入身高与不同日期的体重后，系统自动计算 BMI、按中国成人标准给出体质分级，并通过时间序列折线图展示历史趋势，再用线性回归对未来 1–4 周的体重给出参考预测。

项目对应选题表中 **序号 19「BMI 体质评估与趋势预测」（难度 ★）**，核心技术落点为：**时间序列、线性回归、图表绘制、数据校验**。

### 1.2 目标

- 在实习周期内做出**完整、可运行、可打包**的 Windows 桌面程序。
- 功能边界克制，不做登录、云同步、多用户权限等超出范围的模块。
- 代码以 **Qt Widgets + 本地 SQLite** 实现，使用 Qt 6.8.3 基础模块（Core / Widgets / Sql / Gui），**不依赖 Qt Charts / Qt Multimedia**，降低环境配置风险。

### 1.3 范围边界

| 范围内（必做） | 范围外（明确不做） |
| --- | --- |
| 单人体质档案（身高、性别、年龄） | 用户注册 / 登录 / 权限 |
| 体重记录的增、删、改、查 | 云端同步 / 多设备 |
| BMI 计算与中国标准分级 | 第三方手环 / 体脂仪接入 |
| 体重 & BMI 趋势折线图（自绘） | 饮食、运动、睡眠记录 |
| 线性回归短期预测（1–4 周） | AI 问答、健康建议大模型 |
| 输入数据校验 | 付费、广告、社交功能 |
| SQLite 本地持久化 | 复杂报表导出（PDF/Excel） |

---

## 2. 需求分析

### 2.1 用户角色

- **唯一用户**：使用本电脑的本人。程序启动即进入主界面，无登录环节。

### 2.2 功能性需求（FR）

> "阶段"用于排期，"验收方式"用于判断是否真的做完。**每个 FR 只有一个主责人**（表中第一个人），标注两个名字的表示一人出规则、一人出界面，按 §9 接口契约衔接。

| 编号 | 需求 | 优先级 | 阶段 | 负责人 | 验收方式 |
| --- | --- | --- | --- | --- | --- |
| FR-1 | 录入身高（cm）、体重（kg）、测量日期、备注 | P0 | M2 / M3 | 郭瑨 | 界面手工验证 §10.2-2 |
| FR-2 | 编辑或删除已有记录 | P0 | M3 | 郭瑨 | 界面手工验证 §10.2-3、4 |
| FR-3 | 按时间倒序列出全部历史记录 | P0 | M2 / M3 | 郭瑨 | 表格首行为最新一条 |
| FR-4 | 自动计算 BMI = 体重(kg) / 身高(m)²，保留 1 位小数 | P0 | M2 | 韦恩琪 | 算法用例 §10.1-1~5 |
| FR-5 | 按中国成人标准分级：偏瘦 <18.5；正常 18.5–23.9；超重 24.0–27.9；肥胖 ≥28.0 | P0 | M2 | 韦恩琪 | 算法用例 §10.1-1~5 |
| FR-6 | 展示当前 BMI、所处区间、与上一次记录的变化（kg / BMI） | P0 | M3 | 郭瑨 | 顶部信息卡对比手算 |
| FR-7 | 用 QPainter 自绘体重折线趋势图，带坐标轴、数据点 | P0 | M3 | 韦恩琪 | 6 条数据出线正确 |
| FR-8 | 基于最近 N 条记录做最小二乘线性回归，外推未来 1–4 周，以虚线显示 | P0 | M2 / M3 | 韦恩琪 | 算法用例 §10.1-8、9 + 图表虚线 |
| FR-9 | 数据校验：身高 50–250 cm、体重 10–300 kg、日期 ≤ 今天、同一天重复录入给提示 | P0 | M2 / M3 | 韦恩琪（规则）/ 郭瑨（提示） | 算法用例 §10.1-6、7 + 界面验证 |
| FR-10 | 关闭程序后数据不丢失（SQLite 持久化） | P0 | M2 | 耿宗链 | §10.2-5 |
| FR-11 | 提供简单的目标体重设置与"距目标还差多少"提示 | P1 | M3 | 郭瑨 + 韦恩琪 | 图表目标线可见 |
| FR-12 | 图表支持鼠标悬停查看该日数据 | P1 | M3 | 韦恩琪 | 悬停出现提示框 |

**优先级约定**：P0 完成后才做 P1。时间不够时按《项目分工》§11 的顺序砍 P1。

### 2.3 非功能性需求（NFR）

| 编号 | 项 | 指标 | 谁来验证 | 何时验证 |
| --- | --- | --- | --- | --- |
| NFR-1 | 性能 | 1000 条记录内，列表与图表刷新 < 200 ms | 韦恩琪 | M4 |
| NFR-2 | 兼容性 | Windows 10/11 64 位；Qt 6.8.3 MinGW 构建 | 全员 | M0 |
| NFR-3 | 可移植性 | `windeployqt` 打包后，拷贝目录即可运行 | 耿宗链 | M4 |
| NFR-4 | 可维护性 | 数据层 / 计算层 / UI 层分离，关键算法可独立测试 | 全员（代码评审时检查） | 每个 PR |
| NFR-5 | 易用性 | 主操作不超过 3 次点击；错误提示用中文，位置就近 | 郭瑨 | M3 |

---

## 3. 运行环境与技术选型

### 3.1 运行环境

| 项 | 版本 / 说明 |
| --- | --- |
| 操作系统 | Windows 10 / 11 64 位 |
| 编译器 | MinGW 13.1.0 64 位（g++） |
| Qt | 6.8.3（MinGW 64-bit） |
| 构建 | CMake ≥ 3.20 |
| 数据库 | SQLite 3（由 Qt6Sql 模块自带驱动） |
| 开发工具 | Trae（三人统一） |

### 3.2 团队环境基线（硬口径）

完整的自查表与登记流程见《项目分工》§3。这里只列**会导致编译失败**的硬口径：

| 项 | 统一口径 | 违反后果 |
| --- | --- | --- |
| Qt 主版本 | **Qt 6.x**（禁止 Qt 5） | Qt5/Qt6 在 `QTime`、`QTextCodec`、`QProcess`、信号槽写法上有不兼容变更，混用必然编译报错 |
| 编译器套件 | **MinGW 13.1.0 64-bit**（禁止 MSVC） | obj/lib/DLL 互不兼容，链接必失败 |
| C++ 标准 | **C++17**（在 `CMakeLists.txt` 写死） | 有人用 C++20 特性，别人编译直接挂 |
| CMake 最低版本 | **≥ 3.20**（写在 `CMakeLists.txt`） | 低版本无法解析工程 |
| Qt 安装路径 | `D:\Qt` 或 `C:\Qt`，不要带空格 | 空格路径在 CMake + MinGW 下偶发编码问题 |
| 仓库 | 同一个 GitHub 仓库 + `main` + 每人 feature 分支 | 各自为战，最后合不上 |

**CMake 兜底写法**（确保小版本差异不导致 `find_package` 失败）：

```cmake
cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)
```

**打包说明**：`windeployqt` 只在组长机器上执行一次，产出的 release 目录是**自包含**的，不要求其他成员或答辩机器再装 Qt。

### 3.3 用到的 Qt 模块

| 模块 | 用途 | 是否在 `find_package` 中 |
| --- | --- | --- |
| Qt6 Core | 数据结构、信号槽、日期时间 | 是 |
| Qt6 Widgets | 全部界面 | 是 |
| Qt6 Sql | SQLite 访问 | 是 |
| Qt6 Gui | `QPainter`、`QFont`、`QToolTip`（随 Widgets 自动引入） | 否（无需单独声明） |

### 3.4 为什么不选 Qt Charts

出于环境一致性考虑，不引入 Qt Charts / Qt Graphs 等额外模块，避免组内成员都要重新安装。**折线图使用 QPainter 自绘**：坐标轴、刻度、数据点、预测虚线全部手写，代码量可控，答辩时也能清楚讲清"图表绘制"这一核心技术点。

---

## 4. 系统架构

### 4.1 分层结构

```
┌──────────────────────────────────────────────┐
│                 UI 层 (Widgets)              │
│  主窗口 / 录入对话框 / 图表控件 / 历史列表    │
└───────────────┬──────────────────────────────┘
                │ 函数调用 + 槽
┌───────────────▼──────────────────────────────┐
│              业务计算层 (Core)               │
│  BmiCalculator / TrendPredictor / Validator   │
└───────────────┬──────────────────────────────┘
                │ 纯 C++ 接口
┌───────────────▼──────────────────────────────┐
│              数据访问层 (DAO)                 │
│       MeasurementRepository (SQLite)         │
└──────────────────────────────────────────────┘
```

**分层纪律（代码评审会检查）**：

- `src/core/` 与 `src/data/` **不许 include 任何 UI 头文件**（`QWidget`、`QDialog` 等）。算法层只依赖 `QDate`、`QString` 这类非 UI 类型。
- `src/ui/` 不许直接写 SQL，所有数据库操作都走 `MeasurementRepository`。
- 计算层与数据层都是静态无状态或纯数据类，方便 `tests/` 独立调用。

### 4.2 目录结构与文件归属

```
BmiTracker/                        ← GitHub 仓库根目录
├── CMakeLists.txt                 ← 耿宗链
├── README.md                      ← 耿宗链
├── .gitignore                     ← 耿宗链
├── assets/
│   └── demo_seed.sql              ← 郭瑨（演示数据生成脚本）
├── src/
│   ├── main.cpp                   ← 耿宗链
│   ├── ui/
│   │   ├── MainWindow.h/.cpp      ← 郭瑨
│   │   ├── RecordDialog.h/.cpp    ← 郭瑨
│   │   └── ChartWidget.h/.cpp     ← 韦恩琪
│   ├── core/
│   │   ├── BmiCalculator.h/.cpp   ← 韦恩琪
│   │   ├── TrendPredictor.h/.cpp  ← 韦恩琪
│   │   └── Validator.h/.cpp       ← 韦恩琪
│   └── data/
│       ├── Measurement.h          ← 耿宗链
│       └── MeasurementRepository.h/.cpp  ← 耿宗链
└── tests/
    ├── test_core.cpp              ← 韦恩琪（9 条算法用例）
    ├── db_smoke.cpp               ← 耿宗链（M1 SQLite 连通）
    └── db_crud.cpp                ← 耿宗链（M2 增删改查）
```

**一个文件只有一个负责人。** 需要改别人的文件，在群里说或提 Issue，不要自己动手（规则见《项目分工》§1.1）。

---

## 5. 数据设计

### 5.1 数据库文件

- 路径：`QCoreApplication::applicationDirPath() + "/bmi_tracker.db"`（首次运行自动创建）。
- 该文件**不入 Git**（已在 `.gitignore` 中）。演示数据用 `assets/demo_seed.sql` 生成。

### 5.2 表结构

**表 `profile`（用户档案，单行）**

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| id | INTEGER PRIMARY KEY CHECK (id = 1) | 固定为 1 |
| height_cm | REAL NOT NULL | 身高 |
| gender | TEXT | male / female / unknown |
| birth_year | INTEGER | 出生年份，可空 |
| target_weight_kg | REAL | 目标体重，可空 |

**表 `measurements`（体重测量记录）**

| 字段 | 类型 | 说明 |
| --- | --- | --- |
| id | INTEGER PRIMARY KEY AUTOINCREMENT | |
| date | TEXT NOT NULL UNIQUE | ISO 日期，如 `2026-12-26` |
| weight_kg | REAL NOT NULL | 体重 |
| height_cm | REAL NOT NULL | 当次身高（避免档案变更影响历史） |
| note | TEXT | 备注，可空 |

索引：`CREATE INDEX IF NOT EXISTS idx_measure_date ON measurements(date DESC);`

### 5.3 实体类

```cpp
struct Measurement {
    int id = -1;
    QDate date;
    double weightKg = 0.0;
    double heightCm = 0.0;
    QString note;
};

struct Profile {
    double heightCm = 0.0;
    QString gender;
    int birthYear = 0;
    std::optional<double> targetWeightKg;
};
```

### 5.4 表结构变更规则

- 实习周期内**不改表结构**。确需改动（例如加字段）必须在群里说明，由耿宗链同时改 `initSchema()` 与本文档，并在 PR 描述里写"表结构变更，老数据库需删除重建"。
- 不做数据迁移脚本，答辩前删掉 `bmi_tracker.db` 重新录入即可。
- `initSchema()` 必须使用 `CREATE TABLE IF NOT EXISTS`，重复调用不报错（程序每次启动都会调用一次）。

---

## 6. 核心算法说明

### 6.1 BMI 计算与分级

```
bmi = weightKg / (heightCm / 100)^2
```

中国成人标准（WS/T 428-2013）：

| BMI 区间 | 分级 |
| --- | --- |
| < 18.5 | 偏瘦 |
| 18.5 – 23.9 | 正常 |
| 24.0 – 27.9 | 超重 |
| ≥ 28.0 | 肥胖 |

**注（关键口径，务必按此实现）**：

- **分级判定使用未四舍五入的原始 BMI**，只在**显示**时保留 1 位小数。
- 因此 170 cm / 69.3 kg → 原始 23.979 → 显示 `24.0` 但分级为"正常"。这是刻意接受的显示误差，**不要为了好看改成按显示值分级**，否则边界用例会来回摇摆。
- `heightCm <= 0` 时 `compute` 返回 `0.0`，不抛异常、不崩溃。

### 6.2 线性回归预测（最小二乘法）

取最近 N 条记录（默认 N = 8，最少 3 条），把日期换算为距第一天的天数 x，体重为 y：

```
斜率 k = (N·Σxy − Σx·Σy) / (N·Σx² − (Σx)²)
截距 b = (Σy − k·Σx) / N
预测 y(x) = k·x + b
```

- 外推未来 7 / 14 / 21 / 28 天，在图中以**虚线 + 不同颜色**画出。
- 若记录数 < 3，`fit()` 返回 `std::nullopt`，图表区显示"数据不足，无法预测"。
- 计算 R²（决定系数），R² < 0.2 时提示"近期波动较大，预测仅供参考"。
- **边界口径**：所有 x 相同时（只有 1 条记录或日期重复）分母为 0，此时直接返回 `std::nullopt`；体重完全相同时斜率为 0，R² 记为 1.0（属正常结果，不是错误）。

### 6.3 数据校验规则（Validator）

| 字段 | 规则 | 错误提示（原文照用） |
| --- | --- | --- |
| 身高 | 50.0 – 250.0 cm | 身高需在 50–250 cm 之间 |
| 体重 | 10.0 – 300.0 kg | 体重需在 10–300 kg 之间 |
| 日期 | 不得晚于今天 | 不能录入未来日期 |
| 日期重复 | 同一日期已存在记录 | 该日期已有记录，请修改日期 |
| 空值 | 必填项不允许为空 | 请填写完整 |

**编辑模式的特殊处理**：编辑已有记录时，`sameDateExists` 由调用方传 `false`（因为"重复"的就是自己），否则改自己的记录会被误判成重复。

---

## 7. 界面设计（页面清单）

### 7.1 主窗口

- 顶部：当前身高、当前 BMI、分级标签、较上次变化。
- 中部：趋势折线图控件（`ChartWidget`）。
- 底部：历史记录表格（日期 / 体重 / BMI / 备注）。
- 右侧按钮组：新增记录、编辑选中、删除选中、设置目标体重、退出。

**控件命名约定**（M2 用占位控件，M3 替换时必须保持对象名一致）：

| 对象名 | 类型 | 说明 |
| --- | --- | --- |
| `chartPlaceholder` | `QWidget` | M2 占位，M3 替换为 `ChartWidget` |
| `historyTable` | `QTableWidget` | 4 列：日期 / 体重 / BMI / 备注 |
| `bmiValueLabel` | `QLabel` | 当前 BMI，保留 1 位小数 |
| `classifyLabel` | `QLabel` | 分级胶囊 |
| `deltaLabel` | `QLabel` | 较上次变化 |
| `btnAdd` / `btnEdit` / `btnRemove` / `btnTarget` | `QPushButton` | 右侧按钮组 |

**分级配色**（用 `QPalette` 或 `QLabel` 背景色实现，不引入 QSS 过度美化）：偏瘦=蓝、正常=绿、超重=橙、肥胖=红。

### 7.2 新增/编辑记录对话框

- 字段：日期（`QDateEdit`，`setMaximumDate(QDate::currentDate())`）、体重（`QDoubleSpinBox`，10–300，1 位小数）、身高（`QDoubleSpinBox`，50–250，1 位小数）、备注（`QLineEdit`）。
- 实时显示 BMI 与分级预览（每次 `valueChanged` 都调 `BmiCalculator`）。
- 校验失败：输入框边框标红 + 下方显示错误文字，**不弹全局 MessageBox**。

### 7.3 图表控件 ChartWidget（QPainter 自绘）

- X 轴：日期；Y 轴：体重（kg）。
- 历史数据：**实线 + 圆点**；预测段：**虚线**；目标体重：**水平点划线**。
- 绘制顺序固定为：边框 → 网格 → 坐标轴刻度 → 历史折线 → 预测折线 → 目标线 → 提示文字，避免相互遮挡。
- 数据点不足 3 条：居中显示"数据不足，无法预测"，但仍画出已有数据点。
- 窗口缩放：Y 轴刻度数量随高度调整，X 轴日期标签按点数抽稀，**不允许文字重叠**。
- 支持鼠标悬停显示该点详情（`QToolTip`），命中半径 ≥ 8 px。

---

## 8. 关键流程

### 8.1 新增记录流程

```
点击"新增"(btnAdd)
   │
   ▼
弹出 RecordDialog ──► 用户填写字段（实时预览 BMI）
   │
   ▼
Validator::checkMeasurement(..., sameDateExists)  ──失败──► 输入框标红 + 就近文字提示，停留对话框
   │ 成功（编辑自己那条时 sameDateExists 传 false）
   ▼
编辑模式? ──是──► DAO::update(measurement)
   │ 否
   ▼
DAO::insert(measurement)
   │ 成功
   ▼
MainWindow::refreshAll()
   │
   ├──► 重新 DAO::allSortedByDate() → historyTable 刷新
   ├──► 顶部 bmiValueLabel / classifyLabel / deltaLabel 刷新
   └──► ChartWidget::setData() + setFit() 重绘
```

**信号归属（明确到这里，避免各写一套）**：

- `dataChanged()` 信号定义在 `MainWindow` 里，**由 MainWindow 在写库成功后自己 emit、自己响应的槽 `refreshAll()` 接**。
- 不引入独立的信号中心或控制器类。UI 层的刷新逻辑全部收敛在 `MainWindow::refreshAll()` 一个函数里，任何人加新控件只需在这一个函数里加一行。
- `RecordDialog` 只负责收集数据，**不直接调 DAO**；它把结果返回给 `MainWindow`，由 `MainWindow` 执行写库。

### 8.2 预测绘制流程

```
ChartWidget::setData(records) → update() → paintEvent()
   │
   ├── records.size() < 3 → 绘制已有数据点 + "数据不足，无法预测"
   │
   ├── TrendPredictor::fit(records) → k, b, rSquared
   ├── 绘制边框 + 网格 + 坐标轴（Y 轴范围 = 历史与预测值的 min/max 上下留白）
   ├── 绘制历史折线（实线 + 圆点）
   ├── 绘制预测折线（虚线，今天 + 7/14/21/28 天共 4 点，起点接最后一条历史记录）
   ├── 绘制目标体重水平点划线（若有）
   └── R² < 0.2 → 图中提示"近期波动较大，预测仅供参考"
```

---

## 9. 模块接口契约

> **这是三人并行开发的合同。** 头文件在 M1 结束前必须进 main（时点见《项目分工》§9）。签名一旦冻结，改动方必须通知所有调用方。

### 9.1 数据访问层（耿宗链提供）

```cpp
// src/data/Measurement.h
struct Measurement {
    int id = -1;
    QDate date;
    double weightKg = 0.0;
    double heightCm = 0.0;
    QString note;
};

struct Profile {
    double heightCm = 0.0;
    QString gender;              // "male" / "female" / "unknown"
    int birthYear = 0;
    std::optional<double> targetWeightKg;
};

// src/data/MeasurementRepository.h
class MeasurementRepository {
public:
    bool initSchema();                                       // 建表 + 索引，可重复调用
    bool insert(const Measurement& m);                       // date 已存在则失败
    bool update(const Measurement& m);                       // 按 id 更新
    bool remove(int id);                                     // 按 id 删除
    QList<Measurement> allSortedByDate(Qt::SortOrder order = Qt::DescendingOrder);
    std::optional<Measurement> findByDate(const QDate& date); // 用于同日重复判定
    std::optional<Profile> profile();
    bool saveProfile(const Profile& p);
};
```

**约定**：所有方法失败时返回 `false` / `std::nullopt`，并 `qWarning()` 输出 `QSqlError::text()`；不抛异常，UI 只需处理返回值。

### 9.2 业务计算层（韦恩琪提供）

```cpp
// src/core/BmiCalculator.h
class BmiCalculator {
public:
    static double compute(double weightKg, double heightCm);  // heightCm<=0 返回 0.0
    static QString classify(double bmi);                      // 偏瘦/正常/超重/肥胖
};

// src/core/Validator.h
struct ValidateResult {
    bool ok = true;
    QString message;                     // ok=false 时的中文提示原文
};

class Validator {
public:
    static ValidateResult checkMeasurement(double heightCm, double weightKg,
                                           const QDate& date,
                                           bool sameDateExists);
};

// src/core/TrendPredictor.h
struct Fit {
    double slope = 0.0;
    double intercept = 0.0;
    double rSquared = 0.0;
};

class TrendPredictor {
public:
    static std::optional<Fit> fit(const QList<Measurement>& records, int maxCount = 8);
    static double predict(const Fit& fit, const QDate& targetDate, const QDate& firstDate);
};
```

**约定**：

- 三个类全部 `static`，无状态，可直接在 `tests/` 里调用。
- `fit` 记录数 < 3 或 x 全相同时返回 `std::nullopt`；成功时只取最后 `maxCount` 条参与拟合。
- `predict` 的 `firstDate` 必须与 `fit` 内部使用的第一天一致，否则预测点会整体平移。

### 9.3 图表控件（韦恩琪提供，郭瑨调用）

```cpp
// src/ui/ChartWidget.h
class ChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);
public slots:
    void setData(const QList<Measurement>& records);
    void setFit(const std::optional<Fit>& fit);
    void setTargetWeight(const std::optional<double>& kg);
};
```

**约定**：三个槽都可以在任意顺序、任意次数调用，内部只记录数据并 `update()`，不主动读数据库。没有数据时画空坐标系，不崩溃。

### 9.4 调用方责任（郭瑨）

`MainWindow` 是唯一把所有模块串起来的地方，必须做到：

| 场景 | 必须调用 |
| --- | --- |
| 启动 / 数据变更后 | `repo.allSortedByDate()` → `chart->setData()` → `TrendPredictor::fit()` → `chart->setFit()` |
| 设置目标体重后 | `repo.saveProfile()` → `chart->setTargetWeight()` |
| 对话框保存前 | `Validator::checkMeasurement()` → `repo.findByDate()` → `insert`/`update` |
| 对话框输入变化 | `BmiCalculator::compute()` + `classify()` 实时预览 |

---

## 10. 测试与验收

### 10.1 算法单元测试（韦恩琪，M2 完成）

在 `tests/test_core.cpp` 中实现，用 `assert` 或 `if/else + qWarning` 输出 PASS/FAIL，不依赖 Qt Test 框架。

| 用例 | 输入 | 预期 | 判定方式 |
| --- | --- | --- | --- |
| 1. BMI 正常 | 身高 170，体重 65 | BMI 22.5，正常 | `compute` 容差 ±0.05 |
| 2. BMI 偏瘦 | 身高 170，体重 50 | BMI 17.3，偏瘦 | 同上 |
| 3. BMI 肥胖 | 身高 170，体重 85 | BMI 29.4，肥胖 | 同上 |
| 4. 边界值 23.9 | 身高 170，体重 69.0 | 原始 23.875 → 正常 | 判定用原始值，显示 23.9 |
| 5. 边界值 24.0 | 身高 170，体重 69.4 | 原始 24.014 → 超重 | 判定用原始值，显示 24.0 |
| 6. 校验：身高过矮 | 身高 40 | 拒绝，提示"身高需在 50–250 cm 之间" | 比对提示原文 |
| 7. 校验：未来日期 | 明天 | 拒绝，提示"不能录入未来日期" | 比对提示原文 |
| 8. 回归：线性数据 | 连续 7 天，体重 60→66（每天 +1） | 斜率 1.0，R² 1.0 | 容差 ±0.01 |
| 9. 回归：数据不足 | 仅 2 条记录 | 返回 `std::nullopt` | 判空 |

**验收标准**：9 条全部 PASS，输出可截图；截图放进 PR 描述，M4 时再放进答辩 PPT。

### 10.2 端到端验收（M4，全员，逐条勾）

| 序号 | 操作 | 预期 | 责任人 |
| --- | --- | --- | --- |
| 1 | 删除 `bmi_tracker.db` 后启动 | 自动建库建表，界面正常无报错 | 耿宗链 |
| 2 | 依次录入 6 条跨度 4 周的记录 | 列表、图表、预测线全部正确刷新 | 郭瑨 |
| 3 | 修改其中一条记录的体重 | 表格、顶部信息、图表、预测线同步变化 | 郭瑨 |
| 4 | 删除一条记录 | 图表点数减少 1，顶部分级更新 | 郭瑨 |
| 5 | 关闭程序再打开 | 数据仍在 | 耿宗链 |
| 6 | 输入非法值（身高 40、未来日期、体重 400） | 被拦截并给出中文就近提示 | 韦恩琪 |
| 7 | `windeployqt` 打包后拷到未配置 Qt 的环境 | 双击 exe 能运行，能读写数据库 | 耿宗链 |

**验收记录（2026-12-30，全部在 `dist\BmiTracker\` 的自包含目录上实测）**

| 序号 | 执行人 | 日期 | 结论 | 证据 |
| --- | --- | --- | --- | --- |
| 1 | 耿宗链 | 2026-12-30 | 通过 | 删掉 `bmi_tracker.db` 后启动：顶部显示"当前身高 — / 当前 BMI — / 暂无记录"，图表提示"暂无数据，请先录入记录"，表格空；exe 同目录自动重建 24 KB 数据库 |
| 2 | 耿宗链 / 郭瑨 | 2026-12-30 | 通过 | 耿宗链：用 `assets/demo_seed.sql` 灌入 8 条跨 4 周（12-02 ~ 12-30）数据后启动：表格 8 行倒序、顶部卡片与图表同步，历史实线 + 预测虚线（延伸至 01-27）+ 目标线 68.0 全部正确；再手工新增一条，列表/图表/信息卡即时刷新。郭瑨：#6 合入 main 后按同一脚本复跑，8 条写入（表格 8 行倒序、顶部 175.0 cm / BMI 22.9 / 正常 / 较上次 -0.6 kg / 距目标 2.2 kg，图表历史实线 + 预测虚线 + 目标线 68.0 均正常），截图见 `docs/m4-acceptance/10.2-2_demo_seed脚本_8条记录.png` |
| 3 | 耿宗链 | 2026-12-30 | 通过 | 编辑 2026-12-29：对话框回填 70.8 kg / 175.0 cm / "已修正"、预览 23.1；不改直接保存成功，表格与图表同步 |
| 4 | 耿宗链 | 2026-12-30 | 通过 | 删除 2026-12-30 记录：5 行 → 4 行，图表少 1 个历史点，顶部卡片 BMI 22.9 → 23.1、距目标 2.8 kg |
| 5 | 耿宗链 | 2026-12-30 | 通过 | 退出后重新启动：4 条记录仍在（数据落在 exe 同目录的 `bmi_tracker.db`） |
| 6 | 韦恩琪 / 耿宗链 | 2026-12-30 | 通过 | UI 侧：身高 40 → 输入框标红 + 下方"身高需在 50–250 cm 之间"，对话框不关闭；未来日期在控件层就被钳制（键入 2027-01-05 变成 2026-01-05）。Validator 探针（直连 `Validator.cpp` 编译运行）：体重 400 → "体重需在 10–300 kg 之间"，身高 40、未来日期、同日重复三条均被拒，正常值通过 |
| 7 | 耿宗链 | 2026-12-30 | 通过 | `dist\BmiTracker\` 共 24 个文件 / 37.7 MB；把 PATH 缩到只剩 `C:\Windows\system32`、整目录拷到 `%TEMP%` 后启动正常，进程加载的是目录内 `sqldrivers\qsqlite.dll`，重启数据保留 |

> 七条已于 2026-12-30 全部通过。第 6 条的 UI 部分由耿宗链实测，算法分支由韦恩琪在 §10.3 补充测试时复核；第 2 条的"本条记录由 `assets/demo_seed.sql` 灌入"，郭瑨已在 #6 合入 main 后按同一脚本复跑并复签（14 项检查 0 失败，截图见 `docs/m4-acceptance/10.2-2_demo_seed脚本_8条记录.png`）。

### 10.3 补充测试（M4，韦恩琪）

| 项 | 输入 | 要求 |
| --- | --- | --- |
| 极端少量数据 | 1 条、2 条记录 | 不崩溃，显示"数据不足，无法预测" |
| 体重完全相同 | 5 条同为 70 kg | 斜率 0，折线水平，不出现 NaN |
| 日期跨度极大 | 首条与末条相距 1 年 | 图表 X 轴标签不重叠 |
| 性能 | 1000 条记录 | 表格与图表刷新 < 200 ms（NFR-1） |
| 连点操作 | 快速点"新增/删除" 20 次 | 不崩溃，不出现多个残留弹窗 |

---

## 11. 阶段交付物（技术侧定义）

> 人员分工、时间与当前进度见《项目分工》§0 与 §4–§8。这里只定义**每个阶段结束时仓库里必须存在什么**。

| 阶段 | 仓库里必须存在 | 判定通过的方式 |
| --- | --- | --- |
| **M1** 工程骨架 | `CMakeLists.txt`、`src/main.cpp`、可运行空窗口、`src/data/*.h`、`src/core/*.h`、`src/ui/ChartWidget.h`、`tests/db_smoke.cpp` | 新克隆者可一条命令跑起窗口；所有头文件在 main |
| **M2** 数据层与计算层 | `MeasurementRepository.cpp`、`BmiCalculator.cpp`、`Validator.cpp`、`TrendPredictor.cpp`、`tests/db_crud.cpp`、`tests/test_core.cpp`、主窗口静态布局 | 9 条算法用例全 PASS；DAO 全链路通过且重启数据仍在 |
| **M3** 界面与图表 | 完整 `MainWindow`、`RecordDialog`、`ChartWidget` | §10.2 的 2/3/4/6 条通过；图表四种元素齐全 |
| **M4** 联调与打包 | `dist/BmiTracker/`（不入库）、`README.md`、`assets/demo_seed.sql`、tag `v1.0.0` | §10.2 全部 7 条通过；§10.3 补充测试有结论 |
| **M5** 答辩准备 | PPT ≤10 页、演示脚本、截图包、问题预案 | 三人能各自独立完成 5 分钟演示 |

---

## 12. 风险与对策

| 风险 | 影响 | 对策 |
| --- | --- | --- |
| QPainter 坐标换算卡壳 | 高 | 先用 100×100 的 demo 把坐标轴跑通，再替换真实数据；必要时临时引入 Qt Charts 兜底 |
| SQLite 驱动在 MinGW 下不可用 | 中 | M1 就做 `QSqlDatabase::addDatabase("QSQLITE")` 连通性验证（`tests/db_smoke.cpp`），不通则改 JSON 文件持久化 |
| 三人并行时接口对不上 | 中 | M1 结束前头文件全部进 main（§9）；改签名必须群里通知 |
| 同时改同一文件产生冲突 | 中 | 按 §4.2 的文件归属表执行，一个文件一个负责人 |
| 用 Trae 生成的代码互相风格不一致 | 中 | 每人在同一个文件内保持自己的风格；公共接口以 §9 签名为准，AI 生成后必须自己读懂再提 |
| 时间紧做不完 | 中 | P1 需求（目标体重、悬停提示）随时可砍，保 P0，顺序见《项目分工》§11 |
| 只在开发机跑得起来 | 高 | M4 必须把 `dist/` 拷到无 Qt 环境实测，不许"应该能跑" |

---

## 13. 答辩演示脚本（建议口径）

1. 打开程序 → "这是一个基于 Qt 6 的单机 BMI 管理工具，数据存本地 SQLite，不联网。"
2. 录入一条新记录 → 现场展示校验（故意输一个非法身高，看拦截与就近提示）。
3. 切换到图表 → 展示历史趋势实线 + 未来 4 周预测虚线 + R² 提示。
4. 修改一条历史记录的体重 → 展示表格、顶部信息、图表、预测同时变化。
5. 关闭程序重开 → 证明 SQLite 持久化生效。
6. 打开打包目录 → 说明已用 `windeployqt` 发布到无 Qt 环境可运行。
7. 展示 `tests/test_core.cpp` 的 9 条 PASS 输出 → 说明算法经过独立验证。

---

## 14. 文档变更记录

| 日期 | 版本 | 改动内容 | 改动人 |
| --- | --- | --- | --- |
| 2026-12-26 | v1.0 | 初版说明书 | 耿宗链 |
| 2026-12-27 | v2.0 | ① 新增 §9 模块接口契约（三人并行的合同）；② FR/NFR 表补充阶段、负责人、验收方式；③ 新增 §11 阶段交付物；④ 目录结构标注文件归属；⑤ 修正 §6.1 分级口径（用原始值判定）与 §10.1 边界用例（69.0 / 69.4）；⑥ §3.3 去掉不需要的 Qt6 Svg；⑦ 明确 `dataChanged()` 与 `refreshAll()` 的归属；⑧ 新增 §10.3 补充测试与 §14 变更记录 | 耿宗链 |

— 文档完 —
