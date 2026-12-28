#pragma once

#include <QWidget>
#include <optional>

#include "../core/TrendPredictor.h"
#include "../data/Measurement.h"

// 自绘体重折线图（QPainter）：历史实线 + 预测虚线 + 目标体重点划线 + 悬停提示
// 接口已冻结（说明书 §9.3），绘制实现见 M3；郭瑨据此在 M2 预留占位控件 chartPlaceholder。
// 约定：三个槽可在任意顺序、任意次数调用，内部只记录数据并 update()，不主动读数据库；
//       没有数据时画空坐标系，不崩溃。
class ChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);

public slots:
    // 历史记录（按日期升序），为空时画空坐标系
    void setData(const QList<Measurement>& records);
    // 回归结果；std::nullopt 表示数据不足，图内提示"数据不足，无法预测"
    void setFit(const std::optional<Fit>& fit);
    // 目标体重；std::nullopt 表示未设置，不画目标线
    void setTargetWeight(const std::optional<double>& kg);
};
