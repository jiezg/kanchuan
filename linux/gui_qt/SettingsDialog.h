#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

// 应用设置（对应 aardio appState.settings）
// 持久化为 JSON：config/settings.json
struct AppSettings {
    int frameRate = 15;        // 编码帧率 5-20 fps
    double redundancy = 2.0;   // 冗余倍数 1.2-8.1x
    int chunkSizeMB = 10;      // 单块大小（MB）
};

class QSpinBox;
class QDoubleSpinBox;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const AppSettings& s, QWidget* parent = nullptr);
    AppSettings values() const;

private:
    QSpinBox* _frameRate;
    QDoubleSpinBox* _redundancy;
    QSpinBox* _chunkSizeMB;
};

#endif // SETTINGSDIALOG_H
