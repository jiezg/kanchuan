#include "SettingsDialog.h"

#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QAbstractButton>
#include <QVBoxLayout>
#include <QLabel>

SettingsDialog::SettingsDialog(const AppSettings& s, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("设置");

    auto form = new QFormLayout;

    _frameRate = new QSpinBox;
    _frameRate->setRange(5, 20);
    _frameRate->setValue(s.frameRate);
    _frameRate->setSuffix(" fps");
    form->addRow("编码帧率 (5-20):", _frameRate);

    _redundancy = new QDoubleSpinBox;
    _redundancy->setRange(1.2, 8.1);
    _redundancy->setSingleStep(0.1);
    _redundancy->setValue(s.redundancy);
    _redundancy->setSuffix(" x");
    form->addRow("冗余倍数 (1.2-8.1):", _redundancy);

    _chunkSizeMB = new QSpinBox;
    _chunkSizeMB->setRange(1, 100);
    _chunkSizeMB->setValue(s.chunkSizeMB);
    _chunkSizeMB->setSuffix(" MB");
    form->addRow("单块大小 (大文件分块):", _chunkSizeMB);

    auto note = new QLabel(
        "说明：\n"
        "  - 帧率：编码输出帧率，越高传输越快但占用 CPU 越多\n"
        "  - 冗余：冗余帧倍数，越高解码越稳但传输时间越长\n"
        "  - 单块：大文件分块大小，最多 7 块（wirehair 限制）");
    note->setWordWrap(true);

    // 按钮组：确定 / 取消 / 重置（对应 aardio btnOk/btnCancel/btnReset）
    auto btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Reset);
    connect(btns, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);
    // 重置按钮：恢复为默认值（帧率=10/冗余=2.0/单块=10，与 aardio 一致）
    connect(btns, &QDialogButtonBox::clicked, this, [this](QAbstractButton* button) {
        if (qobject_cast<QDialogButtonBox*>(sender())->buttonRole(button) == QDialogButtonBox::ResetRole) {
            _frameRate->setValue(10);
            _redundancy->setValue(2.0);
            _chunkSizeMB->setValue(10);
        }
    });

    auto layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(btns);
}

AppSettings SettingsDialog::values() const
{
    AppSettings s;
    s.frameRate = _frameRate->value();
    s.redundancy = _redundancy->value();
    s.chunkSizeMB = _chunkSizeMB->value();
    return s;
}
