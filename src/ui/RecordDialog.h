#pragma once

#include <QDate>
#include <QDialog>

#include "data/Measurement.h"

class QDateEdit;
class QDoubleSpinBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;

// 录入/编辑记录对话框（说明书 §7.2 / §8.1）
// 只负责收集输入与实时预览 BMI，不直接访问 DAO；校验与写库由 MainWindow 处理。
class RecordDialog : public QDialog {
    Q_OBJECT
public:
    explicit RecordDialog(QWidget* parent = nullptr);

    // 新增模式初始值：日期 / 体重 / 身高
    void setInitialValues(const QDate& date, double weightKg, double heightCm);
    // 编辑模式：标题改为「编辑记录」并回填整条记录
    void setEditMode(const Measurement& m);
    // 收集当前输入（备注去掉首尾空白）
    Measurement measurement() const;
    // 校验失败时就近标红并显示错误原文，对话框保持打开
    void showError(const QString& message);
    void clearErrors();

signals:
    void saveRequested(); // 点击保存：由 MainWindow 校验并写库

protected:
    // 拦截日历中点到未来日期的点击（日期上限已禁用这些日期），给出就近提示
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onSaveClicked();
    void updatePreview();

private:
    void setFieldError(QWidget* field, QLabel* errorLabel, const QString& message);
    QLabel* makeErrorLabel();

    QDateEdit* m_dateEdit = nullptr;
    QDoubleSpinBox* m_weightSpin = nullptr;
    QDoubleSpinBox* m_heightSpin = nullptr;
    QLineEdit* m_noteEdit = nullptr;
    QLabel* m_previewBmiLabel = nullptr;
    QLabel* m_previewClassifyLabel = nullptr;
    QLabel* m_dateError = nullptr;
    QLabel* m_weightError = nullptr;
    QLabel* m_heightError = nullptr;
    QLabel* m_generalError = nullptr;
    QPushButton* m_btnSave = nullptr;
    QPushButton* m_btnCancel = nullptr;
    QTableView* m_calendarView = nullptr;
    int m_id = -1;
};