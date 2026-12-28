#pragma once

#include <QDate>
#include <QList>
#include <optional>

#include "../data/Measurement.h"

// 最小二乘拟合结果：y = slope * x + intercept
// x 为某条记录距参与拟合的第一条记录的天数，y 为体重 kg
struct Fit {
    double slope = 0.0;
    double intercept = 0.0;
    double rSquared = 0.0;
};

// 体重趋势线性回归与短期外推
// 接口已冻结（说明书 §9.2），实现见 M2。
class TrendPredictor {
public:
    // 只取最近 maxCount 条（默认 8）参与拟合；
    // 记录数 < 3 或所有 x 相同（分母为 0）时返回 std::nullopt
    static std::optional<Fit> fit(const QList<Measurement>& records, int maxCount = 8);

    // 按距 firstDate 的天数外推某天的体重；
    // firstDate 必须与 fit 内部使用的第一天一致，否则预测点会整体平移
    static double predict(const Fit& fit, const QDate& targetDate, const QDate& firstDate);
};
