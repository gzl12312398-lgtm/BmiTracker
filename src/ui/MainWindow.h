#pragma once

#include <QList>
#include <QMainWindow>
#include <optional>

#include "data/Measurement.h"
#include "data/MeasurementRepository.h"

class ChartWidget;
class QLabel;
class QPushButton;
class QResizeEvent;
class QTableWidget;
class RecordDialog;

// 主窗口（说明书 §7.1 / §8.1 / §9.4）：
// 顶部信息卡 + 中部 ChartWidget + 底部历史表格 + 右侧按钮组
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

public slots:
    // 唯一刷新入口：数据变更后重读 DAO，同步刷新表格、顶部信息卡、图表
    void refreshAll();

signals:
    // 写库成功后由 MainWindow 自己 emit，refreshAll() 响应（说明书 §8.1）
    void dataChanged();

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onAdd();
    void onEdit();
    void onRemove();
    void onSetTarget();
    void onGenerateDemoData();
    void updateButtonStates();

private:
    void setupUi();
    void updateInfoCard();
    void updateTable();
    void updateChart();
    void adjustColumnWidths();
    void saveFromDialog(RecordDialog& dlg, bool editing, int editingId);
    int selectedRow() const;

    MeasurementRepository m_repo;
    QList<Measurement> m_records; // 按日期倒序，与表格行一一对应
    std::optional<Profile> m_profile;

    ChartWidget* m_chart = nullptr;
    QTableWidget* m_table = nullptr;
    QLabel* m_heightValueLabel = nullptr;
    QLabel* m_bmiValueLabel = nullptr;
    QLabel* m_classifyLabel = nullptr;
    QLabel* m_deltaLabel = nullptr;
    QLabel* m_targetHintLabel = nullptr;
    QPushButton* m_btnAdd = nullptr;
    QPushButton* m_btnEdit = nullptr;
    QPushButton* m_btnRemove = nullptr;
    QPushButton* m_btnTarget = nullptr;
    QPushButton* m_btnExit = nullptr;
};
