#include "ui/MainWindow.h"

#include <QAbstractItemView>
#include <QAction>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QShortcut>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

#include "core/BmiCalculator.h"
#include "core/TrendPredictor.h"
#include "core/Validator.h"
#include "ui/ChartWidget.h"
#include "ui/RecordDialog.h"

namespace {

// 分级胶囊配色（说明书 §7.1）：偏瘦蓝 / 正常绿 / 超重橙 / 肥胖红
QString classifyColor(const QString& cls)
{
    if (cls == QStringLiteral("偏瘦"))
        return QStringLiteral("#2F80ED");
    if (cls == QStringLiteral("正常"))
        return QStringLiteral("#27AE60");
    if (cls == QStringLiteral("超重"))
        return QStringLiteral("#F2994A");
    return QStringLiteral("#EB5757");
}

// 带符号数字：-0.6 / +0.4 / 0.0
QString signedNumber(double value, int decimals)
{
    if (std::fabs(value) < 0.05)
        return QString::number(0.0, 'f', decimals);
    return (value > 0.0 ? QStringLiteral("+") : QString()) + QString::number(value, 'f', decimals);
}

QLabel* makeCaption(const QString& text, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setStyleSheet(QStringLiteral("color:#64748B; font-size:11px;"));
    return label;
}

// 中文按钮的确认框（避免 Qt 默认 Yes/No 英文文案）
bool askQuestion(QWidget* parent, const QString& title, const QString& text,
                 const QString& acceptText, const QString& rejectText)
{
    QMessageBox box(QMessageBox::Question, title, text, QMessageBox::NoButton, parent);
    QPushButton* acceptBtn = box.addButton(acceptText, QMessageBox::AcceptRole);
    QPushButton* rejectBtn = box.addButton(rejectText, QMessageBox::RejectRole);
    box.setDefaultButton(rejectBtn);
    box.exec();
    return box.clickedButton() == acceptBtn;
}

void showWarning(QWidget* parent, const QString& title, const QString& text)
{
    QMessageBox box(QMessageBox::Warning, title, text, QMessageBox::NoButton, parent);
    box.addButton(QStringLiteral("确定"), QMessageBox::AcceptRole);
    box.exec();
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();
    m_repo.initSchema();
    refreshAll();
    QTimer::singleShot(0, this, &MainWindow::adjustColumnWidths);
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("BMI 体质评估与趋势预测系统"));
    resize(1100, 760);
    setMinimumSize(800, 600);

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto* left = new QVBoxLayout;
    left->setContentsMargins(0, 0, 0, 0);
    left->setSpacing(12);

    // ---------- ① 顶部信息卡（固定高 84px） ----------
    auto* infoCard = new QFrame(central);
    infoCard->setObjectName(QStringLiteral("infoCard"));
    infoCard->setFixedHeight(84);
    infoCard->setStyleSheet(QStringLiteral(
        "QFrame#infoCard { background:#FFFFFF; border:1px solid #CBD5E1; border-radius:8px; }"));

    auto* infoLayout = new QHBoxLayout(infoCard);
    infoLayout->setContentsMargins(14, 8, 14, 8);
    infoLayout->setSpacing(16);

    m_heightValueLabel = new QLabel(QStringLiteral("—"), infoCard);
    m_heightValueLabel->setObjectName(QStringLiteral("heightValueLabel"));
    m_heightValueLabel->setStyleSheet(QStringLiteral("color:#0F172A; font-size:16px; font-weight:600;"));
    auto* heightItem = new QVBoxLayout;
    heightItem->setSpacing(2);
    heightItem->addWidget(makeCaption(QStringLiteral("当前身高"), infoCard));
    heightItem->addWidget(m_heightValueLabel);
    infoLayout->addLayout(heightItem);

