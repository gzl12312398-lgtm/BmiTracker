// tests/test_core.cpp —— 说明书 §10.1 的 9 条算法用例（M2 补齐实现后应全部 PASS）
// 说明：M1 阶段算法实现还是 return {} 占位，所以此刻 9 条全 FAIL 属正常现象，
//       每补齐一个算法，对应用例转 PASS。不依赖 Qt Test 框架，直接输出 PASS/FAIL。
// 退出码：0 = 全部通过，1 = 有失败。

#include <QDate>
#include <QString>
#include <cmath>
#include <cstdio>

#include "../src/core/BmiCalculator.h"
#include "../src/core/TrendPredictor.h"
#include "../src/core/Validator.h"

namespace {

int g_total = 0;
int g_failed = 0;

void expect(bool ok, const char* name, const QString& detail)
{
    ++g_total;
    if (ok) {
        std::printf("PASS  %s\n", name);
        return;
    }
    std::printf("FAIL  %s  ->  %s\n", name, detail.toUtf8().constData());
    ++g_failed;
}

bool nearly(double actual, double expected, double tolerance = 0.05)
{
    return std::fabs(actual - expected) <= tolerance;
}

// 造一条记录：只填算法用得到的字段
Measurement makeRecord(const QDate& date, double weightKg, double heightCm = 170.0)
{
    Measurement m;
    m.date = date;
    m.weightKg = weightKg;
    m.heightCm = heightCm;
    return m;
}

// 1. BMI 正常：170 cm / 65 kg → 22.5，正常
void checkBmiNormal()
{
    const double bmi = BmiCalculator::compute(65.0, 170.0);
    const QString level = BmiCalculator::classify(bmi);
    expect(nearly(bmi, 22.5) && level == QStringLiteral("正常"),
           "1. BMI 正常（170/65 → 22.5 正常）",
           QStringLiteral("实际 BMI=%1 分级=%2").arg(bmi, 0, 'f', 2).arg(level));
}

// 2. BMI 偏瘦：170 cm / 50 kg → 17.3，偏瘦
void checkBmiUnderweight()
{
    const double bmi = BmiCalculator::compute(50.0, 170.0);
    const QString level = BmiCalculator::classify(bmi);
    expect(nearly(bmi, 17.3) && level == QStringLiteral("偏瘦"),
           "2. BMI 偏瘦（170/50 → 17.3 偏瘦）",
           QStringLiteral("实际 BMI=%1 分级=%2").arg(bmi, 0, 'f', 2).arg(level));
}

// 3. BMI 肥胖：170 cm / 85 kg → 29.4，肥胖
void checkBmiObese()
{
    const double bmi = BmiCalculator::compute(85.0, 170.0);
    const QString level = BmiCalculator::classify(bmi);
    expect(nearly(bmi, 29.4) && level == QStringLiteral("肥胖"),
           "3. BMI 肥胖（170/85 → 29.4 肥胖）",
           QStringLiteral("实际 BMI=%1 分级=%2").arg(bmi, 0, 'f', 2).arg(level));
}

// 4. 边界值 23.9：原始 23.875 → 正常（显示 23.9，判定用原始值）
void checkBoundary239()
{
    const double bmi = BmiCalculator::compute(69.0, 170.0);
    const QString level = BmiCalculator::classify(bmi);
    expect(nearly(bmi, 23.875, 0.01) && level == QStringLiteral("正常"),
           "4. 边界值 23.9（170/69.0 → 原始 23.875 正常）",
           QStringLiteral("实际 BMI=%1 分级=%2").arg(bmi, 0, 'f', 3).arg(level));
}

// 5. 边界值 24.0：原始 24.014 → 超重（显示 24.0，判定用原始值）
void checkBoundary240()
{
    const double bmi = BmiCalculator::compute(69.4, 170.0);
    const QString level = BmiCalculator::classify(bmi);
    expect(nearly(bmi, 24.014, 0.01) && level == QStringLiteral("超重"),
           "5. 边界值 24.0（170/69.4 → 原始 24.014 超重）",
           QStringLiteral("实际 BMI=%1 分级=%2").arg(bmi, 0, 'f', 3).arg(level));
}

// 6. 校验：身高过矮（40 cm）→ 拒绝，提示"身高需在 50–250 cm 之间"
void checkValidatorHeightTooLow()
{
    const ValidateResult r = Validator::checkMeasurement(40.0, 65.0, QDate::currentDate(), false);
    expect(!r.ok && r.message == QStringLiteral("身高需在 50–250 cm 之间"),
           "6. 校验：身高过矮（40 cm 被拒绝）",
           QStringLiteral("实际 ok=%1 message=%2").arg(r.ok).arg(r.message));
}

// 7. 校验：未来日期（明天）→ 拒绝，提示"不能录入未来日期"
void checkValidatorFutureDate()
{
    const QDate tomorrow = QDate::currentDate().addDays(1);
    const ValidateResult r = Validator::checkMeasurement(170.0, 65.0, tomorrow, false);
    expect(!r.ok && r.message == QStringLiteral("不能录入未来日期"),
           "7. 校验：未来日期（明天被拒绝）",
           QStringLiteral("实际 ok=%1 message=%2").arg(r.ok).arg(r.message));
}

// 8. 回归：连续 7 天，体重 60→66（每天 +1）→ 斜率 1.0，R² 1.0
void checkFitLinearData()
{
    const QDate firstDay(2026, 12, 1);
    QList<Measurement> records;
    for (int i = 0; i < 7; ++i)
        records.append(makeRecord(firstDay.addDays(i), 60.0 + i));

    const std::optional<Fit> fit = TrendPredictor::fit(records);
    const bool ok = fit.has_value()
                    && nearly(fit->slope, 1.0, 0.01)
                    && nearly(fit->rSquared, 1.0, 0.01);
    expect(ok,
           "8. 回归：线性数据（连续 7 天 60→66，斜率 1.0，R² 1.0）",
           fit.has_value()
               ? QStringLiteral("实际 slope=%1 rSquared=%2")
                     .arg(fit->slope, 0, 'f', 4).arg(fit->rSquared, 0, 'f', 4)
               : QStringLiteral("实际 fit() 返回 std::nullopt"));
}

// 9. 回归：数据不足（仅 2 条）→ 返回 std::nullopt
void checkFitInsufficientData()
{
    const QDate firstDay(2026, 12, 1);
    QList<Measurement> records;
    records.append(makeRecord(firstDay, 70.0));
    records.append(makeRecord(firstDay.addDays(1), 70.5));

    const std::optional<Fit> fit = TrendPredictor::fit(records);
    expect(!fit.has_value(),
           "9. 回归：数据不足（仅 2 条返回 std::nullopt）",
           QStringLiteral("实际 fit() 返回了拟合结果 slope=%1").arg(fit ? fit->slope : 0.0));
}

} // namespace

int main()
{
    checkBmiNormal();
    checkBmiUnderweight();
    checkBmiObese();
    checkBoundary239();
    checkBoundary240();
    checkValidatorHeightTooLow();
    checkValidatorFutureDate();
    checkFitLinearData();
    checkFitInsufficientData();

    std::printf("\n合计 %d 条，PASS %d 条，FAIL %d 条\n",
                g_total, g_total - g_failed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
