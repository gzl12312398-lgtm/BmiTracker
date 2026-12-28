# BmiTracker 构建脚本
# 负责人：耿宗链。其他人要往工程里加源文件，先在群里说一声（分工 §2.6）。
# 口径见说明书 §3.2：CMake ≥ 3.20 / C++17 / MinGW 13.1.0 64-bit / Qt 6.5 及以上
cmake_minimum_required(VERSION 3.20)

project(BmiTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
# 导出编译数据库，供 Trae / VS Code 的 IntelliSense 读取（见 README）
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)

# 主程序：src/ 下的 .cpp 自动纳入，队友新增文件后重启一次 CMake 即可，无需改本文件
file(GLOB_RECURSE BMI_APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_executable(BmiTracker WIN32 ${BMI_APP_SOURCES})
target_include_directories(BmiTracker PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(BmiTracker PRIVATE Qt6::Core Qt6::Widgets Qt6::Sql)

# M1：SQLite 连通验证（耿宗链）
add_executable(db_smoke tests/db_smoke.cpp)
target_include_directories(db_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(db_smoke PRIVATE Qt6::Core Qt6::Sql)

# M2：数据层全链路验证（耿宗链）；测试程序直接带上 DAO 实现参与编译
add_executable(db_crud tests/db_crud.cpp src/data/MeasurementRepository.cpp)
target_include_directories(db_crud PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(db_crud PRIVATE Qt6::Core Qt6::Sql)

# M2：算法 9 条用例（韦恩琪）；测试程序直接带上算法实现参与编译
add_executable(test_core tests/test_core.cpp
    src/core/BmiCalculator.cpp
    src/core/TrendPredictor.cpp
    src/core/Validator.cpp)
target_link_libraries(test_core PRIVATE Qt6::Core)
