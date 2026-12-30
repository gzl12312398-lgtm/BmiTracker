#include "Validator.h"

// 校验顺序：空值 → 身高 → 体重 → 日期 → 同日重复，提示文案照抄说明书 §6.3
ValidateResult Validator::checkMeasurement(double heightCm, double weightKg,
                                           const QDate& date,
                                           bool sameDateExists)
{
    // 必填项为空：日期非法或身高 / 体重未填（<= 0）
    if (!date.isValid() || heightCm <= 0.0 || weightKg <= 0.0)
        return {false, QStringLiteral("请填写完整")};

    if (heightCm < 50.0 || heightCm > 250.0)
        return {false, QStringLiteral("身高需在 50–250 cm 之间")};

    if (weightKg < 10.0 || weightKg > 300.0)
        return {false, QStringLiteral("体重需在 10–300 kg 之间")};

    if (date > QDate::currentDate())
        return {false, QStringLiteral("不能录入未来日期")};

    // 编辑已有记录时调用方必须传 false，否则"重复"的就是自己
    // 行为是拒绝保存，文案用陈述式，避免"是否覆盖？"让用户误以为可以覆盖
    if (sameDateExists)
        return {false, QStringLiteral("该日期已有记录，请修改日期")};

    return {};
}
