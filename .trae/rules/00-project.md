# 项目上下文（Trae 自动加载）

本仓库是 **BMI 体质评估与趋势预测系统**，软件实习小组项目。

## 技术栈（硬口径，不许换）

| 项 | 值 |
| --- | --- |
| Qt | 6.5 及以上（基线 6.8.3，MinGW 64-bit） |
| 编译器 | MinGW 13.1.0 64-bit（禁止 MSVC） |
| 标准 | C++17，由 `CMakeLists.txt` 写死 |
| 构建 | CMake ≥ 3.20，`cmake -B build -G "MinGW Makefiles"` |
| 数据库 | SQLite（Qt6 Sql 模块自带 QSQLITE 驱动） |
| 图表 | QPainter 自绘，禁止引入 Qt Charts / Qt Graphs |
| 第三方库 | 禁止新增任何库 |

## 八个角色与承担人

| 编号 | 角色 | 承担人 | 职责 |
| --- | --- | --- | --- |
| RA | 需求分析师 | 耿宗链 | 需求条目与验收标准 |
| PM | 产品经理 | 耿宗链 | 范围与优先级 |
| SA | 系统分析师 | 耿宗链 | 分层、模块划分、接口契约 |
| DBA | 数据库管理员 | 韦恩琪 | 表结构、索引、SQL 评审 |
| BE | 后端工程师 | 韦恩琪 | 算法、数据访问、图表绘制 |
| FE | 前端工程师 | 郭瑨 | 主窗口、录入对话框、交互 |
| QA | 测试工程师 | 郭瑨 / 韦恩琪 | 验收判定、缺陷清单 |
| OP | 运维工程师 | 耿宗链 | 构建、打包、发布 |

角色提示词在 `agents/roles/`，映射在 `agents/registry.yaml`。
**一个人可以担多个角色，但同一时刻只有一个角色说话**：写代码时是 FE/BE，评审时切 QA。

## 文件归属（一个文件只有一个人改）

| 路径 | 负责人 |
| --- | --- |
| `CMakeLists.txt`、`src/main.cpp`、`README.md`、`AGENTS.md`、`agents/`、`.trae/` | 耿宗链 |
| `src/data/*` | 耿宗链（头文件）/ 韦恩琪（实现） |
| `src/core/*`、`src/ui/ChartWidget.*`、`tests/*` | 韦恩琪 |
| `src/ui/MainWindow.*`、`src/ui/RecordDialog.*` | 郭瑨 |

## 分层纪律

- `src/core/`、`src/data/` 不许 include 任何 UI 头文件。
- `src/ui/` 不许直接写 SQL，所有数据库操作走 `MeasurementRepository`。
- 计算层与数据层是静态无状态类，可被 `tests/` 独立调用。

## 详细规则

协作总纲见 `AGENTS.md`，角色提示词见 `agents/roles/`，导入步骤见 `agents/README.md`。
