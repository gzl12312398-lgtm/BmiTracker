#pragma once

#include <QDate>
#include <QPointF>
#include <QVector>
#include <QWidget>
#include <optional>

#include "../core/TrendPredictor.h"
#include "../data/Measurement.h"

// 自绘体重折线图（QPainter，说明书 §7.3）
// 历史实线 + 圆点 / 预测虚线 / 目标体重水平点划线 / 悬停提示
// 接口已冻结（说明书 §9.3）：三个槽可在任意顺序、任意次数调用，内部只记录数据并 update()，
// 不主动读数据库；没有数据时画空坐标系，不崩溃。
class ChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChartWidget(QWidget* parent = nullptr);

public slots:
    // 历史记录（内部会按日期升序重排），为空时画空坐标系
    void setData(const QList<Measurement>& records);
    // 回归结果；std::nullopt 表示数据不足，图内提示"数据不足，无法预测"
    void setFit(const std::optional<Fit>& fit);
    // 目标体重；std::nullopt 表示未设置，不画目标线
    void setTargetWeight(const std::optional<double>& kg);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    // 参与拟合的最早一天（最近 8 条里的第一条），predict 必须拿它当基准，
    // 否则预测点会整体平移（说明书 §9.2）
    QDate fitFirstDate() const;

    QList<Measurement> m_records;   // 历史记录，始终按日期升序存放
    std::optional<Fit> m_fit;
    std::optional<double> m_targetKg;

    // 每次重绘后缓存数据点的屏幕坐标与提示文字，供 mouseMoveEvent 命中用
    QVector<QPointF> m_hitPoints;
    QVector<QString> m_hitTexts;
    int m_hoverIndex = -1;
};
