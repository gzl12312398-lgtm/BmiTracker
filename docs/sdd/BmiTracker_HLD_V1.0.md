# BmiTracker 概要设计说明书（HLD） V1.0

| 项 | 内容 |
| --- | --- |
| 文档版本 | V1.0 |
| 日期 | 2026-12-30 |
| 作者 | SA：耿宗链 |
| 状态 | 待评审 |
| 上游输入 | [`docs/prd/BmiTracker_PRD_V1.0.md`](../prd/BmiTracker_PRD_V1.0.md)（PRD V1.0，已归档） |

## 变更记录

| 版本 | 日期 | 改动内容 | 改动人 |
| --- | --- | --- | --- |
| V1.0 | 2026-12-30 | 初版：简介 + 概要设计 + 三张结构图 + 需求追踪矩阵 | 耿宗链 |

---

## 第 1 章 简介

### 1.1 编写目的

本文档把需求侧的功能清单（FR-1～FR-12）翻译成可开发、可分工的系统结构：明确分几层、切几个模块、每个模块归谁、模块之间靠什么接口通信。目标是让三个人能**并行写代码而不互相阻塞**，并让评审人能在不读代码的前提下判断设计是否覆盖了全部 P0 需求。

### 1.2 范围

本文档覆盖 BmiTracker V1.0 的概要设计，包括分层结构、模块划分与职责、接口契约、关键流程、技术决策与风险。

不包含：详细设计（类内部实现、SQL 语句逐条说明）、界面视觉稿、测试用例设计（见 `docs/test/`）。

### 1.3 术语表

| 术语 | 含义 |
| --- | --- |
| BMI | Body Mass Index，体重指数 = 体重(kg) / 身高(m)² |
| 体质分级 | 按中国成人标准（WS/T 428-2013）划分：偏瘦 / 正常 / 超重 / 肥胖 |
| 最小二乘回归 | 用一条直线拟合历史体重，用于外推未来趋势 |
| R² | 决定系数，衡量拟合优度，取值 0–1，越小说明波动越大、预测越不可信 |
| DAO | Data Access Object，数据访问对象，本项目指 `MeasurementRepository` |
| 契约冻结 | 头文件签名定稿，改动必须通知所有调用方 |

### 1.4 参考资料

| 文档 | 版本 | 说明 |
| --- | --- | --- |
| 《BMI体质评估与趋势预测系统-项目说明书》 | v1.x | 需求 FR/NFR、接口契约 §9、验收 §10 |
| 《BMI体质评估与趋势预测系统-项目分工》 | v2.x | 进度看板、文件归属、协作流程 |
| `AGENTS.md` | — | 多智能体角色与文档流转总纲 |

---

## 第 2 章 概要设计

### 2.1 设计目标与约束

**设计目标**

1. 三个人能在同一周内并行开发，接口不出冲突。
2. 数据层与算法层可脱离界面独立测试（无 UI 依赖）。
3. 单机离线可用，不依赖网络与外部服务。

**硬约束**

| 约束 | 内容 | 后果 |
| --- | --- | --- |
| 技术栈 | Qt 6.5+ / C++17 / CMake ≥ 3.20 / MinGW 13.1.0 | 违反则无法编译 |
| 数据库 | SQLite（Qt6 Sql 自带 QSQLITE 驱动） | 换库需重写 DAO |
| 图表 | QPainter 自绘，**禁止** Qt Charts / Qt Graphs | 组员需重装环境 |
| 第三方库 | 一律不引入（spdlog、nlohmann 等都不许） | 破坏可打包性 |
| 运行环境 | Windows 10/11 64 位单机 | — |

### 2.2 系统上下文（第 0 层）

系统边界与外部实体。图源：[`docs/uml/系统上下文图.puml`](../uml/系统上下文图.puml)

| 外部实体 | 交互内容 | 方向 |
| --- | --- | --- |
| 用户（本人） | 录入身高体重日期备注、查看分级与图表、设置目标体重 | 双向 |
| 本地文件系统 | 读写同目录 `bmi_tracker.db` | 系统 → 文件系统（写）；文件系统 → 系统（读） |
| 系统时钟 | 取当天日期，用于"不能录入未来日期"判定与预测起点 | 系统 ← 时钟 |

系统不访问网络，不与其它进程通信，无登录与多用户概念。

### 2.3 系统架构（第 1 层）

图源：[`docs/uml/系统架构图.puml`](../uml/系统架构图.puml)

