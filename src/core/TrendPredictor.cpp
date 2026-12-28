#include "TrendPredictor.h"

#include <QtGlobal>
#include <algorithm>

namespace {

// DAO 的 allSortedByDate() 默认按日期倒序返回，这里统一按日期升序，
// 再取末尾"最近 maxCount 条"，保证入参顺序不影响拟合结果
QList<Measurement> sortedByDateAscending(const QList<Measurement>& records)
{
    QList<Measurement> sorted = records;
    std::sort(sorted.begin(), sorted.end(), [](const Measurement& a, const Measurement& b) {
        return a.date < b.date;
    });
    return sorted;
}

} // namespace

// 最小二乘法（说明书 §6.2）：x = 距首条记录的天数，y = 体重
std::optional<Fit> TrendPredictor::fit(const QList<Measurement>& records, int maxCount)
{
    if (records.size() < 3)
        return std::nullopt;

    const QList<Measurement> sorted = sortedByDateAscending(records);
    const int count = qMin(maxCount, static_cast<int>(sorted.size()));
    if (count < 3)
        return std::nullopt;

    const QList<Measurement> recent = sorted.mid(sorted.size() - count);
    const QDate firstDate = recent.first().date;

    double sumX = 0.0;
    double sumY = 0.0;
    double sumXY = 0.0;
    double sumXX = 0.0;
    for (const Measurement& m : recent) {
        const double x = static_cast<double>(firstDate.daysTo(m.date));
        sumX += x;
        sumY += m.weightKg;
        sumXY += x * m.weightKg;
        sumXX += x * x;
    }

    const double denominator = count * sumXX - sumX * sumX;
    if (qFuzzyIsNull(denominator)) // 所有 x 相同（日期重复）→ 分母为 0，无法拟合
        return std::nullopt;

    Fit fit;
    fit.slope = (count * sumXY - sumX * sumY) / denominator;
    fit.intercept = (sumY - fit.slope * sumX) / count;

    // R² = 1 - SSres/SStot；体重完全相同时 SStot 为 0，约定记为 1.0
    const double meanY = sumY / count;
    double ssRes = 0.0;
    double ssTot = 0.0;
    for (const Measurement& m : recent) {
        const double x = static_cast<double>(firstDate.daysTo(m.date));
        const double fitted = fit.slope * x + fit.intercept;
        ssRes += (m.weightKg - fitted) * (m.weightKg - fitted);
        ssTot += (m.weightKg - meanY) * (m.weightKg - meanY);
    }
    fit.rSquared = qFuzzyIsNull(ssTot) ? 1.0 : 1.0 - ssRes / ssTot;

    return fit;
}

double TrendPredictor::predict(const Fit& fit, const QDate& targetDate, const QDate& firstDate)
{
    const double x = static_cast<double>(firstDate.daysTo(targetDate));
    return fit.slope * x + fit.intercept;
}