    m_bmiValueLabel = new QLabel(QStringLiteral("—"), infoCard);
    m_bmiValueLabel->setObjectName(QStringLiteral("bmiValueLabel"));
    m_bmiValueLabel->setStyleSheet(QStringLiteral("color:#1D4ED8; font-size:23px; font-weight:700;"));
    auto* bmiItem = new QVBoxLayout;
    bmiItem->setSpacing(2);
    bmiItem->addWidget(makeCaption(QStringLiteral("当前 BMI"), infoCard));
    bmiItem->addWidget(m_bmiValueLabel);
    infoLayout->addLayout(bmiItem);

    m_classifyLabel = new QLabel(QStringLiteral("—"), infoCard);
    m_classifyLabel->setObjectName(QStringLiteral("classifyLabel"));
    m_classifyLabel->setAlignment(Qt::AlignCenter);
    m_classifyLabel->setFixedHeight(26);
    m_classifyLabel->setMinimumWidth(64);
    m_classifyLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_classifyLabel->hide();
    auto* classifyItem = new QVBoxLayout;
    classifyItem->setSpacing(2);
    classifyItem->addWidget(makeCaption(QStringLiteral("体质分级"), infoCard));
    classifyItem->addWidget(m_classifyLabel, 0, Qt::AlignLeft);
    infoLayout->addLayout(classifyItem);

    m_deltaLabel = new QLabel(QStringLiteral("暂无记录"), infoCard);
    m_deltaLabel->setObjectName(QStringLiteral("deltaLabel"));
    m_deltaLabel->setStyleSheet(QStringLiteral("color:#475569; font-size:13px; font-weight:600;"));
    auto* deltaItem = new QVBoxLayout;
    deltaItem->setSpacing(2);
    deltaItem->addWidget(makeCaption(QStringLiteral("较上次变化"), infoCard));
    deltaItem->addWidget(m_deltaLabel);
    infoLayout->addLayout(deltaItem);

    infoLayout->addStretch(1);

    m_targetHintLabel = new QLabel(infoCard);
    m_targetHintLabel->setObjectName(QStringLiteral("targetHintLabel"));
    m_targetHintLabel->setStyleSheet(QStringLiteral("color:#64748B; font-size:11px;"));
    m_targetHintLabel->hide();
    infoLayout->addWidget(m_targetHintLabel, 0, Qt::AlignVCenter | Qt::AlignRight);

    left->addWidget(infoCard);

    // ---------- ② 中部图表区（M3：用 ChartWidget 替换 chartPlaceholder，对象名保持一致） ----------
    m_chart = new ChartWidget(central);
    m_chart->setObjectName(QStringLiteral("chartPlaceholder"));
    m_chart->setMinimumHeight(200);
    m_chart->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    left->addWidget(m_chart, 3);

