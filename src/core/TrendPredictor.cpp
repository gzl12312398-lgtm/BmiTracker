#include "TrendPredictor.h"

// M1 阶段只占位，保证工程与 tests 能链接；回归实现见 M2（说明书 §6.2）。
std::optional<Fit> TrendPredictor::fit(const QList<Measurement>& records, int maxCount)
{
    Q_UNUSED(records);
    Q_UNUSED(maxCount);
    return std::nullopt;
}

double TrendPredictor::predict(const Fit& fit, const QDate& targetDate, const QDate& firstDate)
{
    Q_UNUSED(fit);
    Q_UNUSED(targetDate);
    Q_UNUSED(firstDate);
    return 0.0;
}
