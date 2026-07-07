#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QString>
#include <QImage>
#include <QByteArray>
#include <QJsonObject>
#include <QMap>
#include "CanvasWidget.h"
#include "SettingsDialog.h"

class QComboBox;
class QProgressBar;
class QLabel;
class QPushButton;

// 主窗体：对应 aardio main.aardio
// 功能：文件编码 / 划区截图编码 / 图像解码 / 摄像头实时解码 / 大文件分块
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void dragEnterEvent(class QDragEnterEvent* e) override;
    void dropEvent(class QDropEvent* e) override;
    void wheelEvent(class QWheelEvent* e) override;
    void closeEvent(class QCloseEvent* e) override;

private slots:
    void onOpenFile();          // 打开文件编码
    void onScreenshot();        // 划区截图编码
    void onScreenshotDone(const QImage& img);  // 截图完成
    void onDecodeImage();       // 打开图像文件解码
    void onCameraToggle();      // 摄像头开/关
    void onSettings();          // 设置对话框
    void onAbout();             // 关于对话框
    void onEncodeTick();        // 编码定时器回调
    void onDecodeTick();        // 解码定时器回调（摄像头）

private:
    void buildUi();
    void loadSettings();
    void saveSettings();
    int getModeValue() const;
    void startEncodingFile(const QString& filePath);
    void startEncodingBuffer(const QByteArray& data, const QString& displayName);
    void startBigFileEncoding(const QString& filePath);
    void switchToChunk(int idx);
    void stopAll();
    QImage grabEncodedFrame();      // 从编码器取下一帧 BGRA → QImage
    QImage grabCameraFrame();       // 从摄像头取一帧 BGRA → QImage
    void setMode(const QString& m);
    void updateEncodeProgress();
    void handleDecodedStream(int64_t fileId);  // 解码 stream 完成处理
    void reassembleChunks();                    // 大文件分块拼接还原

    // UI
    CanvasWidget* _canvas;
    QComboBox* _modeCombo;
    QProgressBar* _progress;
    QLabel* _encodeLabel;
    QLabel* _decodeLabel;
    QPushButton* _camBtn;

    // 定时器
    QTimer* _encodeTimer = nullptr;
    QTimer* _decodeTimer = nullptr;

    // 状态
    QString _mode = "idle";      // idle/encoding/decoding/testing
    int _encodeMode = 68;
    QString _encodeFilePath;
    AppSettings _settings;
    bool _mirrorFlip = false;
    double _camZoom = 1.0;
    bool _cameraOpen = false;

    // 大文件分块状态（对应 aardio appState.bigFile）
    struct BigFile {
        bool active = false;
        QString filePath;
        QString fileName;
        qint64 fileSize = 0;
        int totalChunks = 0;
        int currentIdx = -1;
        int chunkFrameCount = 0;
        int encodeIdBase = 0;
        QByteArray manifestBuffer;
    } _bigFile;

    // 编码帧统计
    int _encodeFrameCount = 0;

    // C3 修复：接收端大文件分块解码状态（独立于发送端 _bigFile，参考 aardio decodeState）
    // 原 bug：handleDecodedStream 用 _bigFile.active 判断大文件模式，但接收端 _bigFile.active 永远为 false
    struct DecodeState {
        bool active = false;          // 收到 manifest 后置 true
        QJsonObject manifest;         // 已解析的 manifest
        QMap<int, QString> chunks;    // 已完成的 chunk: chunkIdx -> tempPath
        QString tempDir;              // 临时目录
        int encodeIdBase = 0;         // 从 manifest 的 encode_id_base 字段读取
        int totalChunks = 0;          // 从 manifest 的 chunk_count 字段读取
        QString originalName;         // 从 manifest 的 filename 字段读取
    } _decodeState;
};

#endif // MAINWINDOW_H