    // ---------- ③ 底部历史表格 ----------
    m_table = new QTableWidget(central);
    m_table->setObjectName(QStringLiteral("historyTable"));
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("日期"), QStringLiteral("体重"),
                                        QStringLiteral("BMI"), QStringLiteral("备注")});
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(32);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->setMinimumHeight(160);
    m_table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    left->addWidget(m_table, 3);

    // ---------- 右侧按钮组 ----------
    auto* right = new QVBoxLayout;
    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(12);

    const auto makeButton = [central](const QString& text, const QString& name) {
        auto* btn = new QPushButton(text, central);
        btn->setObjectName(name);
        btn->setFixedSize(132, 36);
        return btn;
    };

    m_btnAdd = makeButton(QStringLiteral("新增记录"), QStringLiteral("btnAdd"));
    m_btnAdd->setStyleSheet(QStringLiteral(
        "QPushButton { background-color:#2563EB; color:#FFFFFF; border:none; border-radius:6px; font-weight:600; }"
        "QPushButton:hover { background-color:#1D4ED8; }"
        "QPushButton:pressed { background-color:#1E40AF; }"));
    m_btnEdit = makeButton(QStringLiteral("编辑选中"), QStringLiteral("btnEdit"));
    m_btnRemove = makeButton(QStringLiteral("删除选中"), QStringLiteral("btnRemove"));
    m_btnTarget = makeButton(QStringLiteral("设置目标体重"), QStringLiteral("btnTarget"));
    m_btnExit = makeButton(QStringLiteral("退出"), QStringLiteral("btnExit"));

    right->addWidget(m_btnAdd, 0, Qt::AlignHCenter);
    right->addWidget(m_btnEdit, 0, Qt::AlignHCenter);
    right->addWidget(m_btnRemove, 0, Qt::AlignHCenter);
    right->addWidget(m_btnTarget, 0, Qt::AlignHCenter);
    right->addStretch(1);
    right->addWidget(m_btnExit, 0, Qt::AlignHCenter);

    root->addLayout(left, 1);
    root->addLayout(right, 0);

    connect(m_btnAdd, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(m_btnEdit, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(m_btnRemove, &QPushButton::clicked, this, &MainWindow::onRemove);
    connect(m_btnTarget, &QPushButton::clicked, this, &MainWindow::onSetTarget);
    connect(m_btnExit, &QPushButton::clicked, this, &QMainWindow::close);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateButtonStates);
    connect(this, &MainWindow::dataChanged, this, &MainWindow::refreshAll);

    // 隐藏快捷键：一键生成 8 条演示数据（M4，与 assets/demo_seed.sql 一致）
    auto* demoShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+D")), this);
    connect(demoShortcut, &QShortcut::activated, this, &MainWindow::onGenerateDemoData);

    // 表格右键菜单：编辑 / 删除（P1）
    connect(m_table, &QTableWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        const QModelIndex index = m_table->indexAt(pos);
        if (!index.isValid())
            return;
        m_table->selectRow(index.row());
        QMenu menu(this);
        QAction* actEdit = menu.addAction(QStringLiteral("编辑"));
        QAction* actRemove = menu.addAction(QStringLiteral("删除"));
        QAction* chosen = menu.exec(m_table->viewport()->mapToGlobal(pos));
        if (chosen == actEdit)
            onEdit();
        else if (chosen == actRemove)
            onRemove();
    });
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    adjustColumnWidths();
}

void MainWindow::adjustColumnWidths()
{
    if (!m_table)
        return;
    const int width = m_table->viewport()->width();
    if (width <= 0)
        return;
    // 列宽比例：日期 22% / 体重 17% / BMI 14% / 备注 47%（备注列 Stretch 自动填满）
    m_table->setColumnWidth(0, qMax(90, static_cast<int>(width * 0.22)));
    m_table->setColumnWidth(1, qMax(80, static_cast<int>(width * 0.17)));
    m_table->setColumnWidth(2, qMax(70, static_cast<int>(width * 0.14)));
}

int MainWindow::selectedRow() const
{
    if (!m_table || !m_table->selectionModel())
        return -1;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    return rows.isEmpty() ? -1 : rows.first().row();
}

void MainWindow::refreshAll()
{
    m_records = m_repo.allSortedByDate();
    // 表格与顶部信息卡统一以“最近日期在上”展示，不依赖 DAO 返回顺序
    std::sort(m_records.begin(), m_records.end(), [](const Measurement& a, const Measurement& b) {
        if (a.date != b.date)
            return a.date > b.date;
        return a.id > b.id;
    });
    m_profile = m_repo.profile();

    updateTable();
    updateInfoCard();
    updateChart();
    updateButtonStates();
}

