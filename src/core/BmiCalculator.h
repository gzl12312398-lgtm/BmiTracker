#pragma once

#include <QString>

// BMI 计算与体质分级（中国成人标准 WS/T 428-2013）
// 接口已冻结（说明书 §9.2），实现见 M2；本类全部静态无状态，可直接在 tests/ 中调用。
class BmiCalculator {
public:
    // BMI = 体重(kg) / 身高(m)^2；heightCm <= 0 时返回 0.0，不抛异常
    static double compute(double weightKg, double heightCm);

    // 返回"偏瘦 / 正常 / 超重 / 肥胖"
    // 注意：用未四舍五入的原始 BMI 判定，只在显示时保留 1 位小数（说明书 §6.1 注）
    static QString classify(double bmi);
};
