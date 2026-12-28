#pragma once

#include <QMainWindow>

// M1 空壳窗口：只负责证明"Qt → CMake → MinGW → 可执行文件"这条链路通。
// M2 起本文件由郭瑨接管，改为顶部信息卡 / 图表区 / 历史表格三块布局（说明书 §7.1）。
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
};