```text
┌──────────────────────────────────────────────────────────┐
│  UI 层                                                    │
│  MainWindow（三块布局 + 增删改查联动）                      │
│  RecordDialog（录入/编辑 + BMI 实时预览 + 就近报错）         │
│  ChartWidget（QPainter 自绘：历史线 + 预测线 + 目标线）       │
└───────────────────────┬──────────────────────────────────┘
                        │ 函数调用 + 槽
┌───────────────────────▼──────────────────────────────────┐
│  业务计算层（纯函数，无状态，不依赖 UI）                      │
│  BmiCalculator / Validator / TrendPredictor               │
└───────────────────────┬──────────────────────────────────┘
                        │ 结构体入参出参
┌───────────────────────▼──────────────────────────────────┐
│  数据访问层                                               │
│  MeasurementRepository（绑定参数 SQL）→ QSQLITE → SQLite 文件 │
└──────────────────────────────────────────────────────────┘
```

**分层纪律（代码评审会检查）**

1. `src/core/` 与 `src/data/` 不许 include 任何 UI 头文件（`QWidget`、`QDialog`、`QPainter` 等）。
2. `src/ui/` 不许直接写 SQL，所有数据库操作必须经过 `MeasurementRepository`。
3. 计算层与数据层是静态无状态类或纯数据结构，必须能被 `tests/` 独立调用。

### 2.4 模块职责表

| 模块 | 职责（一句话） | 对应 FR | 负责人 | 对外接口 |
| --- | --- | --- | --- | --- |
| 数据访问模块 | 记录与档案的增删改查及持久化 | FR-1、FR-2、FR-3、FR-10 | 韦恩琪（DBA/BE） | `MeasurementRepository`（8 个方法） |
| 计算校验模块 | BMI 计算与分级、录入规则校验、趋势回归预测 | FR-4、FR-5、FR-8、FR-9 | 韦恩琪（BE） | `BmiCalculator` / `Validator` / `TrendPredictor` |
| 图表绘制模块 | 用 QPainter 绘制历史折线、预测虚线、目标线与悬停提示 | FR-7、FR-8、FR-11、FR-12 | 韦恩琪（BE） | `ChartWidget` 三个槽 |
| 界面交互模块 | 主窗口三块布局、录入对话框、增删改查联动与顶部信息卡 | FR-1、FR-2、FR-3、FR-6、FR-9、FR-11 | 郭瑨（FE） | `MainWindow` / `RecordDialog` |
| 构建与发布模块 | CMake 构建、测试程序注册、windeployqt 打包 | NFR-2、NFR-3 | 耿宗链（OP） | `CMakeLists.txt`、`dist/` |

**检查**：12 条 FR 中 11 条被明确承接（FR-8 跨计算与图表两个模块，仍归属韦恩琪）；无需求落空。

### 2.5 接口契约

接口已冻结，改动必须通知所有调用方并在 PR 描述写"接口变更，影响：XXX"。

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
    bool initSchema();                                        // 建表 + 索引，可重复调用
    bool insert(const Measurement& m);                        // date 已存在则失败
    bool update(const Measurement& m);                        // 按 id 更新
    bool remove(int id);                                      // 按 id 删除
    QList<Measurement> allSortedByDate(Qt::SortOrder order = Qt::DescendingOrder);
    std::optional<Measurement> findByDate(const QDate& date);
    std::optional<Profile> profile();
    bool saveProfile(const Profile& p);
};
```

```cpp
// src/core/*.h
class BmiCalculator {
public:
    static double compute(double weightKg, double heightCm);  // heightCm<=0 返回 0.0
    static QString classify(double bmi);                      // 偏瘦/正常/超重/肥胖
};

struct ValidateResult { bool ok = true; QString message; };

class Validator {
public:
    static ValidateResult checkMeasurement(double heightCm, double weightKg,
                                           const QDate& date, bool sameDateExists);
};

struct Fit { double slope = 0.0; double intercept = 0.0; double rSquared = 0.0; };

class TrendPredictor {
public:
    static std::optional<Fit> fit(const QList<Measurement>& records, int maxCount = 8);
    static double predict(const Fit& fit, const QDate& targetDate, const QDate& firstDate);
};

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