void MainWindow::updateTable()
{
    m_table->setRowCount(m_records.size());
    for (int row = 0; row < m_records.size(); ++row) {
        const Measurement& m = m_records.at(row);
        const double bmi = BmiCalculator::compute(m.weightKg, m.heightCm);

        auto* dateItem = new QTableWidgetItem(m.date.toString(QStringLiteral("yyyy-MM-dd")));
        auto* weightItem = new QTableWidgetItem(QString::number(m.weightKg, 'f', 1) + QStringLiteral(" kg"));
        auto* bmiItem = new QTableWidgetItem(m.heightCm > 0.0 ? QString::number(bmi, 'f', 1)
                                                               : QStringLiteral("—"));
        auto* noteItem = new QTableWidgetItem(m.note.isEmpty() ? QStringLiteral("—") : m.note);

        dateItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        weightItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        bmiItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        noteItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        // 悬停提示（P1）：完整展示该行记录
        QString tip = QStringLiteral("%1 ｜ 体重 %2 kg ｜ 身高 %3 cm")
                          .arg(m.date.toString(QStringLiteral("yyyy-MM-dd")),
                               QString::number(m.weightKg, 'f', 1),
                               QString::number(m.heightCm, 'f', 1));
        if (!m.note.isEmpty())
            tip += QStringLiteral(" ｜ ") + m.note;
        dateItem->setToolTip(tip);
        weightItem->setToolTip(tip);
        bmiItem->setToolTip(tip);
        noteItem->setToolTip(tip);

        m_table->setItem(row, 0, dateItem);
        m_table->setItem(row, 1, weightItem);
        m_table->setItem(row, 2, bmiItem);
        m_table->setItem(row, 3, noteItem);
    }
    m_table->clearSelection();
    adjustColumnWidths();
}

void MainWindow::updateInfoCard()
{
    if (m_records.isEmpty()) {
        m_heightValueLabel->setText(QStringLiteral("—"));
        m_bmiValueLabel->setText(QStringLiteral("—"));
        m_classifyLabel->hide();
        m_deltaLabel->setText(QStringLiteral("暂无记录"));
        m_deltaLabel->setStyleSheet(QStringLiteral("color:#475569; font-size:13px; font-weight:600;"));
        m_targetHintLabel->hide();
        return;
    }

    const Measurement& latest = m_records.first();
    const bool validHeight = latest.heightCm > 0.0;
    const double bmi = BmiCalculator::compute(latest.weightKg, latest.heightCm);

    m_heightValueLabel->setText(validHeight ? QString::number(latest.heightCm, 'f', 1) + QStringLiteral(" cm")
                                            : QStringLiteral("—"));
    m_bmiValueLabel->setText(validHeight ? QString::number(bmi, 'f', 1) : QStringLiteral("—"));

    if (validHeight) {
        const QString cls = BmiCalculator::classify(bmi); // 用未四舍五入的原始 BMI 判定
        m_classifyLabel->setText(cls);
        m_classifyLabel->setStyleSheet(
            QStringLiteral("background-color:%1; color:#FFFFFF; border-radius:13px;"
                           " font-weight:700; font-size:12px;")
                .arg(classifyColor(cls)));
        m_classifyLabel->show();
    } else {
        m_classifyLabel->hide();
    }

    if (m_records.size() >= 2) {
        const Measurement& prev = m_records.at(1);
        const double prevBmi = BmiCalculator::compute(prev.weightKg, prev.heightCm);
        const double dWeight = latest.weightKg - prev.weightKg;
        const double dBmi = bmi - prevBmi;
        m_deltaLabel->setText(QStringLiteral("较上次：%1 kg ｜ BMI %2")
                                  .arg(signedNumber(dWeight, 1), signedNumber(dBmi, 1)));
        const QString color = dWeight < -0.05 ? QStringLiteral("#15803D")
                            : dWeight > 0.05  ? QStringLiteral("#B91C1C")
                                              : QStringLiteral("#475569");
        m_deltaLabel->setStyleSheet(
            QStringLiteral("color:%1; font-size:13px; font-weight:600;").arg(color));
    } else {
        m_deltaLabel->setText(QStringLiteral("暂无上次记录"));
        m_deltaLabel->setStyleSheet(QStringLiteral("color:#64748B; font-size:13px; font-weight:600;"));
    }

    if (m_profile && m_profile->targetWeightKg) {
        const double diff = latest.weightKg - *m_profile->targetWeightKg;
        if (diff > 0.05)
            m_targetHintLabel->setText(QStringLiteral("距目标还差 %1 kg").arg(diff, 0, 'f', 1));
        else if (diff < -0.05)
            m_targetHintLabel->setText(QStringLiteral("已低于目标 %1 kg").arg(-diff, 0, 'f', 1));
        else
            m_targetHintLabel->setText(QStringLiteral("已达到目标体重"));
        m_targetHintLabel->show();
    } else {
        m_targetHintLabel->hide();
    }
}

