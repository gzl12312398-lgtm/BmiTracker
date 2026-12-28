#include "ChartWidget.h"

// M1 阶段只占位：保证工程能链接，且郭瑨可先在 M2 用它试接信号槽。
// 绘制实现（paintEvent 等）见 M3（说明书 §7.3）。
ChartWidget::ChartWidget(QWidget* parent)
    : QWidget(parent)
{
}

void ChartWidget::setData(const QList<Measurement>& records)
{
    Q_UNUSED(records);
    update();
}

void ChartWidget::setFit(const std::optional<Fit>& fit)
{
    Q_UNUSED(fit);
    update();
}

void ChartWidget::setTargetWeight(const std::optional<double>& kg)
{
    Q_UNUSED(kg);
    update();
}
