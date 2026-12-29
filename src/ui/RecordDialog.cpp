#include "ui/RecordDialog.h"

#include <QCalendarWidget>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMouseEvent>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

#include "core/BmiCalculator.h"

namespace {

// 从 QDoubleSpinBox 行编辑文本（含 " kg" / " cm" 后缀）解析数值
bool parseSpinText(const QDoubleSpinBox* spin, const QString& text, double* out)
{
    QString t = text.trimmed();
    const QString suffix = spin->suffix();
    if (!suffix.isEmpty() && t.endsWith(suffix, Qt::CaseInsensitive))
        t.chop(suffix.size());
    t = t.trimmed();
    if (t.isEmpty())
        return false;
    const QLocale locale = spin->locale();
    t.remove(locale.groupSeparator());
    bool ok = false;
    double value = locale.toDouble(t, &ok);
    if (!ok)
        value = QLocale::c().toDouble(t, &ok);
    if (!ok)
        return false;
    *out = value;
    return true;
}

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

QString capsuleStyle(const QString& color)
{
    return QStringLiteral("background-color:%1; color:#FFFFFF; border-radius:11px;"
                          " font-weight:700; font-size:12px;")
        .arg(color);
}

} // namespace

RecordDialog::RecordDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("新增记录"));
    setModal(true);
    setMinimumWidth(420);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 18);
    root->setSpacing(12);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    // 每个字段：控件 + 下方错误提示（默认隐藏）
    const auto wrapField = [this](QWidget* control, QLabel* errorLabel) {
        auto* box = new QWidget(this);
        auto* lay = new QVBoxLayout(box);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(4);
        lay->addWidget(control);
        lay->addWidget(errorLabel);
        return box;
    };

    // 1. 日期（不得晚于今天）
    m_dateEdit = new QDateEdit(this);
    m_dateEdit->setObjectName(QStringLiteral("dateEdit"));
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dateEdit->setMaximumDate(QDate::currentDate());
    m_dateEdit->setDate(QDate::currentDate());
    m_dateError = makeErrorLabel();
    if (auto* calendar = m_dateEdit->calendarWidget()) {
        m_calendarView = calendar->findChild<QTableView*>(QStringLiteral("qt_calendar_calendarview"));
        if (m_calendarView)
            m_calendarView->viewport()->installEventFilter(this);
    }
    form->addRow(QStringLiteral("日期"), wrapField(m_dateEdit, m_dateError));

    // 2. 体重（10–300 kg，1 位小数）
    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(10.0, 300.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSingleStep(0.1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_weightSpin->setValue(60.0);
    m_weightError = makeErrorLabel();
    form->addRow(QStringLiteral("体重"), wrapField(m_weightSpin, m_weightError));

    // 3. 身高（50–250 cm，1 位小数）
    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(50.0, 250.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSingleStep(0.1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_heightSpin->setValue(170.0);
    m_heightError = makeErrorLabel();
    form->addRow(QStringLiteral("身高"), wrapField(m_heightSpin, m_heightError));

    // 4. 备注（选填）
    m_noteEdit = new QLineEdit(this);
    m_noteEdit->setObjectName(QStringLiteral("noteEdit"));
    m_noteEdit->setPlaceholderText(QStringLiteral("可选，如：晨起空腹"));
    m_noteEdit->setMaxLength(100);
    auto* noteWrap = new QWidget(this);
    auto* noteLay = new QVBoxLayout(noteWrap);
    noteLay->setContentsMargins(0, 0, 0, 0);
    noteLay->addWidget(m_noteEdit);
    form->addRow(QStringLiteral("备注"), noteWrap);

    root->addLayout(form);

    // BMI 实时预览
    auto* previewBox = new QFrame(this);
    previewBox->setObjectName(QStringLiteral("previewBox"));
    previewBox->setStyleSheet(QStringLiteral(
        "QFrame#previewBox { background:#EFF6FF; border:1px solid #BFDBFE; border-radius:8px; }"));
    auto* previewLayout = new QHBoxLayout(previewBox);
    previewLayout->setContentsMargins(12, 8, 12, 8);
    previewLayout->setSpacing(10);

    auto* previewTitle = new QLabel(QStringLiteral("BMI 预览"), previewBox);
    previewTitle->setStyleSheet(QStringLiteral("color:#475569; font-size:12px; border:none;"));

    m_previewBmiLabel = new QLabel(QStringLiteral("—"), previewBox);
    m_previewBmiLabel->setObjectName(QStringLiteral("previewBmiLabel"));
    m_previewBmiLabel->setStyleSheet(QStringLiteral(
        "color:#1D4ED8; font-size:21px; font-weight:700; border:none;"));

    m_previewClassifyLabel = new QLabel(QStringLiteral("—"), previewBox);
    m_previewClassifyLabel->setObjectName(QStringLiteral("previewClassifyLabel"));
    m_previewClassifyLabel->setAlignment(Qt::AlignCenter);
    m_previewClassifyLabel->setFixedHeight(24);
    m_previewClassifyLabel->setMinimumWidth(56);
    m_previewClassifyLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    auto* previewHint = new QLabel(QStringLiteral("随体重 / 身高实时更新"), previewBox);
    previewHint->setStyleSheet(QStringLiteral("color:#64748B; font-size:11px; border:none;"));
    previewHint->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    previewLayout->addWidget(previewTitle);
    previewLayout->addWidget(m_previewBmiLabel);
    previewLayout->addWidget(m_previewClassifyLabel);
    previewLayout->addStretch(1);
    previewLayout->addWidget(previewHint);
    root->addWidget(previewBox);

    // 通用错误提示（如「请填写完整」「保存失败」）
    m_generalError = makeErrorLabel();
    root->addWidget(m_generalError);

    // 底部按钮：取消在左、保存在右
    auto* buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(0, 4, 0, 0);
    buttonRow->setSpacing(10);
    buttonRow->addStretch(1);

    m_btnCancel = new QPushButton(QStringLiteral("取消"), this);
    m_btnCancel->setObjectName(QStringLiteral("btnCancel"));
    m_btnCancel->setFixedSize(92, 34);
    m_btnCancel->setAutoDefault(false);

    m_btnSave = new QPushButton(QStringLiteral("保存"), this);
    m_btnSave->setObjectName(QStringLiteral("btnSave"));
    m_btnSave->setFixedSize(92, 34);
    m_btnSave->setDefault(true);
    // 点击保存时不抢走输入框焦点，避免超限文本在保存前被静默回退成旧值
    m_btnSave->setFocusPolicy(Qt::NoFocus);
    m_btnSave->setStyleSheet(QStringLiteral(
        "QPushButton { background-color:#2563EB; color:#FFFFFF; border:none; border-radius:6px; font-weight:600; }"
        "QPushButton:hover { background-color:#1D4ED8; }"
        "QPushButton:pressed { background-color:#1E40AF; }"));

    buttonRow->addWidget(m_btnCancel);
    buttonRow->addWidget(m_btnSave);
    root->addLayout(buttonRow);

    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_btnSave, &QPushButton::clicked, this, &RecordDialog::onSaveClicked);

    // 输入变化：清掉该字段的错误提示，并刷新预览
    connect(m_dateEdit, &QDateEdit::dateChanged, this, [this] {
        setFieldError(m_dateEdit, m_dateError, QString());
    });
    connect(m_weightSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this] {
        setFieldError(m_weightSpin, m_weightError, QString());
        updatePreview();
    });
    connect(m_heightSpin, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this] {
        setFieldError(m_heightSpin, m_heightError, QString());
        updatePreview();
    });
    connect(m_noteEdit, &QLineEdit::textChanged, this, [this] {
        m_generalError->clear();
        m_generalError->hide();
    });

    // 用户把文本改回合法值时清掉旧错误；输入过程中不提前弹错，点击保存时统一拦截
    connect(m_weightSpin->findChild<QLineEdit*>(), &QLineEdit::textEdited, this, [this](const QString& text) {
        double value = 0.0;
        if (parseSpinText(m_weightSpin, text, &value)
            && value >= m_weightSpin->minimum() && value <= m_weightSpin->maximum())
            setFieldError(m_weightSpin, m_weightError, QString());
    });
    connect(m_heightSpin->findChild<QLineEdit*>(), &QLineEdit::textEdited, this, [this](const QString& text) {
        double value = 0.0;
        if (parseSpinText(m_heightSpin, text, &value)
            && value >= m_heightSpin->minimum() && value <= m_heightSpin->maximum())
            setFieldError(m_heightSpin, m_heightError, QString());
    });
    connect(m_dateEdit->findChild<QLineEdit*>(), &QLineEdit::textEdited, this, [this](const QString& text) {
        const QDate parsed = QDate::fromString(text.trimmed(), m_dateEdit->displayFormat());
        if (parsed.isValid() && parsed <= QDate::currentDate())
            setFieldError(m_dateEdit, m_dateError, QString());
    });

    updatePreview();
}