void MainWindow::updateChart()
{
    std::optional<double> target;
    if (m_profile && m_profile->targetWeightKg)
        target = m_profile->targetWeightKg;

    // 三个槽任意顺序调用都安全（说明书 §9.3 / §9.4）
    m_chart->setData(m_records);
    m_chart->setFit(TrendPredictor::fit(m_records));
    m_chart->setTargetWeight(target);
}

void MainWindow::updateButtonStates()
{
    const bool hasSelection = selectedRow() >= 0;
    m_btnEdit->setEnabled(hasSelection);
    m_btnRemove->setEnabled(hasSelection);
}

void MainWindow::onAdd()
{
    RecordDialog dlg(this);
    const double weight = m_records.isEmpty() ? 60.0 : m_records.first().weightKg;
    double height = m_records.isEmpty() ? 170.0 : m_records.first().heightCm;
    if (height <= 0.0 && m_profile && m_profile->heightCm > 0.0)
        height = m_profile->heightCm;
    dlg.setInitialValues(QDate::currentDate(), weight, height);

    connect(&dlg, &RecordDialog::saveRequested, this, [this, &dlg] {
        saveFromDialog(dlg, false, -1);
    });
    dlg.exec();
}

void MainWindow::onEdit()
{
    const int row = selectedRow();
    if (row < 0 || row >= m_records.size())
        return;

    const Measurement current = m_records.at(row);
    RecordDialog dlg(this);
    dlg.setEditMode(current);
    const int editingId = current.id;
    connect(&dlg, &RecordDialog::saveRequested, this, [this, &dlg, editingId] {
        saveFromDialog(dlg, true, editingId);
    });
    dlg.exec();
}

void MainWindow::onRemove()
{
    const int row = selectedRow();
    if (row < 0 || row >= m_records.size())
        return;

    const Measurement m = m_records.at(row);
    if (!askQuestion(this, QStringLiteral("删除记录"),
                     QStringLiteral("确定删除 %1 的记录吗？")
                         .arg(m.date.toString(QStringLiteral("yyyy-MM-dd"))),
                     QStringLiteral("删除"), QStringLiteral("取消")))
        return;

    if (!m_repo.remove(m.id)) {
        showWarning(this, QStringLiteral("删除失败"), QStringLiteral("删除记录失败，请稍后重试"));
        return;
    }
    emit dataChanged();
}

void MainWindow::onSetTarget()
{
    double initial = 65.0;
    if (m_profile && m_profile->targetWeightKg)
        initial = *m_profile->targetWeightKg;
    else if (!m_records.isEmpty())
        initial = m_records.first().weightKg;

    QDialog targetDlg(this);
    targetDlg.setWindowTitle(QStringLiteral("设置目标体重"));
    targetDlg.setModal(true);
    auto* layout = new QVBoxLayout(&targetDlg);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(12);
    layout->addWidget(new QLabel(QStringLiteral("目标体重（kg）："), &targetDlg));

    auto* spin = new QDoubleSpinBox(&targetDlg);
    spin->setRange(10.0, 300.0);
    spin->setDecimals(1);
    spin->setSingleStep(0.1);
    spin->setSuffix(QStringLiteral(" kg"));
    spin->setValue(initial);
    layout->addWidget(spin);

    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch(1);
    auto* cancelBtn = new QPushButton(QStringLiteral("取消"), &targetDlg);
    auto* okBtn = new QPushButton(QStringLiteral("确定"), &targetDlg);
    okBtn->setDefault(true);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(okBtn);
    layout->addLayout(btnRow);
    connect(cancelBtn, &QPushButton::clicked, &targetDlg, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked, &targetDlg, &QDialog::accept);

    if (targetDlg.exec() != QDialog::Accepted)
        return;
    const double value = spin->value();

    Profile p = m_profile.value_or(Profile{});
    if (p.heightCm <= 0.0) {
        if (!m_records.isEmpty() && m_records.first().heightCm > 0.0)
            p.heightCm = m_records.first().heightCm;
        else
            p.heightCm = 170.0;
    }
    p.targetWeightKg = value;

    if (!m_repo.saveProfile(p)) {
        showWarning(this, QStringLiteral("保存失败"), QStringLiteral("保存目标体重失败，请稍后重试"));
        return;
    }
    emit dataChanged();
}

