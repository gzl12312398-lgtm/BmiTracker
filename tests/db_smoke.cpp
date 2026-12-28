// M1 阶段验收：验证 QSQLITE 驱动可用。
// 建库 → 建表 → insert → select，成功打印 1 行记录并返回 0；任一步失败返回 1。
#include <QCoreApplication>
#include <QDate>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <cstdio>

namespace {

bool fail(const QString& step, const QSqlError& error)
{
    std::fprintf(stderr, "[FAIL] %s: %s\n", qUtf8Printable(step), qUtf8Printable(error.text()));
    return false;
}

bool runSmokeTest(const QString& dbPath)
{
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    db.setDatabaseName(dbPath);
    if (!db.open())
        return fail(QStringLiteral("打开数据库"), db.lastError());

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS measurements ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " date TEXT NOT NULL UNIQUE,"
            " weight_kg REAL NOT NULL,"
            " height_cm REAL NOT NULL,"
            " note TEXT)"))) {
        return fail(QStringLiteral("建表"), query.lastError());
    }

    if (!query.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_measure_date ON measurements(date DESC)"))) {
        return fail(QStringLiteral("建索引"), query.lastError());
    }

    const QString today = QDate::currentDate().toString(Qt::ISODate);
    query.prepare(QStringLiteral(
        "INSERT OR REPLACE INTO measurements (date, weight_kg, height_cm, note)"
        " VALUES (:date, :weight, :height, :note)"));
    query.bindValue(QStringLiteral(":date"), today);
    query.bindValue(QStringLiteral(":weight"), 70.5);
    query.bindValue(QStringLiteral(":height"), 175.0);
    query.bindValue(QStringLiteral(":note"), QStringLiteral("db_smoke"));
    if (!query.exec())
        return fail(QStringLiteral("插入记录"), query.lastError());

    if (!query.exec(QStringLiteral(
            "SELECT date, weight_kg, height_cm FROM measurements ORDER BY date DESC LIMIT 1"))) {
        return fail(QStringLiteral("查询记录"), query.lastError());
    }
    if (!query.next()) {
        std::fprintf(stderr, "[FAIL] 查询记录: 结果为空\n");
        return false;
    }

    std::printf("[OK] %s | %.1f kg | %.1f cm | 驱动 QSQLITE 可用 | db=%s\n",
                qUtf8Printable(query.value(0).toString()),
                query.value(1).toDouble(),
                query.value(2).toDouble(),
                qUtf8Printable(dbPath));

    db.close();
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    const QString dbPath = QCoreApplication::applicationDirPath() + QStringLiteral("/bmi_tracker.db");
    QFile::remove(dbPath); // 每次从空库跑，结果可重复

    bool ok = false;
    {
        ok = runSmokeTest(dbPath);
    }
    QSqlDatabase::removeDatabase(QStringLiteral("QSQLITE"));
    return ok ? 0 : 1;
}