bool RecordDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (m_calendarView && watched == m_calendarView->viewport()
        && event->type() == QEvent::MouseButtonPress) {
        auto* mouseEvent = static_cast<QMouseEvent*>(event);
        const QModelIndex index = m_calendarView->indexAt(mouseEvent->pos());
        auto* calendar = m_dateEdit->calendarWidget();
        if (index.isValid() && calendar) {
            const QDate firstOfMonth(calendar->yearShown(), calendar->monthShown(), 1);
            const int offset = (firstOfMonth.dayOfWeek() - static_cast<int>(calendar->firstDayOfWeek()) + 7) % 7;
            const QDate clickedDate = firstOfMonth.addDays(-offset + index.row() * 7 + index.column());
            if (clickedDate.isValid() && clickedDate > QDate::currentDate()) {
                setFieldError(m_dateEdit, m_dateError, QStringLiteral("不能录入未来日期"));
                if (QWidget* popup = calendar->window(); popup && popup != this && popup != window())
                    popup->close();
                return true;
            }
        }
    }
    return QDialog::eventFilter(watched, event);
}

QLabel* RecordDialog::makeErrorLabel()
{
    auto* label = new QLabel(this);
    label->setStyleSheet(QStringLiteral("color:#DC2626; font-size:11px;"));
    label->setWordWrap(true);
    label->hide();
    return label;
}

