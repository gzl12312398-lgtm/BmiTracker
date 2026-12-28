#include "data/MeasurementRepository.h"

#include <QCoreApplication>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

const QString kConnectionName = QStringLiteral("bmi_tracker_main");

// 数据库路径：可执行文件同目录 bmi_tracker.db（说明书 §5.1）
QString databasePath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/bmi_tracker.db");
}

// 惰性打开唯一连接。头文件已冻结、没有成员变量，连接句柄放在文件级。
QSqlDatabase database()
{
    if (QSqlDatabase::contains(kConnectionName))
        return QSqlDatabase::database(kConnectionName, /*open=*/true);

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnectionName);
    db.setDatabaseName(databasePath());
    if (!db.open()) {
        qWarning() << "[DAO] 打开数据库失败：" << db.lastError().text()
                   << "路径：" << databasePath();
    }
    return db;
}

bool reportError(const char* step, const QSqlError& error)
{
    qWarning() << "[DAO]" << step << "失败：" << error.text();
    return false;
}

bool reportQueryError(const char* step, const QSqlQuery& query)
{
    qWarning() << "[DAO]" << step << "失败：" << query.lastError().text();
    return false;
}

Measurement readMeasurement(const QSqlQuery& query)
{
    Measurement m;
    m.id = query.value(0).toInt();
    m.date = QDate::fromString(query.value(1).toString(), Qt::ISODate);
    m.weightKg = query.value(2).toDouble();
    m.heightCm = query.value(3).toDouble();
    m.note = query.value(4).toString();
    return m;
}

} // namespace

bool MeasurementRepository::initSchema()
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    const QStringList statements = {
        QStringLiteral("CREATE TABLE IF NOT EXISTS profile ("
                       " id INTEGER PRIMARY KEY CHECK (id = 1),"
                       " height_cm REAL NOT NULL,"
                       " gender TEXT,"
                       " birth_year INTEGER,"
                       " target_weight_kg REAL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS measurements ("
                       " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       " date TEXT NOT NULL UNIQUE,"
                       " weight_kg REAL NOT NULL,"
                       " height_cm REAL NOT NULL,"
                       " note TEXT)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_measure_date ON measurements(date DESC)"),
    };

    QSqlQuery query(db);
    for (const QString& sql : statements) {
        if (!query.exec(sql)) {
            qWarning() << "[DAO] 建表/建索引失败：" << query.lastError().text();
            return false;
        }
    }
    return true;
}

bool MeasurementRepository::insert(const Measurement& m)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO measurements (date, weight_kg, height_cm, note)"
        " VALUES (:date, :weight, :height, :note)"));
    query.bindValue(QStringLiteral(":date"), m.date.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":weight"), m.weightKg);
    query.bindValue(QStringLiteral(":height"), m.heightCm);
    query.bindValue(QStringLiteral(":note"), m.note.isEmpty() ? QVariant() : m.note);
    if (!query.exec())
        return reportQueryError("插入记录", query);
    return true;
}

bool MeasurementRepository::update(const Measurement& m)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE measurements SET date = :date, weight_kg = :weight,"
        " height_cm = :height, note = :note WHERE id = :id"));
    query.bindValue(QStringLiteral(":date"), m.date.toString(Qt::ISODate));
    query.bindValue(QStringLiteral(":weight"), m.weightKg);
    query.bindValue(QStringLiteral(":height"), m.heightCm);
    query.bindValue(QStringLiteral(":note"), m.note.isEmpty() ? QVariant() : m.note);
    query.bindValue(QStringLiteral(":id"), m.id);
    if (!query.exec())
        return reportQueryError("更新记录", query);
    if (query.numRowsAffected() == 0) {
        qWarning() << "[DAO] 更新记录失败：找不到 id =" << m.id;
        return false;
    }
    return true;
}

bool MeasurementRepository::remove(int id)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM measurements WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    if (!query.exec())
        return reportQueryError("删除记录", query);
    if (query.numRowsAffected() == 0) {
        qWarning() << "[DAO] 删除记录失败：找不到 id =" << id;
        return false;
    }
    return true;
}

QList<Measurement> MeasurementRepository::allSortedByDate(Qt::SortOrder order)
{
    QList<Measurement> records;
    QSqlDatabase db = database();
    if (!db.isOpen())
        return records;

    const QString direction = (order == Qt::AscendingOrder) ? QStringLiteral("ASC")
                                                            : QStringLiteral("DESC");
    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT id, date, weight_kg, height_cm, note"
                                   " FROM measurements ORDER BY date %1, id %1")
                        .arg(direction))) {
        reportQueryError("查询全部记录", query);
        return records;
    }

    while (query.next())
        records.append(readMeasurement(query));
    return records;
}

std::optional<Measurement> MeasurementRepository::findByDate(const QDate& date)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return std::nullopt;

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT id, date, weight_kg, height_cm, note"
                                 " FROM measurements WHERE date = :date"));
    query.bindValue(QStringLiteral(":date"), date.toString(Qt::ISODate));
    if (!query.exec()) {
        reportQueryError("按日期查询记录", query);
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return readMeasurement(query);
}

std::optional<Profile> MeasurementRepository::profile()
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return std::nullopt;

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT height_cm, gender, birth_year, target_weight_kg"
                                   " FROM profile WHERE id = 1"))) {
        reportQueryError("读取档案", query);
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;

    Profile p;
    p.heightCm = query.value(0).toDouble();
    p.gender = query.value(1).toString();
    p.birthYear = query.value(2).toInt();
    const QVariant target = query.value(3);
    if (!target.isNull())
        p.targetWeightKg = target.toDouble();
    return p;
}

bool MeasurementRepository::saveProfile(const Profile& p)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO profile (id, height_cm, gender, birth_year, target_weight_kg)"
        " VALUES (1, :height, :gender, :birth_year, :target)"));
    query.bindValue(QStringLiteral(":height"), p.heightCm);
    query.bindValue(QStringLiteral(":gender"), p.gender.isEmpty() ? QVariant() : p.gender);
    query.bindValue(QStringLiteral(":birth_year"), p.birthYear > 0 ? QVariant(p.birthYear) : QVariant());
    query.bindValue(QStringLiteral(":target"),
                    p.targetWeightKg.has_value() ? QVariant(*p.targetWeightKg) : QVariant());
    if (!query.exec())
        return reportQueryError("保存档案", query);
    return true;
}
