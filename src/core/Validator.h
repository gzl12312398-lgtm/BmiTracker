#pragma once

#include <QDate>
#include <QString>

// 校验结果：ok == false 时 message 为中文提示原文（说明书 §6.3）
struct ValidateResult {
    bool ok = true;
    QString message;
};

// 录入数据校验：身高 50–250 cm、体重 10–300 kg、日期不晚于今天、同一天重复录入
// 接口已冻结（说明书 §9.2），实现见 M2。
class Validator {
public:
    // sameDateExists 由调用方判定后传入：编辑已有记录时必须传 false，
    // 否则"重复"的就是自己，会被误判成同日重复（说明书 §6.3 末段）
    static ValidateResult checkMeasurement(double heightCm, double weightKg,
                                           const QDate& date,
                                           bool sameDateExists);
};
