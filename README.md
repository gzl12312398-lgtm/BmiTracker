# BmiTracker

BMI 体质评估与趋势预测系统 —— 单机 Windows 桌面体重与体质管理工具（Qt 6 / C++17 / CMake / SQLite）。

录入身高与不同日期的体重，自动计算 BMI 并按中国成人标准分级，用自绘折线图展示历史趋势，再用线性回归预测未来 1–4 周的体重。

## 文档

- [项目说明书](BMI体质评估与趋势预测系统-项目说明书.md) —— 需求、模块接口契约、测试与验收标准
- [项目分工](BMI体质评估与趋势预测系统-项目分工.md) —— 进度看板、文件归属、Git 协作流程
- [AGENTS.md](AGENTS.md) —— 多智能体协作总纲（8 个角色、文档流转铁律）
- [agents/README.md](agents/README.md) —— 队友导入步骤（拉代码 → 重启 Trae → 认领角色）
- [docs/README.md](docs/README.md) —— 文档交付物目录规范

## 协作规则（多智能体角色分工）

本项目按 **RA / PM / SA / DBA / BE / FE / QA / OP** 八个角色组织，规则与人写的代码一起进版本库：

```text
AGENTS.md                总纲：角色表、文档流转铁律、命名规范
.trae/rules/             Trae 项目规则，克隆后自动加载
agents/registry.yaml     角色 ↔ 交付物 ↔ 目录 的机器可读映射
agents/roles/            8 个角色的提示词（可直接粘贴给智能体）
agents/workflows/        每个阶段的流转说明，含 PM→SA 交接提示词
agents/templates/        PRD / HLD / 交接单 / 周报 模板
docs/                    交付物落盘处（prd / sdd / uml / test / ops）
```

校验规则一致性：

```powershell
python scripts/check_agents.py     # 42 项检查，退出码 0 即通过
```

## 环境（硬口径，见说明书 §3.2）

| 项 | 要求 |
| --- | --- |
| Qt | 6.5 及以上（基线 6.8.3，`D:\Qt\6.8.3\mingw_64`） |
| 编译器 | MinGW 13.1.0 64-bit（`D:\Qt\Tools\mingw1310_64\bin`） |
| CMake | ≥ 3.20 |
| 标准 | C++17（已由 `CMakeLists.txt` 写死） |

## 编译与运行

在 PowerShell 里执行（把 MinGW 与 Qt 的 bin 目录临时加进 PATH，只对当前窗口生效）：

```powershell
$env:Path = "D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.8.3\mingw_64\bin;$env:Path"
cd d:\00zuoye\SoftwareIntern\BmiTracker

cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=D:/Qt/6.8.3/mingw_64
cmake --build build -j 8
```

产物：

- `build/BmiTracker.exe` —— 主程序，双击弹出主窗口。
- `build/db_smoke.exe` —— M1 的 SQLite 连通验证，控制台运行。

运行主程序：

```powershell
.\build\BmiTracker.exe
```

运行 SQLite 连通验证（成功时打印 1 行记录并返回退出码 0）：

```powershell
.\build\db_smoke.exe
echo "exit=$LASTEXITCODE"
```

> 直接双击 exe 若提示缺少 Qt 的 DLL，是因为 Qt 的 bin 目录不在 PATH 里。开发阶段请按上面的方式在终端启动；M4 会用 `windeployqt` 生成自包含的 `dist/` 目录。

## 目录结构

```
BmiTracker/
├── CMakeLists.txt        耿宗链    构建脚本（其他人加源文件前先说一声）
├── src/
│   ├── main.cpp          耿宗链    程序入口
│   ├── ui/               郭瑨      MainWindow / RecordDialog
│   │                     韦恩琪    ChartWidget
│   ├── core/             韦恩琪    BmiCalculator / Validator / TrendPredictor
│   └── data/             耿宗链    Measurement / MeasurementRepository
├── tests/
│   ├── db_smoke.cpp      耿宗链    M1：SQLite 连通
│   ├── db_crud.cpp       耿宗链    M2：增删改查全链路
│   └── test_core.cpp     韦恩琪    M2：9 条算法用例
└── assets/               郭瑨      演示数据脚本
```

`src/` 下的 `.cpp` 会被 `CMakeLists.txt` 自动收集，新增文件后重新执行一次 `cmake -B build ...` 即可。

