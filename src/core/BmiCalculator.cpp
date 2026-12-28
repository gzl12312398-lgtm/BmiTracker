#include "BmiCalculator.h"

// M1 阶段只占位，保证工程与 tests 能链接；算法实现见 M2（说明书 §6.1）。
double BmiCalculator::compute(double weightKg, double heightCm)
{
    Q_UNUSED(weightKg);
    Q_UNUSED(heightCm);
    return 0.0;
}

QString BmiCalculator::classify(double bmi)
{
    Q_UNUSED(bmi);
    return {};
}