void MainWindow::onGenerateDemoData()
{
    if (!m_records.isEmpty()) {
        if (!askQuestion(this, QStringLiteral("生成演示数据"),
                         QStringLiteral("将清空当前 %1 条记录并生成 8 条演示数据，是否继续？")
                             .arg(m_records.size()),
                         QStringLiteral("生成"), QStringLiteral("取消")))
            return;
    }

    struct DemoRow {
        int daysAgo;
        double weightKg;
        QString note;
    };
    const QList<DemoRow> demoRows = {
        {28, 74.2, QStringLiteral("第1天：开始记录")},
        {24, 73.6, QStringLiteral("晨起空腹")},
        {20, 73.1, QStringLiteral("晨起空腹")},
        {16, 72.4, QStringLiteral("晚饭前")},
        {12, 71.8, QStringLiteral("晨起空腹")},
        {8, 71.6, QStringLiteral("出差，酒店体重秤")},
        {4, 70.8, QStringLiteral("晨起空腹")},
        {0, 70.2, QStringLiteral("晨起空腹")},
    };

    bool ok = true;
    for (const Measurement& m : m_records) {
        if (!m_repo.remove(m.id)) {
            ok = false;
            break;
        }
    }
    const QDate today = QDate::currentDate();
    for (const DemoRow& row : demoRows) {
        if (!ok)
            break;
        Measurement m;
        m.date = today.addDays(-row.daysAgo);
        m.weightKg = row.weightKg;
        m.heightCm = 175.0;
        m.note = row.note;
        ok = m_repo.insert(m);
    }
    if (ok) {
        Profile p = m_profile.value_or(Profile{});
        p.heightCm = 175.0;
        p.gender = QStringLiteral("男");
        p.birthYear = 1998;
        p.targetWeightKg = 68.0;
        ok = m_repo.saveProfile(p);
    }

    if (!ok) {
        showWarning(this, QStringLiteral("生成失败"), QStringLiteral("生成演示数据失败，请稍后重试"));
        refreshAll();
        return;
    }
    emit dataChanged();
}

void MainWindow::saveFromDialog(RecordDialog& dlg, bool editing, int editingId)
{
    Measurement m = dlg.measurement();

    // 同日重复判定：编辑自己的记录不算重复
    const std::optional<Measurement> existing = m_repo.findByDate(m.date);
    const bool sameDateExists = existing.has_value() && (!editing || existing->id != editingId);

    // 唯一校验入口：字段合法性 + 同日重复均走 Validator，失败就近提示、不关闭对话框
    const ValidateResult vr = Validator::checkMeasurement(m.heightCm, m.weightKg, m.date, sameDateExists);
    if (!vr.ok) {
        dlg.showError(vr.message);
        return;
    }

    bool ok = false;
    if (editing) {
        m.id = editingId;
        ok = m_repo.update(m);
    } else {
        ok = m_repo.insert(m);
    }

    if (!ok) {
        dlg.showError(QStringLiteral("保存失败，请稍后重试"));
        return;
    }

    dlg.accept();
    emit dataChanged();
}
