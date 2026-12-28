# BmiTracker

BMI 体质评估与趋势预测系统 —— 单机 Windows 桌面体重与体质管理工具（Qt 6 / C++17 / CMake / SQLite）。

录入身高与不同日期的体重，自动计算 BMI 并按中国成人标准分级，用自绘折线图展示历史趋势，再用线性回归预测未来 1–4 周的体重。

## 文档

- [项目说明书](BMI体质评估与趋势预测系统-项目说明书.md) —— 需求、模块接口契约、测试与验收标准
- [项目分工](BMI体质评估与趋势预测系统-项目分工.md) —— 进度看板、文件归属、Git 协作流程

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

## 当前状态

M2（数据层与计算层）进行中：空窗口可编译运行、数据层接口已冻结、DAO 8 个方法全部实现并通过 `db_crud` 全链路验证（含重启持久化）、三套算法与 9 条用例已由韦恩琪合入 main。郭瑨的 UI 静态骨架待开工。

数据层与算法层的独立验证程序（均在开发机上直接运行，退出码 0 即通过）：

```powershell
.\build\db_crud.exe            # 建表 → 插 5 条 → 查 → 改 → 删，23 项检查
.\build\db_crud.exe recheck    # 关掉重启后再读一次，验证数据仍在
.\build\test_core.exe          # 算法 9 条用例
.\build\db_smoke.exe           # M1 的 SQLite 连通验证
```
