#include "ui/MainWindow.h"

#include <QLabel>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("BMI 体质评估与趋势预测系统"));
    resize(900, 600);

    auto* tip = new QLabel(QStringLiteral("M1 工程骨架：三块区域布局将在 M2 / M3 由郭瑨实现"), this);
    tip->setAlignment(Qt::AlignCenter);
    setCentralWidget(tip);
}
