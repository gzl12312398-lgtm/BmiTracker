// M2 阶段验收：DAO 全链路验证（分工 §5.3 验收项）
// 用法：
//   db_crud.exe           建表 → 插 5 条 → 查 → 改 → 删，退出码 0 表示全通过
//   db_crud.exe recheck   不删库，重新打开数据库读一遍，验证"关掉重启数据还在"
#include <QCoreApplication>
#include <QDate>
#include <QFile>

#include <cstdio>

#include "data/MeasurementRepository.h"

namespace {

int g_total = 0;
int g_failed = 0;

void expect(bool ok, const QString& name, const QString& detail = QString())
{
    ++g_total;
    if (ok) {
        std::printf("PASS  %s\n", qUtf8Printable(name));
        return;
    }
    std::printf("FAIL  %s  ->  %s\n", qUtf8Printable(name), qUtf8Printable(detail));
    ++g_failed;
}

Measurement makeRecord(const QDate& date, double weightKg, double heightCm, const QString& note)
{
    Measurement m;
    m.date = date;
    m.weightKg = weightKg;
    m.heightCm = heightCm;
    m.note = note;
    return m;
}

QString dbPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/bmi_tracker.db");
}

int recheck(MeasurementRepository& repo)
{
    expect(QFile::exists(dbPath()), QStringLiteral("重启后数据库文件仍存在"), dbPath());

    const QList<Measurement> records = repo.allSortedByDate();
    expect(records.size() == 4,
           QStringLiteral("重启后仍能读到上次留下的 4 条记录"),
           QStringLiteral("实际 %1 条").arg(records.size()));
    if (!records.isEmpty()) {
        std::printf("信息  重启后首条：%s | %.1f kg | %.1f cm | %s\n",
                    qUtf8Printable(records.first().date.toString(Qt::ISODate)),
                    records.first().weightKg,
                    records.first().heightCm,
                    qUtf8Printable(records.first().note));
    }

    const auto saved = repo.profile();
    expect(saved.has_value() && saved->targetWeightKg.has_value()
               && qFuzzyCompare(*saved->targetWeightKg, 68.0),
           QStringLiteral("重启后档案的目标体重 68.0 仍在"));

    std::printf("\n%d 项检查，%d 项失败\n", g_total, g_failed);
    return g_failed == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    MeasurementRepository repo;

    const bool isRecheck = argc > 1 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("recheck");
    if (!isRecheck)
        QFile::remove(dbPath()); // 首轮从空库开始，结果可重复

    if (!repo.initSchema()) {
        std::fprintf(stderr, "FAIL  initSchema 失败\n");
        return 1;
    }

    if (isRecheck)
        return recheck(repo);

    expect(true, QStringLiteral("空库首次 initSchema 建表成功"));
    expect(repo.initSchema(), QStringLiteral("initSchema 重复调用不报错"));

    // 插入 5 条（日期各不相同）
    const QDate base = QDate(2026, 12, 1);
    const double weights[5] = {72.4, 72.0, 71.6, 71.9, 71.2};
    for (int i = 0; i < 5; ++i) {
        const Measurement m = makeRecord(base.addDays(i * 7), weights[i], 175.0,
                                         QStringLiteral("第%1次").arg(i + 1));
        expect(repo.insert(m), QStringLiteral("插入第 %1 条记录").arg(i + 1));
    }

    {
        const QList<Measurement> all = repo.allSortedByDate();
        expect(all.size() == 5, QStringLiteral("按日期倒序查出 5 条"),
               QStringLiteral("实际 %1 条").arg(all.size()));
        expect(!all.isEmpty() && all.first().date == base.addDays(28),
               QStringLiteral("倒序首条是最新日期 2026-12-29"));
    }
    {
        const QList<Measurement> asc = repo.allSortedByDate(Qt::AscendingOrder);
        expect(!asc.isEmpty() && asc.first().date == base,
               QStringLiteral("正序首条是最早日期 2026-12-01"));
    }

    // 同日重复插入必须失败（date UNIQUE）
    expect(!repo.insert(makeRecord(base, 70.0, 175.0, QStringLiteral("重复日期"))),
           QStringLiteral("同日期重复插入被拒绝"));

    // findByDate
    {
        const auto found = repo.findByDate(base.addDays(21));
        expect(found.has_value() && qFuzzyCompare(found->weightKg, 71.9),
               QStringLiteral("findByDate 命中 2026-12-22 的 71.9 kg"));
        expect(!repo.findByDate(QDate(2020, 1, 1)).has_value(),
               QStringLiteral("findByDate 查不存在的日期返回 nullopt"));
    }

    // 改：把最新一条体重改成 70.8，备注改成"已修正"
    {
        QList<Measurement> all = repo.allSortedByDate();
        Measurement target = all.first();
        target.weightKg = 70.8;
        target.note = QStringLiteral("已修正");
        expect(repo.update(target), QStringLiteral("按 id 更新记录"));

        const auto again = repo.findByDate(target.date);
        expect(again.has_value() && qFuzzyCompare(again->weightKg, 70.8)
                   && again->note == QStringLiteral("已修正"),
               QStringLiteral("更新后重新查询，体重与备注都已生效"));

        Measurement ghost = target;
        ghost.id = 9999;
        expect(!repo.update(ghost), QStringLiteral("更新不存在的 id 返回 false"));
    }

    // 档案读写
    {
        Profile p;
        p.heightCm = 175.0;
        p.gender = QStringLiteral("male");
        p.birthYear = 2003;
        p.targetWeightKg = 68.0;
        expect(repo.saveProfile(p), QStringLiteral("保存档案"));

        const auto loaded = repo.profile();
        expect(loaded.has_value() && qFuzzyCompare(loaded->heightCm, 175.0)
                   && loaded->gender == QStringLiteral("male") && loaded->birthYear == 2003
                   && loaded->targetWeightKg.has_value()
                   && qFuzzyCompare(*loaded->targetWeightKg, 68.0),
               QStringLiteral("读回档案四个字段一致"));
        expect(repo.saveProfile(p), QStringLiteral("档案重复保存（覆盖单行）不报错"));
    }

    // 删：删掉最早一条，应剩 4 条
    {
        const auto oldest = repo.findByDate(base);
        expect(oldest.has_value(), QStringLiteral("删除前能定位到最早记录"));
        expect(oldest.has_value() && repo.remove(oldest->id), QStringLiteral("按 id 删除记录"));
        expect(repo.allSortedByDate().size() == 4, QStringLiteral("删除后剩 4 条"));
        expect(oldest.has_value() && !repo.remove(oldest->id),
               QStringLiteral("重复删除同一 id 返回 false"));
    }

    std::printf("\n%d 项检查，%d 项失败\n", g_total, g_failed);
    std::printf("提示：再运行一次 `db_crud.exe recheck` 可验证关掉重启后数据仍在\n");
    return g_failed == 0 ? 0 : 1;
}