| 接口 | 入参 | 出参 | 失败时行为 | 调用约束 |
| --- | --- | --- | --- | --- |
| `initSchema` | 无 | `bool` | 返回 `false` + `qWarning` | 启动时调用一次，可重复调用 |
| `insert` | `Measurement` | `bool` | 日期重复或写失败返回 `false` | 调用前须先 `findByDate` 判重 |
| `update` | `Measurement`（含 id） | `bool` | id 不存在返回 `false` | id 必须先来自查询结果 |
| `remove` | `int id` | `bool` | id 不存在返回 `false` | — |
| `allSortedByDate` | 排序方向 | `QList` | 失败返回空列表 + `qWarning` | 空库返回空列表，不报错 |
| `findByDate` | `QDate` | `optional` | 查不到返回 `nullopt` | — |
| `profile` | 无 | `optional` | 无档案返回 `nullopt` | 首次运行返回 `nullopt` 属正常 |
| `saveProfile` | `Profile` | `bool` | 写失败返回 `false` | 单行覆盖（`INSERT OR REPLACE`） |
| `BmiCalculator::compute` | 体重、身高 | `double` | `heightCm<=0` 返回 `0.0` | 分级必须用**未四舍五入**的返回值 |
| `Validator::checkMeasurement` | 身高、体重、日期、同日是否已存在 | `ValidateResult` | `ok=false` + 中文文案 | 编辑自己记录时 `sameDateExists` 传 `false` |
| `TrendPredictor::fit` | 记录列表、最大条数 | `optional<Fit>` | 记录 < 3 或 x 全相同返回 `nullopt` | 只取最近 `maxCount` 条参与拟合 |
| `TrendPredictor::predict` | Fit、目标日期、首条日期 | `double` | — | `firstDate` 必须与 `fit` 内部用的首条一致 |
| `ChartWidget::setData/setFit/setTargetWeight` | 数据 / 拟合 / 目标 | 无（槽） | 无数据时画空坐标系，不崩 | 任意顺序、任意次数调用，内部只 `update()` |

### 2.6 业务流程

图源：[`docs/uml/业务流程活动图.puml`](../uml/业务流程活动图.puml)

**主流程：新增一条记录**

1. 用户点"新增记录" → 打开 `RecordDialog`，日期默认今天、身高带出档案值。
2. 用户输入体重/身高/日期/备注，控件 `valueChanged` 触发 `BmiCalculator::compute` + `classify`，刷新 BMI 预览。
3. 点"保存" → `MainWindow` 先取 `Validator::checkMeasurement(...)`，再 `repo.findByDate(date)` 判同日重复。
4. 校验失败：对应输入框边框标红 + 正下方显示中文提示，**对话框不关闭**。
5. 校验通过：`repo.insert(m)` → 成功后 `refreshAll()`。
6. `refreshAll()`：`allSortedByDate()` → 排表格 → 更新顶部信息卡 → `chart->setData()` → `chart->setFit(fit())` → `chart->setTargetWeight()`。

**异常流程**

| 异常 | 处理 |
| --- | --- |
| 身高/体重超范围 | `Validator` 拦截，就近提示 |
| 日期晚于今天 | `QDateEdit` 上限 + `Validator` 双保险 |
| 同日重复（新增） | 拒绝保存，提示"该日期已有记录，请修改日期" |
| 同日重复（编辑自己） | 不算重复，正常保存 |
| 写库失败 | `qWarning` 记录 `lastError().text()`，界面提示"保存失败，请稍后重试" |

**启动流程**：`main()` → `MeasurementRepository::initSchema()`（建表+索引，可重复）→ `refreshAll()` → 空库时表格为空、图表画空坐标系、顶部卡片显示占位，不崩溃。

### 2.7 关键技术决策

| 决策 | 选择 | 理由（为什么不用别的） |
| --- | --- | --- |
| 图表方案 | QPainter 自绘 | Qt Charts 是额外模块，三人环境都要重装；自绘代码量可控，答辩能讲清"图表是怎么画的" |
| 数据库 | SQLite 单文件 | 单机单用户无需服务端；Qt6 Sql 自带驱动，零额外依赖；文件随 exe 走，便于演示与打包 |
| 数据访问 | 自己写 DAO，不用 ORM | 表只有 2 张、字段 9 个，ORM 引入复杂度大于收益 |
| 层间通信 | 结构体 + 静态函数，不用信号槽跨层 | Core/Data 保持纯 C++，便于 `tests/` 直接调用 |
| 趋势预测 | 最小二乘一元线性回归 | 数据量小（≤8 条参与拟合），线性足够；R² 可量化"预测是否可信" |
| 校验位置 | 统一收敛到 `Validator` | 界面各处各自校验必然口径不一致；单点收敛才能保证文案与规则统一 |
| 数据库路径 | `QCoreApplication::applicationDirPath()` | 与 exe 同目录，拷走即带走数据，符合单机便携定位 |
| 预测起点 | `fit` 内部记录首条日期，`predict` 复用 | 避免外部传错首日导致预测线整体平移 |

### 2.8 需求追踪矩阵

