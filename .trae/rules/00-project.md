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

## 目录归属（一个文件只有一个负责人）

| 路径 | 负责人 |
| --- | --- |
| `CMakeLists.txt`、`src/main.cpp`、`README.md`、`AGENTS.md` | 耿宗链 |
| `src/data/*` | 耿宗链 |
| `src/core/*`、`src/ui/ChartWidget.*` | 韦恩琪 |
| `src/ui/MainWindow.*`、`src/ui/RecordDialog.*` | 郭瑨 |
| `tests/*` | 韦恩琪 |
| `agents/*`、`.trae/rules/*`、`docs/*` | 耿宗链（改动走 PR） |

## 分层纪律

- `src/core/`、`src/data/` 不许 include 任何 UI 头文件。
- `src/ui/` 不许直接写 SQL，所有数据库操作走 `MeasurementRepository`。
- 计算层与数据层是静态无状态类，可被 `tests/` 独立调用。

## 三个人

| 人 | 角色 | 缩写 |
| --- | --- | --- |
| 耿宗链（组长） | 指挥官 / RA / PM / SA / OP | `gzl` |
| 郭瑨 | FE / QA | `gj` |
| 韦恩琪 | BE / DBA / QA | `weq` |

## 详细规则

协作总纲见 `AGENTS.md`，角色提示词见 `agents/roles/`，文档流转见 `agents/workflows/`。
