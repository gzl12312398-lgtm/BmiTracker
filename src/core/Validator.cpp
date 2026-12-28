#include "Validator.h"

// M1 阶段只占位，保证工程与 tests 能链接；校验规则实现见 M2（说明书 §6.3）。
ValidateResult Validator::checkMeasurement(double heightCm, double weightKg,
                                           const QDate& date,
                                           bool sameDateExists)
{
    Q_UNUSED(heightCm);
    Q_UNUSED(weightKg);
    Q_UNUSED(date);
    Q_UNUSED(sameDateExists);
    return {};
}