| FR | 承接模块 | 设计说明 | 覆盖状态 |
| --- | --- | --- | --- |
| FR-1 录入 | 界面交互 + 数据访问 | `RecordDialog` 收集 → `Validator` 校验 → `repo.insert` | 已覆盖 |
| FR-2 编辑删除 | 界面交互 + 数据访问 | `repo.update` / `repo.remove`，id 来自表格选中行 | 已覆盖 |
| FR-3 倒序列表 | 数据访问 + 界面交互 | `allSortedByDate(Descending)`，界面再按日期显式排序 | 已覆盖 |
| FR-4 BMI 计算 | 计算校验 | `BmiCalculator::compute`，保留 1 位小数在显示层处理 | 已覆盖 |
| FR-5 体质分级 | 计算校验 | `BmiCalculator::classify`，用未四舍五入的原始值判定 | 已覆盖 |
| FR-6 当前状态展示 | 界面交互 | 顶部信息卡：身高 / BMI / 分级胶囊 / 较上次变化 | 已覆盖 |
| FR-7 折线趋势图 | 图表绘制 | `ChartWidget::paintEvent` 手绘坐标轴、网格、折线与数据点 | 已覆盖 |
| FR-8 回归预测 | 计算校验 + 图表绘制 | `fit` 取最近 8 条算斜率截距 R²；图表画未来 7/14/21/28 天虚线 | 已覆盖 |
| FR-9 数据校验 | 计算校验 + 界面交互 | `Validator` 出规则，界面负责就近提示与红框 | 已覆盖 |
| FR-10 持久化 | 数据访问 | SQLite 单文件 + 绑定参数 SQL，启动即建表 | 已覆盖 |
| FR-11 目标体重 | 界面交互 + 图表绘制 | `saveProfile` 写 `target_weight_kg`，图表画水平点划线 | 已覆盖（P1） |
| FR-12 悬停提示 | 图表绘制 | `mouseMoveEvent` 命中半径 ≥8 px，`QToolTip` 显示该日数据 | 已覆盖（P1） |
| NFR-1 性能 | 全部 | 单表查询 + 内存排序，1000 条在 200 ms 内 | 待 QA 实测 |
| NFR-2 兼容性 | 构建发布 | CMake 锁定 C++17，`find_package(Qt6 6.5)` 兼容小版本差异 | 已覆盖 |
| NFR-3 可移植性 | 构建发布 | `windeployqt` 生成自包含目录，已实测换路径可启动 | 已覆盖 |
| NFR-4 可维护性 | 全部 | 三层分离，Core/Data 无 UI 依赖，可被 `tests/` 直接调用 | 已覆盖 |
| NFR-5 易用性 | 界面交互 | 三次点击完成录入；错误提示就近显示不弹窗 | 已覆盖 |

---

## 第 3 章 待决议题

| 编号 | 议题 | 责任人 | 截止 | 状态 |
| --- | --- | --- | --- | --- |
| Q-01 | X 轴日期标签在密集区间仍可能重叠（已用"间距不足即跳过"缓解，但未彻底解决） | 韦恩琪 | 2026-12-31 | 待修 |
| Q-02 | 1000 条记录刷新耗时未实测（NFR-1） | 韦恩琪 | 2026-12-31 | 待测 |
| Q-03 | 跨年数据的日期标签格式（`MM-dd` → `yy-MM-dd`）判断条件按跨度算，短跨度跨年场景未覆盖 | 韦恩琪 | 2026-12-31 | 待修 |

---

## 第 4 章 交接说明（交给 DBA / BE / FE）

- **模块与文件归属**：见 §2.4 与《项目分工》§1.1，一个文件只有一个负责人。
- **开发顺序**：数据访问（韦恩琪）与计算校验（韦恩琪）→ 图表绘制（韦恩琪）→ 界面交互（郭瑨）。郭瑨在接口冻结后即可用假数据搭静态骨架，不必等实现完成。
- **接口使用注意**：`profile()` 首次运行返回 `nullopt` 属正常，界面要能处理；`fit()` 记录不足返回 `nullopt`，图表必须画"数据不足，无法预测"而不是崩。
- **已知风险**：
  1. 图表刻度与日期标签在极端数据下仍可能出现重叠（见 Q-01、Q-03），需 QA 专门覆盖。
  2. 界面与图表分属两人，`setData/setFit/setTargetWeight` 的调用顺序一旦写错会出现"图表不刷新"，需在联调时优先验证。
  3. 打包后若缺 `sqldrivers/qsqlite.dll`，程序能启动但存不了数据，属最隐蔽的打包故障。
