#include "BmiCalculator.h"

// 说明书 §6.1：BMI = 体重(kg) / 身高(m)^2，身高非正时返回 0.0，不抛异常
double BmiCalculator::compute(double weightKg, double heightCm)
{
    if (heightCm <= 0.0)
        return 0.0;

    const double heightM = heightCm / 100.0;
    return weightKg / (heightM * heightM);
}

// 中国成人标准 WS/T 428-2013，判定一律使用未四舍五入的原始 BMI（§6.1 注）
QString BmiCalculator::classify(double bmi)
{
    if (bmi < 18.5)
        return QStringLiteral("偏瘦");
    if (bmi < 24.0)
        return QStringLiteral("正常");
    if (bmi < 28.0)
        return QStringLiteral("超重");
    return QStringLiteral("肥胖");
}