void RecordDialog::setFieldError(QWidget* field, QLabel* errorLabel, const QString& message)
{
    if (message.isEmpty()) {
        errorLabel->clear();
        errorLabel->hide();
        field->setStyleSheet(QString());
        return;
    }
    errorLabel->setText(message);
    errorLabel->show();
    field->setStyleSheet(QStringLiteral(
        "border: 1.5px solid #EB5757; border-radius: 4px; padding: 1px 4px;"));
}

void RecordDialog::clearErrors()
{
    setFieldError(m_dateEdit, m_dateError, QString());
    setFieldError(m_weightSpin, m_weightError, QString());
    setFieldError(m_heightSpin, m_heightError, QString());
    m_generalError->clear();
    m_generalError->hide();
}

void RecordDialog::showError(const QString& message)
{
    clearErrors();
    if (message.contains(QStringLiteral("身高")))
        setFieldError(m_heightSpin, m_heightError, message);
    else if (message.contains(QStringLiteral("体重")))
        setFieldError(m_weightSpin, m_weightError, message);
    else if (message.contains(QStringLiteral("日期")) || message.contains(QStringLiteral("未来")))
        setFieldError(m_dateEdit, m_dateError, message);
    else {
        m_generalError->setText(message);
        m_generalError->show();
    }
}

void RecordDialog::updatePreview()
{
    const double weight = m_weightSpin->value();
    const double height = m_heightSpin->value();
    const double bmi = BmiCalculator::compute(weight, height);
    if (height <= 0.0) {
        m_previewBmiLabel->setText(QStringLiteral("—"));
        m_previewClassifyLabel->hide();
        return;
    }
    m_previewBmiLabel->setText(QString::number(bmi, 'f', 1));
    const QString cls = BmiCalculator::classify(bmi); // 用未四舍五入的原始 BMI 判定
    m_previewClassifyLabel->setText(cls);
    m_previewClassifyLabel->setStyleSheet(capsuleStyle(classifyColor(cls)));
    m_previewClassifyLabel->show();
}

void RecordDialog::setInitialValues(const QDate& date, double weightKg, double heightCm)
{
    m_id = -1;
    setWindowTitle(QStringLiteral("新增记录"));
    clearErrors();
    m_dateEdit->setDate(date.isValid() && date <= QDate::currentDate() ? date : QDate::currentDate());
    m_weightSpin->setValue(weightKg);
    m_heightSpin->setValue(heightCm);
    m_noteEdit->clear();
    updatePreview();
}

void RecordDialog::setEditMode(const Measurement& m)
{
    m_id = m.id;
    setWindowTitle(QStringLiteral("编辑记录"));
    clearErrors();
    m_dateEdit->setDate(m.date.isValid() && m.date <= QDate::currentDate() ? m.date : QDate::currentDate());
    m_weightSpin->setValue(m.weightKg);
    m_heightSpin->setValue(m.heightCm);
    m_noteEdit->setText(m.note);
    updatePreview();
}

Measurement RecordDialog::measurement() const
{
    Measurement m;
    m.id = m_id;
    m.date = m_dateEdit->date();
    m.weightKg = m_weightSpin->value();
    m.heightCm = m_heightSpin->value();
    m.note = m_noteEdit->text().trimmed();
    return m;
}

void RecordDialog::onSaveClicked()
{
    clearErrors();

    // 保存前核对行编辑原始文本：输入框范围外的文本会被控件拒绝编辑，
    // 这里能直接给出就近错误提示并留在对话框，而不是静默回退成旧值后提交
    double raw = 0.0;
    if (parseSpinText(m_weightSpin, m_weightSpin->findChild<QLineEdit*>()->text(), &raw)
        && (raw < m_weightSpin->minimum() || raw > m_weightSpin->maximum())) {
        setFieldError(m_weightSpin, m_weightError, QStringLiteral("体重需在 10–300 kg 之间"));
        m_weightSpin->setFocus();
        return;
    }
    if (parseSpinText(m_heightSpin, m_heightSpin->findChild<QLineEdit*>()->text(), &raw)
        && (raw < m_heightSpin->minimum() || raw > m_heightSpin->maximum())) {
        setFieldError(m_heightSpin, m_heightError, QStringLiteral("身高需在 50–250 cm 之间"));
        m_heightSpin->setFocus();
        return;
    }
    const QDate rawDate = QDate::fromString(m_dateEdit->findChild<QLineEdit*>()->text().trimmed(),
                                            m_dateEdit->displayFormat());
    if (rawDate.isValid() && rawDate > QDate::currentDate()) {
        setFieldError(m_dateEdit, m_dateError, QStringLiteral("不能录入未来日期"));
        m_dateEdit->setFocus();
        return;
    }

    emit saveRequested();
}