#pragma once

#include <QList>
#include <Qt>

#include <optional>

#include "data/Measurement.h"

class QDate;

// 数据访问层（SQLite）。接口已冻结（说明书 §9.1），实现留到 M2。
// 约定：失败返回 false / std::nullopt 并 qWarning() 输出 QSqlError::text()，不抛异常。
class MeasurementRepository {
public:
    bool initSchema();        // 建表 + 索引，可重复调用
    bool insert(const Measurement& m); // date 已存在则失败
    bool update(const Measurement& m); // 按 id 更新
    bool remove(int id);               // 按 id 删除

    QList<Measurement> allSortedByDate(Qt::SortOrder order = Qt::DescendingOrder);
    std::optional<Measurement> findByDate(const QDate& date); // 用于同日重复判定

    std::optional<Profile> profile();
    bool saveProfile(const Profile& p);
};