## 编辑器报"无法打开源文件 QLabel"怎么办

编译能过、只是编辑器画红线，说明 CMake 的编译参数里有 Qt 头文件路径，而 IntelliSense 没读到。处理步骤：

1. 确认已执行过 `cmake -B build ...`，且生成了 `build/compile_commands.json`。
2. 仓库里已带 `.vscode/c_cpp_properties.json`，其中 `compileCommands` 指向该文件、`compilerPath` 指向 MinGW 的 `g++.exe`。若你的 Qt 装在别的盘，改这两处路径。
3. Trae 里按 `Ctrl+Shift+P` → `C/C++: Reset IntelliSense Database`，再重新打开源文件。

## 打包成可分发目录（M4，D8–D9）

答辩机器不装 Qt 也能跑。在组长机器上执行一次（`dist/` 已在 `.gitignore` 里，不进仓库）：

```powershell
$env:Path = "D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.8.3\mingw_64\bin;$env:Path"
cd d:\00zuoye\SoftwareIntern\BmiTracker

cmake --build build -j 8                       # 确保 Release 产物是最新的
$dist = "d:\00zuoye\SoftwareIntern\BmiTracker\dist\BmiTracker"
New-Item -ItemType Directory -Force -Path $dist | Out-Null
Copy-Item "build\BmiTracker.exe" "$dist\BmiTracker.exe" -Force

& "D:\Qt\6.8.3\mingw_64\bin\windeployqt.exe" --release --no-translations "$dist\BmiTracker.exe"

# 只保留 SQLite 驱动，删掉用不到的三个（体积更小，也避免误以为支持 PostgreSQL）
Remove-Item "$dist\sqldrivers\qsqlmimer.dll", "$dist\sqldrivers\qsqlodbc.dll", `
            "$dist\sqldrivers\qsqlpsql.dll" -Force
```

产物：26 个文件、约 38 MB，根目录有 `BmiTracker.exe`、`Qt6Core/Gui/Widgets/Sql/Network/Svg.dll`、`libgcc_s_seh-1.dll`、`libstdc++-6.dll`、`libwinpthread-1.dll`、`D3Dcompiler_47.dll`，子目录 `platforms/qwindows.dll`、`sqldrivers/qsqlite.dll` 等。

**已实测（2026-12-28，M4 预研）**

- 把 `PATH` 缩到只剩 `C:\Windows\system32` 后启动 `dist\BmiTracker.exe`：正常弹出标题为"BMI 体质评估与趋势预测系统"的窗口，说明 Qt 依赖全部来自目录内。
- 把整个目录拷到 `C:\Users\<你>\AppData\Local\Temp\bmi_demo_pkg`（无 Qt 环境的路径）再启动：同样正常。
- 把 `db_crud.exe` 临时拷进该目录运行：23 项 0 失败、`recheck` 3 项通过，证明打包后的 `qsqlite.dll` 驱动可用、数据库文件确实落在 exe 同目录。

**注意**

- `bmi_tracker.db` 只有在第一次调用 DAO 后才会生成；M1/M2 的空壳主窗口还不碰数据库，所以此刻双击 exe 看不到 `.db` 文件属正常。等郭瑨的 `MainWindow` 接上 `initSchema()` 后，打包目录里才会出现数据库文件。
- 每次改动源码后重跑上面整段即可，`windeployqt` 是增量覆盖。
- 答辩用的 exe 一律取 `dist\BmiTracker\` 里的，不要用 `build\` 里的开发产物。

## 当前状态

M2（数据层与计算层）进行中：数据层接口已冻结、DAO 8 个方法全部实现并通过 `db_crud` 全链路验证（含重启持久化）、三套算法与 9 条用例、`ChartWidget` 绘制均已在 main。剩下的界面由郭瑨交付，主窗口一接上 DAO 就能跑通"录入 → 表格 + 图表"。

数据层与算法层的独立验证程序（均在开发机上直接运行，退出码 0 即通过）：

```powershell
.\build\db_crud.exe            # 建表 → 插 5 条 → 查 → 改 → 删，23 项检查
.\build\db_crud.exe recheck    # 关掉重启后再读一次，验证数据仍在
.\build\test_core.exe          # 算法 9 条用例
.\build\db_smoke.exe           # M1 的 SQLite 连通验证
```
