#pragma once

#include <QDate>
#include <QString>

#include <optional>

// 一条体重测量记录（说明书 §5.3，接口已冻结，改字段须通知全组）
struct Measurement {
    int id = -1;
    QDate date;
    double weightKg = 0.0;
    double heightCm = 0.0;
    QString note;
};

// 用户档案，profile 表恒为单行（id = 1）
struct Profile {
    double heightCm = 0.0;
    QString gender; // "male" / "female" / "unknown"
    int birthYear = 0;
    std::optional<double> targetWeightKg;
};
