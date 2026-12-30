#include "ChartWidget.h"

#include <QFontMetrics>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QToolTip>

#include <algorithm>
#include <cmath>

namespace {

// 绘图区四边留白：左侧给 Y 轴数字，底部给日期标签
constexpr int kMarginLeft = 56;
constexpr int kMarginRight = 18;
constexpr int kMarginTop = 28;   // 顶部留出 Y 轴单位 "kg" 的位置，避免与最高刻度重叠
constexpr int kMarginBottom = 38;

constexpr int kFitCount = 8;                      // 与 TrendPredictor::fit 默认 maxCount 保持一致
constexpr int kPredictDays[] = {7, 14, 21, 28};   // 外推未来 4 周（说明书 §6.2）
constexpr double kHoverRadius = 10.0;             // 悬停命中半径，要求 >= 8 px（§7.3）

QColor historyColor() { return QColor(37, 99, 235); }   // 历史折线：蓝
QColor predictColor() { return QColor(234, 88, 12); }   // 预测折线：橙
QColor targetColor() { return QColor(21, 128, 61); }    // 目标线：绿
QColor gridColor() { return QColor(226, 232, 240); }
QColor textColor() { return QColor(100, 116, 139); }

} // namespace

ChartWidget::ChartWidget(QWidget* parent)
    : QWidget(parent)
{
    // 尺寸下限保证坐标轴与文字放得下；开启鼠标跟踪才能收到无按键的移动事件
    setMinimumSize(320, 200);
    setMouseTracking(true);
}

void ChartWidget::setData(const QList<Measurement>& records)
{
    m_records = records;
    std::sort(m_records.begin(), m_records.end(),
              [](const Measurement& a, const Measurement& b) { return a.date < b.date; });
    update();
}

void ChartWidget::setFit(const std::optional<Fit>& fit)
{
    m_fit = fit;
    update();
}

void ChartWidget::setTargetWeight(const std::optional<double>& kg)
{
    m_targetKg = kg;
    update();
}

QDate ChartWidget::fitFirstDate() const
{
    if (m_records.isEmpty())
        return {};

    const int count = qMin(kFitCount, static_cast<int>(m_records.size()));
    return m_records.at(m_records.size() - count).date;
}

void ChartWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(252, 252, 253));

    m_hitPoints.clear();
    m_hitTexts.clear();

    const QRectF plot = QRectF(rect()).adjusted(kMarginLeft, kMarginTop, -kMarginRight, -kMarginBottom);
    if (plot.width() < 40.0 || plot.height() < 40.0)
        return;

    // ---------- 整理要绘制的数据 ----------
    const QDate startDate = m_records.isEmpty() ? QDate::currentDate() : m_records.first().date;
    const auto dayOf = [&startDate](const QDate& d) {
        return static_cast<double>(startDate.daysTo(d));
    };

    QVector<QPointF> historyPts;   // x = 距首条记录的天数，y = 体重 kg
    for (const Measurement& m : m_records)
        historyPts.append(QPointF(dayOf(m.date), m.weightKg));

    const bool canPredict = m_records.size() >= 3 && m_fit.has_value();
    QVector<QPointF> predictPts;   // 首点是最后一条历史记录，之后是今天 +7/+14/+21/+28 天
    if (canPredict) {
        const QDate firstFitDate = fitFirstDate();
        predictPts.append(historyPts.last());
        for (int days : kPredictDays) {
            const QDate target = QDate::currentDate().addDays(days);
            predictPts.append(QPointF(dayOf(target), TrendPredictor::predict(*m_fit, target, firstFitDate)));
        }
    }

    // X 轴范围：从首条记录到今天 +28 天，保证预测点全部落在画布内
    const double xMin = 0.0;
    double xMax = 28.0;
    if (!historyPts.isEmpty())
        xMax = qMax(xMax, historyPts.last().x());
    if (canPredict)
        xMax = qMax(xMax, dayOf(QDate::currentDate().addDays(kPredictDays[3])));
    if (xMax <= xMin)
        xMax = xMin + 1.0;

    // Y 轴范围：历史 + 预测 + 目标线，上下各留 12% 空白
    double yMin = 0.0;
    double yMax = 0.0;
    bool hasValue = false;
    const auto collectY = [&hasValue, &yMin, &yMax](double v) {
        if (!hasValue) {
            yMin = yMax = v;
            hasValue = true;
        } else {
            yMin = qMin(yMin, v);
            yMax = qMax(yMax, v);
        }
    };
    for (const QPointF& pt : historyPts)
        collectY(pt.y());
    for (const QPointF& pt : predictPts)
        collectY(pt.y());
    if (m_targetKg)
        collectY(*m_targetKg);
    if (!hasValue) {           // 完全没数据：给一个默认量程，画出空坐标系
        yMin = 60.0;
        yMax = 80.0;
    }
    // 量程过小时（单点或波动极小）固定给 ±2 kg 视野，否则刻度会出现重复的 69.9
    const double span = yMax - yMin;
    if (span < 4.0) {
        const double mid = (yMin + yMax) / 2.0;
        yMin = mid - 2.0;
        yMax = mid + 2.0;
    } else {
        yMin -= span * 0.12;
        yMax += span * 0.12;
    }

    const auto xToPx = [&plot, xMin, xMax](double day) {
        return plot.left() + (day - xMin) / (xMax - xMin) * plot.width();
    };
    const auto yToPx = [&plot, yMin, yMax](double kg) {
        return plot.bottom() - (kg - yMin) / (yMax - yMin) * plot.height();
    };

    // ---------- 1. 边框 ----------
    painter.setPen(QPen(QColor(203, 213, 225), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(plot);

    // ---------- 2. 网格 + 3. 坐标轴刻度 ----------
    QFont labelFont = font();
    labelFont.setPixelSize(11);
    painter.setFont(labelFont);

    // Y 轴：步长取"整"值（0.2/0.5/1/2/5…），保证刻度值唯一、不与网格挤在一起
    const int maxTicks = qBound(3, static_cast<int>(plot.height() / 52.0), 7);
    const auto niceStep = [](double raw) {
        static const double kSteps[] = {0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0};
        for (double s : kSteps) {
            if (s >= raw)
                return s;
        }
        return 100.0;
    };
    const double step = niceStep((yMax - yMin) / maxTicks);
    for (double value = std::ceil(yMin / step) * step; value <= yMax + 1e-9; value += step) {
        const double y = yToPx(value);

        painter.setPen(QPen(gridColor(), 1, Qt::DashLine));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        painter.setPen(textColor());
        painter.drawText(QRectF(0, y - 9, kMarginLeft - 8, 18),
                         Qt::AlignRight | Qt::AlignVCenter, QString::number(value, 'f', 1));
    }
    painter.setPen(textColor());
    painter.drawText(QRectF(0, plot.top() - 24, kMarginLeft - 8, 14),
                     Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("kg"));

    // X 轴：日期标签按数量抽稀，保证左右不重叠
    QVector<QDate> tickDates;
    for (const Measurement& m : m_records)
        tickDates.append(m.date);
    if (canPredict)
        tickDates.append(QDate::currentDate().addDays(kPredictDays[3]));
    std::sort(tickDates.begin(), tickDates.end());
    tickDates.erase(std::unique(tickDates.begin(), tickDates.end()), tickDates.end());

    const int maxLabels = qMax(2, static_cast<int>(plot.width() / 62.0));
    const int labelStep = qMax(1, static_cast<int>(std::ceil(static_cast<double>(tickDates.size()) / maxLabels)));

    // 日期标签水平夹紧在控件内，且与前一个标签保持间距；放不下就跳过（§7.3 不允许文字重叠）
    // 数据跨年时补上年份，否则 2019-12-29 与 2026-12-29 会显示成同一个"12-29"
    const bool crossYear = (xMax - xMin) > 365.0;
    const QString dateFormat = crossYear ? QStringLiteral("yy-MM-dd") : QStringLiteral("MM-dd");
    double lastLabelRight = -1e9;
    const auto drawDateLabel = [this, &painter, &plot, &lastLabelRight, &dateFormat](double x,
                                                                                    const QDate& date) {
        constexpr double labelWidth = 60.0;
        const double left = qBound(0.0, x - labelWidth / 2.0, static_cast<double>(width()) - labelWidth);
        if (left < lastLabelRight + 8.0)
            return;
        lastLabelRight = left + labelWidth;
        painter.setPen(textColor());
        painter.drawText(QRectF(left, plot.bottom() + 6, labelWidth, 16), Qt::AlignCenter,
                         date.toString(dateFormat));
    };

    for (int i = 0; i < tickDates.size(); i += labelStep) {
        const double x = xToPx(dayOf(tickDates.at(i)));
        painter.setPen(QPen(gridColor(), 1, Qt::DotLine));
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
        drawDateLabel(x, tickDates.at(i));
    }
    // 末尾日期一定标出来，方便对齐“今天 +28 天”
    if (tickDates.size() > 1 && (tickDates.size() - 1) % labelStep != 0)
        drawDateLabel(xToPx(dayOf(tickDates.last())), tickDates.last());

    // ---------- 4. 历史折线（实线 + 圆点） ----------
    QPolygonF historyPoly;
    for (const QPointF& pt : historyPts)
        historyPoly.append(QPointF(xToPx(pt.x()), yToPx(pt.y())));

    painter.setPen(QPen(historyColor(), 2));
    painter.setBrush(Qt::NoBrush);
    if (historyPoly.size() >= 2)
        painter.drawPolyline(historyPoly);

    painter.setPen(QPen(historyColor(), 1));
    painter.setBrush(historyColor());
    for (int i = 0; i < historyPoly.size(); ++i) {
        const QPointF& pos = historyPoly.at(i);
        if (i == m_hoverIndex) {   // 悬停点画个外圈，方便看清命中哪个
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(historyColor(), 2));
            painter.drawEllipse(pos, 7.0, 7.0);
            painter.setPen(QPen(historyColor(), 1));
            painter.setBrush(historyColor());
        }
        painter.drawEllipse(pos, 3.2, 3.2);
        m_hitPoints.append(pos);

        const Measurement& m = m_records.at(i);
        m_hitTexts.append(QStringLiteral("%1  %2 kg")
                              .arg(m.date.toString(QStringLiteral("yyyy-MM-dd")))
                              .arg(m.weightKg, 0, 'f', 1));
    }

    // ---------- 5. 预测折线（虚线，起点接最后一条历史记录） ----------
    if (predictPts.size() >= 2) {
        QPolygonF predictPoly;
        for (const QPointF& pt : predictPts)
            predictPoly.append(QPointF(xToPx(pt.x()), yToPx(pt.y())));

        QPen dashPen(predictColor(), 2, Qt::DashLine);
        dashPen.setDashPattern({6, 4});
        painter.setPen(dashPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPolyline(predictPoly);

        painter.setPen(QPen(predictColor(), 1));
        painter.setBrush(QColor(255, 255, 255));
        for (const QPointF& pos : predictPoly)
            painter.drawEllipse(pos, 2.6, 2.6);
        painter.setBrush(predictColor());
        painter.drawEllipse(predictPoly.last(), 3.2, 3.2);

        if (plot.right() - predictPoly.last().x() > 52.0) {
            painter.setPen(predictColor());
            painter.drawText(QRectF(predictPoly.last().x() + 6, predictPoly.last().y() - 16, 70, 14),
                             Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("预测"));
        }
    }

    // ---------- 6. 目标体重水平点划线 ----------
    if (m_targetKg) {
        const double y = yToPx(*m_targetKg);
        QPen targetPen(targetColor(), 1.5, Qt::DashDotLine);
        painter.setPen(targetPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        painter.setPen(targetColor());
        painter.drawText(QRectF(plot.left() + 6, y - 18, 150, 16),
                         Qt::AlignLeft | Qt::AlignBottom,
                         QStringLiteral("目标 %1 kg").arg(*m_targetKg, 0, 'f', 1));
    }

    // ---------- 7. 提示文字 ----------
    if (m_records.isEmpty()) {
        painter.setPen(textColor());
        painter.drawText(plot, Qt::AlignCenter, QStringLiteral("暂无数据，请先录入记录"));
    } else if (!canPredict) {
        // 不足 3 条：仍画出已有点，只提示无法预测（§7.3）
        painter.setPen(textColor());
        painter.drawText(plot, Qt::AlignCenter, QStringLiteral("数据不足，无法预测"));
    } else if (m_fit->rSquared < 0.2) {
        painter.setPen(QColor(180, 83, 9));
        painter.drawText(QRectF(plot.left() + 12, plot.top() + 10, plot.width() - 24, 16),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("近期波动较大，预测仅供参考"));
    }
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF pos = event->position();
    int nearest = -1;
    double nearestDist = kHoverRadius;
    for (int i = 0; i < m_hitPoints.size(); ++i) {
        const double dist = QLineF(pos, m_hitPoints.at(i)).length();
        if (dist <= nearestDist) {
            nearestDist = dist;
            nearest = i;
        }
    }

    if (nearest >= 0) {
        if (m_hoverIndex != nearest) {
            m_hoverIndex = nearest;
            update();
        }
        QToolTip::showText(event->globalPosition().toPoint(), m_hitTexts.at(nearest), this);
    } else {
        if (m_hoverIndex != -1) {
            m_hoverIndex = -1;
            update();
        }
        QToolTip::hideText();
    }

    QWidget::mouseMoveEvent(event);
}
