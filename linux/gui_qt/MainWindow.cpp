/* MainWindow.cpp - cimbar Qt 主窗体实现
 * 对应 aardio_code/main.aardio（1522 行）的全部业务逻辑
 * 移植说明：测试模式（testArmed 编解码闭环）首版未移植，降低复杂度
 */
#include "MainWindow.h"
#include "cimbar_api.h"
#include "cimbar_dll.h"

#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QFileDialog>
#include <QComboBox>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTimer>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCryptographicHash>
#include <QDateTime>
#include <QSettings>
#include <QRubberBand>
#include <QMouseEvent>
#include <QPainter>
#include <QImage>
#include <QBuffer>
#include <QMessageBox>
#include <QEventLoop>
#include <QKeyEvent>
#include <algorithm>
#include <cmath>
#include <ctime>

// 缩放档位（对应 aardio ZOOM_LEVELS）
static const double ZOOM_LEVELS[] = {1.0, 1.25, 1.5, 1.75, 2.0};

// ===== 截图选区遮罩窗口 =====
// 全屏透明遮罩 + QRubberBand 选区，替代 aardio mouse.screenArea
// C1 修复：不依赖 destroyed 信号（栈对象 close() 不触发），改为直接调 loop->quit()
class ScreenRegionSelector : public QWidget {
public:
    explicit ScreenRegionSelector(QScreen* screen, QWidget* parent = nullptr)
        : QWidget(parent), _screen(screen), _loop(nullptr)
    {
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
        setAttribute(Qt::WA_TranslucentBackground);
        setCursor(Qt::CrossCursor);
        const QRect g = screen->geometry();
        setGeometry(g);
        _rubber = new QRubberBand(QRubberBand::Rectangle, this);
    }
    QRect selectedRect() const { return _selected; }
    // 设置模态 EventLoop，选区完成/取消时直接退出
    void setLoop(QEventLoop* loop) { _loop = loop; }
protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            _origin = e->pos();
            _rubber->setGeometry(QRect(_origin, QSize()));
            _rubber->show();
        }
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (e->buttons() & Qt::LeftButton)
            _rubber->setGeometry(QRect(_origin, e->pos()).normalized());
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            _selected = _rubber->geometry();
            _rubber->hide();
            if (_loop) _loop->quit();  // C1 修复：直接退出模态循环
            close();
        }
    }
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Escape) {
            _selected = QRect();
            if (_loop) _loop->quit();  // C1 修复：ESC 同样退出
            close();
        }
    }
    void paintEvent(QPaintEvent*) override {
        // 半透明遮罩，选区外区域变暗
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        p.fillRect(rect(), QColor(0, 0, 0, 80));
    }
private:
    QScreen* _screen;
    QPoint _origin;
    QRect _selected;
    QRubberBand* _rubber;
    QEventLoop* _loop;  // C1 修复：直接持有 loop 指针，事件处理中调用 quit()
};

// ===== MainWindow 实现 =====

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("看穿"));
    resize(650, 753);
    setAcceptDrops(true);

    buildUi();
    loadSettings();

    // 定时器
    _encodeTimer = new QTimer(this);
    _encodeTimer->setTimerType(Qt::PreciseTimer);
    connect(_encodeTimer, &QTimer::timeout, this, &MainWindow::onEncodeTick);

    _decodeTimer = new QTimer(this);
    _decodeTimer->setTimerType(Qt::PreciseTimer);
    connect(_decodeTimer, &QTimer::timeout, this, &MainWindow::onDecodeTick);

    _encodeLabel->setText(QStringLiteral("试试拖放一个文件!"));
}

void MainWindow::buildUi()
{
    auto* central = new QWidget(this);
    setCentralWidget(central);

    // 顶部工具栏（对应 aardio groupbox1/2/3）
    auto* topBar = new QHBoxLayout();
    auto* btnOpen = new QPushButton(QStringLiteral("打开文件"), central);
    auto* btnShot = new QPushButton(QStringLiteral("划区截图"), central);
    auto* btnDecode = new QPushButton(QStringLiteral("图像解码"), central);
    _modeCombo = new QComboBox(central);
    _modeCombo->addItems({QStringLiteral("B"), QStringLiteral("Bu"),
                          QStringLiteral("Bm"), QStringLiteral("4C")});
    _modeCombo->setCurrentIndex(0);  // 默认 B
    auto* btnSettings = new QPushButton(QStringLiteral("设置"), central);
    _camBtn = new QPushButton(QStringLiteral("摄像头"), central);
    auto* btnAbout = new QPushButton(QStringLiteral("关于"), central);

    topBar->addWidget(btnOpen);
    topBar->addWidget(btnShot);
    topBar->addStretch();
    topBar->addWidget(btnDecode);
    topBar->addWidget(_camBtn);      // 摄像头移到图像解码后
    topBar->addStretch();
    topBar->addWidget(_modeCombo);
    topBar->addWidget(btnSettings);
    topBar->addWidget(btnAbout);     // 关于按钮在设置后

    connect(btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenFile);
    connect(btnShot, &QPushButton::clicked, this, &MainWindow::onScreenshot);
    connect(btnDecode, &QPushButton::clicked, this, &MainWindow::onDecodeImage);
    connect(btnSettings, &QPushButton::clicked, this, &MainWindow::onSettings);
    connect(_camBtn, &QPushButton::clicked, this, &MainWindow::onCameraToggle);
    connect(btnAbout, &QPushButton::clicked, this, &MainWindow::onAbout);

    // 画布
    _canvas = new CanvasWidget(central);

    // 进度条
    _progress = new QProgressBar(central);
    _progress->setRange(0, 100);
    _progress->setValue(0);

    // 状态标签
    _encodeLabel = new QLabel(central);
    _decodeLabel = new QLabel(central);
    auto* statusLayout = new QHBoxLayout();
    statusLayout->addWidget(_encodeLabel, 1);
    statusLayout->addWidget(_decodeLabel, 1);

    // 主布局
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->addLayout(topBar);
    mainLayout->addLayout(statusLayout);
    mainLayout->addWidget(_progress);
    mainLayout->addWidget(_canvas, 1);
    mainLayout->setContentsMargins(10, 6, 10, 10);
}

// 设置持久化：config/settings.json（对应 aardio loadSettings/saveSettings）
void MainWindow::loadSettings()
{
    QString path = QDir("config").absoluteFilePath("settings.json");
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return;
    QJsonObject o = doc.object();
    if (o.contains("frameRate"))
        _settings.frameRate = qBound(5, o.value("frameRate").toInt(), 20);
    if (o.contains("redundancy"))
        _settings.redundancy = qBound(1.2, o.value("redundancy").toDouble(), 8.1);
    if (o.contains("chunkSizeMB"))
        _settings.chunkSizeMB = qBound(1, o.value("chunkSizeMB").toInt(), 100);
}

void MainWindow::saveSettings()
{
    QDir().mkpath("config");
    QJsonObject o;
    o["frameRate"] = _settings.frameRate;
    o["redundancy"] = _settings.redundancy;
    o["chunkSizeMB"] = _settings.chunkSizeMB;
    QFile f(QDir("config").absoluteFilePath("settings.json"));
    if (f.open(QIODevice::WriteOnly))
        f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

int MainWindow::getModeValue() const
{
    return cimbar::modeFromName(_modeCombo->currentText().toUtf8().constData());
}

void MainWindow::setMode(const QString& m)
{
    _mode = m;
    _canvas->setMode(m);
}

// ===== 文件编码 =====
void MainWindow::onOpenFile()
{
    QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择文件"));
    if (path.isEmpty()) return;
    startEncodingFile(path);
}

void MainWindow::startEncodingFile(const QString& filePath)
{
    // 大文件自动走分块编码（对应 aardio startEncoding 第 620-626 行）
    QFileInfo fi(filePath);
    qint64 fileSize = fi.size();
    if (fileSize >= (qint64)_settings.chunkSizeMB * 1024 * 1024) {
        startBigFileEncoding(filePath);
        return;
    }

    stopAll();
    int mode = getModeValue();
    _encodeMode = mode;
    _encodeFilePath = filePath;

    QByteArray fp = filePath.toUtf8();
    int ok = cimbar_encode_file(fp.constData(), mode, 16);
    if (ok != 0) {
        _encodeLabel->setText(QStringLiteral("编码失败！请检查文件路径和格式。"));
        return;
    }
    setMode("encoding");
    _encodeLabel->setText(QStringLiteral("正在编码..."));
    _progress->setValue(0);
    _encodeFrameCount = 0;

    int interval = std::max(1000 / _settings.frameRate, 30);
    _encodeTimer->start(interval);
}

void MainWindow::startEncodingBuffer(const QByteArray& data, const QString& displayName)
{
    stopAll();
    int mode = getModeValue();
    _encodeMode = mode;
    _encodeFilePath = displayName;

    QByteArray nm = displayName.toUtf8();
    int ok = cimbar_encode_buffer(reinterpret_cast<const unsigned char*>(data.constData()),
                                  data.size(), nm.constData(), mode, 16);
    if (ok != 0) {
        _encodeLabel->setText(QStringLiteral("编码失败！"));
        return;
    }
    setMode("encoding");
    _encodeLabel->setText(QStringLiteral("正在编码..."));
    _progress->setValue(0);
    _encodeFrameCount = 0;

    int interval = std::max(1000 / _settings.frameRate, 30);
    _encodeTimer->start(interval);
}

// ===== 划区截图编码 =====
void MainWindow::onScreenshot()
{
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) return;

    // 隐藏主窗，避免截到自身（对应 aardio win.delay(100)）
    hide();
    QGuiApplication::processEvents();
    QTimer::singleShot(150, this, [this, screen]() {
        // 全屏截图
        QPixmap full = screen->grabWindow(0);
        // 选区
        ScreenRegionSelector sel(screen);
        sel.show();
        // 进入模态等待选区完成（C1 修复：selector 直接持有 loop 指针，事件中调 quit()）
        QEventLoop loop;
        sel.setLoop(&loop);
        loop.exec();
        show();

        QRect r = sel.selectedRect();
        if (r.isNull() || r.width() < 10 || r.height() < 10) return;

        QPixmap cropped = full.copy(r);
        // 转 PNG buffer（对应 aardio onBufferReady 回调 pngBuffer）
        QByteArray pngData;
        QBuffer buf(&pngData);
        buf.open(QIODevice::WriteOnly);
        cropped.save(&buf, "PNG");

        QString name = QDateTime::currentDateTime().toString("snapshot-yyyyMMddHHmmss.png");
        onScreenshotDone(cropped.toImage());
        startEncodingBuffer(pngData, name);
    });
}

void MainWindow::onScreenshotDone(const QImage&)
{
    // 截图已通过 startEncodingBuffer 处理，此处仅作钩子
}

// ===== 大文件分块编码 =====
// 对应 aardio startBigFileEncoding（441-615 行）+ switchToChunk（386-438 行）

// 工具：从文件名提取 basename（去除最后一个后缀）
static QString getBasename(const QString& fileName) {
    int idx = fileName.lastIndexOf('.');
    return idx > 0 ? fileName.left(idx) : fileName;
}

// 工具：生成 chunk 文件名 <basename>.part<NN>.bin
static QString getChunkFileName(const QString& basename, int chunkIdx, int chunkCount) {
    int width = chunkCount < 100 ? 2 : 3;
    return basename + QStringLiteral(".part") +
           QString("%1").arg(chunkIdx, width, 10, QChar('0')) +
           QStringLiteral(".bin");
}

// 工具：读取文件指定偏移和大小的数据块
static QByteArray readFileChunk(const QString& path, qint64 offset, qint64 size) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QByteArray();
    if (!f.seek(offset)) { f.close(); return QByteArray(); }
    return f.read(size);
}

// 工具：流式计算文件 SHA-256（返回小写 hex）
static QString fileSha256(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QString();
    QCryptographicHash h(QCryptographicHash::Sha256);
    const qint64 bufSize = 1024 * 1024;
    while (!f.atEnd()) {
        QByteArray chunk = f.read(bufSize);
        if (chunk.isEmpty()) break;
        h.addData(chunk);
    }
    return QString::fromLatin1(h.result().toHex());
}

// 工具：计算内存数据 SHA-256
static QByteArray bufferSha256(const QByteArray& data) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(data);
    return h.result();
}

void MainWindow::startBigFileEncoding(const QString& filePath)
{
    stopAll();
    int mode = getModeValue();
    _encodeMode = mode;

    QFileInfo fi(filePath);
    qint64 fileSize = fi.size();
    if (fileSize <= 0) {
        _encodeLabel->setText(QStringLiteral("无法读取文件大小！"));
        return;
    }
    QString fileName = fi.fileName();
    qint64 chunkSize = (qint64)_settings.chunkSizeMB * 1024 * 1024;
    int chunkCount = (int)std::ceil((double)fileSize / chunkSize);

    if (chunkCount > cimbar::MAX_CHUNKS) {
        _encodeLabel->setText(QStringLiteral("文件过大！最多支持 %1 个数据块（当前 %2 块）")
                              .arg(cimbar::MAX_CHUNKS).arg(chunkCount));
        return;
    }

    // encode_id_base：取时间戳低 7 位（与 wirehair 7-bit 对齐）
    int encodeIdBase = (int)(time(nullptr) & 0x7F);
    if (encodeIdBase + chunkCount > 127) {
        _encodeLabel->setText(QStringLiteral("文件过大或会话冲突！base=%1, chunks=%2, 上限 127")
                              .arg(encodeIdBase).arg(chunkCount));
        return;
    }

    _encodeLabel->setText(QStringLiteral("正在计算 SHA-256 校验值..."));

    // 整文件 SHA-256
    QString totalSha256 = fileSha256(filePath);

    // 逐块计算 SHA-256 + 生成 manifest
    QJsonArray chunkInfos;
    for (int i = 0; i < chunkCount; ++i) {
        qint64 offset = (qint64)i * chunkSize;
        qint64 readSize = std::min(chunkSize, fileSize - offset);
        QByteArray chunkData = readFileChunk(filePath, offset, readSize);
        QString chunkSha = chunkData.isEmpty() ? QString() :
                           QString::fromLatin1(bufferSha256(chunkData).toHex());
        QJsonObject ci;
        ci["index"] = i;
        ci["size"] = (qint64)readSize;
        ci["sha256"] = chunkSha;
        chunkInfos.append(ci);
        _progress->setValue((i + 1) * 30 / chunkCount);
        _encodeLabel->setText(QStringLiteral("计算校验值... %1/%2").arg(i + 1).arg(chunkCount));
        QGuiApplication::processEvents();
    }

    // 生成 manifest JSON（cimbar-bigfile 兼容格式）
    QJsonObject manifest;
    manifest["version"] = 1;
    manifest["tool"] = "cimbar-bigfile";
    manifest["filename"] = fileName;
    manifest["total_size"] = fileSize;
    manifest["sha256"] = totalSha256;
    manifest["chunk_size"] = chunkSize;
    manifest["chunk_count"] = chunkCount;
    manifest["encode_id_base"] = encodeIdBase;
    manifest["chunks"] = chunkInfos;
    _bigFile.manifestBuffer = QJsonDocument(manifest).toJson(QJsonDocument::Compact);

    // 初始化大文件状态
    _bigFile.active = true;
    _bigFile.filePath = filePath;
    _bigFile.fileName = fileName;
    _bigFile.fileSize = fileSize;
    _bigFile.totalChunks = chunkCount;
    _bigFile.currentIdx = -1;
    _bigFile.chunkFrameCount = 0;
    _bigFile.encodeIdBase = encodeIdBase;

    // 从 manifest 开始编码
    switchToChunk(0);

    setMode("encoding");
    _encodeFilePath = filePath;
    _encodeLabel->setText(QStringLiteral("大文件编码中... 共 %1 块").arg(chunkCount));
    _progress->setValue(0);

    int interval = std::max(1000 / _settings.frameRate, 30);
    _encodeTimer->start(interval);
}

// 切换到指定 chunk（对应 aardio switchToChunk 386-438 行）
// idx=0: manifest, idx=1..N: 数据 chunk 0..N-1
void MainWindow::switchToChunk(int idx)
{
    if (!_bigFile.active) return;

    // 切换前保存当前 stream（currentIdx >= 0 表示有活跃 encoder）
    if (_bigFile.currentIdx >= 0) {
        int curEncodeId = _bigFile.encodeIdBase + _bigFile.currentIdx;
        cimbar_encode_save_stream(curEncodeId);
    }

    if (idx == 0) {
        // manifest：encode_id = encodeIdBase
        int encodeId = _bigFile.encodeIdBase;
        int restored = cimbar_encode_restore_stream(encodeId);
        if (restored != 0) {
            // 缓存未命中：用 manifestBuffer 创建新 encoder
            cimbar_encode_buffer_ex(
                reinterpret_cast<const unsigned char*>(_bigFile.manifestBuffer.constData()),
                _bigFile.manifestBuffer.size(),
                "manifest.json", _encodeMode, 16, encodeId);
        }
    } else {
        int chunkIdx = idx - 1;
        if (chunkIdx >= _bigFile.totalChunks) return;
        int encodeId = _bigFile.encodeIdBase + idx;
        int restored = cimbar_encode_restore_stream(encodeId);
        if (restored != 0) {
            // 缓存未命中：读取文件块
            qint64 chunkSize = (qint64)_settings.chunkSizeMB * 1024 * 1024;
            qint64 offset = (qint64)chunkIdx * chunkSize;
            qint64 readSize = std::min(chunkSize, _bigFile.fileSize - offset);
            QByteArray chunkData = readFileChunk(_bigFile.filePath, offset, readSize);
            if (chunkData.isEmpty()) {
                _encodeLabel->setText(QStringLiteral("读取文件块失败！"));
                return;
            }
            QString baseName = getBasename(_bigFile.fileName);
            QString chunkName = getChunkFileName(baseName, chunkIdx, _bigFile.totalChunks);
            QByteArray cn = chunkName.toUtf8();
            cimbar_encode_buffer_ex(
                reinterpret_cast<const unsigned char*>(chunkData.constData()),
                chunkData.size(), cn.constData(), _encodeMode, 16, encodeId);
        }
    }
    _bigFile.currentIdx = idx;
    _bigFile.chunkFrameCount = 0;
}

// ===== 编码定时器回调 =====
// 对应 aardio 第 562-614 行（大文件）+ 672-709 行（单文件）
void MainWindow::onEncodeTick()
{
    if (_mode != "encoding") return;

    int n = cimbar_encode_next_frame();
    if (n <= 0) {
        // 帧耗尽：大文件模式重新编码当前 chunk，单文件模式停止
        if (_bigFile.active) {
            switchToChunk(_bigFile.currentIdx);
            return;
        }
        stopAll();
        _encodeLabel->setText(QStringLiteral("编码完成。"));
        return;
    }

    QImage img = grabEncodedFrame();
    if (!img.isNull()) {
        _canvas->setFrame(img);
        _canvas->update();
    }
    _encodeFrameCount = n;
    updateEncodeProgress();
}

void MainWindow::updateEncodeProgress()
{
    int rec, cur, req, gen;
    if (cimbar_encode_get_info(&rec, &cur, &req, &gen) != 0 || rec <= 0) return;

    if (_bigFile.active) {
        // 大文件模式：threshold = ceil(recommended * redundancy / 4.0)
        _bigFile.chunkFrameCount++;
        int threshold = std::max(1, (int)std::ceil(rec * _settings.redundancy / 4.0));
        // manifest 至少 5 帧确保解码器抓帧
        if (_bigFile.currentIdx == 0 && threshold < 5) threshold = 5;

        int chunkProgress = threshold > 0 ? _bigFile.chunkFrameCount * 100 / threshold : 0;
        int overall = std::min((_bigFile.currentIdx * 100 + chunkProgress) / (_bigFile.totalChunks + 1), 100);
        _progress->setValue(overall);

        QString chunkLabel = (_bigFile.currentIdx == 0) ? QStringLiteral("清单") :
                             QStringLiteral("块 %1/%2").arg(_bigFile.currentIdx).arg(_bigFile.totalChunks);
        _encodeLabel->setText(QStringLiteral("编码中 %1 帧:%2/%3 进度:%4%")
                              .arg(chunkLabel).arg(_bigFile.chunkFrameCount).arg(threshold).arg(overall));

        // 当前 chunk 播完一轮 → 切换下一个
        if (threshold > 0 && _bigFile.chunkFrameCount >= threshold) {
            int nextIdx = (_bigFile.currentIdx + 1) % (_bigFile.totalChunks + 1);
            switchToChunk(nextIdx);
        }
    } else {
        // 单文件模式：进度 = displayFrame * 100 / recommended
        int displayFrame = cur > 0 ? cur : _encodeFrameCount;
        int pct = rec > 0 ? displayFrame * 100 / rec : 0;
        _progress->setValue(std::min(pct, 100));
        _encodeLabel->setText(QStringLiteral("编码中 帧:%1/%2 [%3x]")
                              .arg(displayFrame).arg(rec).arg(_settings.redundancy));
    }
}

// ===== 帧抓取 =====
QImage MainWindow::grabEncodedFrame()
{
    int size = cimbar_encode_get_frame_size();
    if (size <= 0) return QImage();
    int w = cimbar_encode_get_frame_width();
    int h = cimbar_encode_get_frame_height();
    if (w <= 0 || h <= 0) return QImage();

    // cimbar BGRA 字节序 = Blue/Green/Red/Alpha
    // QImage::Format_ARGB32 小端内存序 = BGRA，可直接包装
    QByteArray buf;
    buf.resize(w * h * 4);
    int copied = cimbar_encode_copy_frame_bgra(
        reinterpret_cast<unsigned char*>(buf.data()), buf.size());
    if (copied <= 0) return QImage();

    QImage img(reinterpret_cast<const uchar*>(buf.constData()), w, h, w * 4, QImage::Format_ARGB32);
    return img.copy();  // 深拷贝，脱离 buf 生命周期
}

QImage MainWindow::grabCameraFrame()
{
    int w = cimbar_cam_get_width();
    int h = cimbar_cam_get_height();
    if (w <= 0 || h <= 0) return QImage();

    QByteArray buf;
    buf.resize(w * h * 4);
    int copied = cimbar_cam_grab_bgra(
        reinterpret_cast<unsigned char*>(buf.data()), buf.size());
    if (copied <= 0) return QImage();

    QImage img(reinterpret_cast<const uchar*>(buf.constData()), w, h, w * 4, QImage::Format_ARGB32);
    return img.copy();
}

// ===== 图像文件解码 =====
void MainWindow::onDecodeImage()
{
    QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择图像"));
    if (path.isEmpty()) return;

    stopAll();
    int mode = getModeValue();
    QByteArray fp = path.toUtf8();
    int64_t fileId = cimbar_decode_image(fp.constData(), mode);
    if (fileId > 0) {
        handleDecodedStream(fileId);
    } else {
        _decodeLabel->setText(QStringLiteral("解码失败或需要更多帧。"));
    }
}

// ===== 摄像头实时解码 =====
void MainWindow::onCameraToggle()
{
    if (_cameraOpen) {
        // 关闭
        _decodeTimer->stop();
        cimbar_cam_close();
        _cameraOpen = false;
        _camBtn->setText(QStringLiteral("摄像头"));
        if (_mode == "decoding") setMode("idle");
        return;
    }

    stopAll();
    int mode = getModeValue();
    if (cimbar_decode_configure(mode) != 0) {
        _decodeLabel->setText(QStringLiteral("解码配置失败！"));
        return;
    }
    if (cimbar_cam_open(0) != 0) {
        _decodeLabel->setText(QStringLiteral("无法打开摄像头！"));
        return;
    }
    _cameraOpen = true;
    _camBtn->setText(QStringLiteral("关闭摄像头"));
    setMode("decoding");
    _decodeLabel->setText(QStringLiteral("摄像头已启动，正在解码..."));
    _progress->setValue(0);
    _decodeTimer->start(100);
}

// 解码定时器回调（对应 aardio decodeOneFrame 1233-1353 行）
void MainWindow::onDecodeTick()
{
    if (_mode != "decoding") return;

    QImage frame = grabCameraFrame();
    if (frame.isNull()) return;
    _canvas->setFrame(frame);

    // camZoom > 1 时裁剪居中正方形（对应 aardio 1247-1273 行）
    QImage decodeImg = frame;
    if (_camZoom > 1.0) {
        int bmpW = frame.width(), bmpH = frame.height();
        int side = std::min(bmpW, bmpH);
        int srcX = (bmpW - side) / 2, srcY = (bmpH - side) / 2;
        int srcSide = (int)std::floor(side / _camZoom);
        if (srcSide < 10) srcSide = 10;
        if (srcSide > side) srcSide = side;
        int srcCX = srcX + side / 2, srcCY = srcY + side / 2;
        int srcLeft = std::max(srcCX - srcSide / 2, 0);
        int srcTop = std::max(srcCY - srcSide / 2, 0);
        if (srcLeft + srcSide > bmpW) srcLeft = bmpW - srcSide;
        if (srcTop + srcSide > bmpH) srcTop = bmpH - srcSide;
        decodeImg = frame.copy(srcLeft, srcTop, srcSide, srcSide);
    }

    // 解码：scan_extract + fountain
    // C2 修复：grabCameraFrame 返回 Format_ARGB32（小端 x86_64 内存为 BGRA），
    // 直接传 FORMAT_RGBA 给 DLL 会导致 R/B 通道互换。转为 Format_RGBA8888（真正 RGBA 内存）。
    QImage rgbaImg = decodeImg.convertToFormat(QImage::Format_RGBA8888);
    int bufsize = cimbar_decode_get_bufsize();
    QByteArray buf;
    buf.resize(bufsize);
    int bytesDecoded = cimbar_decode_scan_extract(
        rgbaImg.constBits(), rgbaImg.width(), rgbaImg.height(),
        cimbar::FORMAT_RGBA,
        reinterpret_cast<unsigned char*>(buf.data()), bufsize);
    if (bytesDecoded > 0) {
        int64_t fileId = cimbar_decode_fountain(
            reinterpret_cast<const unsigned char*>(buf.constData()), bytesDecoded);
        if (fileId > 0) {
            handleDecodedStream(fileId);
        }
    }

    // 更新进度显示
    int progress = 0;
    int numStreams = cimbar_decode_get_num_streams();
    if (numStreams > 0) {
        progress = cimbar_decode_get_stream_progress(0);
    }
    _progress->setValue(progress);

    int scanResult = cimbar_decode_get_scan_result();
    _canvas->setScanResult(scanResult);
    _canvas->update();

    if (scanResult == 1)
        _decodeLabel->setText(QStringLiteral("解码中... 进度:%1%").arg(progress));
    else if (scanResult == 2)
        _decodeLabel->setText(QStringLiteral("解码中... 进度:%1% 请调整距离或对焦").arg(progress));
    else
        _decodeLabel->setText(QStringLiteral("对齐锚点中... 进度:%1%").arg(progress));
}

// ===== 解码完成处理 =====
// C3 修复：接收端独立的大文件分块状态机（参考 aardio handleDecodedStream 787-862 行）
// 原 bug：用发送端 _bigFile.active 判断大文件模式，接收端永远为 false
// 修复：用接收端独立的 _decodeState，通过文件名判断是否为 manifest.json
void MainWindow::handleDecodedStream(int64_t fileId)
{
    // 从 fileId 低 7 位提取 encode_id（与 FountainMetadata::encode_id 一致）
    int encodeId = (int)(fileId & 0x7F);

    // 获取文件名，用于判断是 manifest 还是数据 chunk
    char filename[512] = {0};
    int fnlen = cimbar_decode_get_filename((uint32_t)fileId, filename, sizeof(filename));
    QString decodedName = (fnlen > 0) ? QString::fromUtf8(filename, fnlen) : QString();

    // 判断是否为 manifest（文件名为 manifest.json）
    bool isManifest = (decodedName == QStringLiteral("manifest.json"));

    if (isManifest) {
        // C3 修复：接收端收到 manifest，解析并初始化 _decodeState
        int decBufSize = cimbar_decode_get_decompress_bufsize();
        // manifest 通常较小，但用 expectedSize 估算更安全
        unsigned manifestSize = cimbar_decode_get_filesize((uint32_t)fileId);
        int bufSize = std::max(decBufSize, (int)manifestSize * 4 + 1024);
        QByteArray decBuf;
        decBuf.resize(bufSize);
        int bytesRead = cimbar_decode_decompress_read((uint32_t)fileId,
            reinterpret_cast<unsigned char*>(decBuf.data()), bufSize);
        if (bytesRead <= 0) {
            _decodeLabel->setText(QStringLiteral("清单解码失败！"));
            return;
        }

        // 解析 manifest JSON
        // C3 修复：fromJson 第二参数是 QJsonParseError*，不是长度；
        // 用前 bytesRead 字节构造临时 QByteArray 限制解析范围
        QJsonDocument doc = QJsonDocument::fromJson(QByteArray(decBuf.constData(), bytesRead));
        if (!doc.isObject()) {
            _decodeLabel->setText(QStringLiteral("清单格式错误！"));
            return;
        }
        _decodeState.manifest = doc.object();
        _decodeState.active = true;
        _decodeState.encodeIdBase = _decodeState.manifest.value("encode_id_base").toInt();
        _decodeState.totalChunks = _decodeState.manifest.value("chunk_count").toInt();
        _decodeState.originalName = _decodeState.manifest.value("filename").toString();
        _decodeState.chunks.clear();
        // 创建临时目录
        _decodeState.tempDir = QDir::tempPath() + QStringLiteral("/cimbar_chunks_%1")
                               .arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"));
        QDir().mkpath(_decodeState.tempDir);

        _decodeLabel->setText(QStringLiteral("已收到清单，共 %1 块，等待接收数据...")
                              .arg(_decodeState.totalChunks));
        return;
    }

    // 非 manifest：单文件或数据 chunk
    if (_decodeState.active) {
        // C3 修复：大文件分块模式，处理数据 chunk
        // 编码端 switchToChunk: manifest=encodeIdBase, chunk i=encodeIdBase+1+i
        int chunkIdx = encodeId - _decodeState.encodeIdBase - 1;
        if (chunkIdx < 0 || chunkIdx >= _decodeState.totalChunks) {
            // 范围外：可能是重复的 manifest 或噪声，忽略
            return;
        }

        // 保存 chunk 到临时文件
        QString baseName = getBasename(_decodeState.originalName);
        QString chunkName = getChunkFileName(baseName, chunkIdx, _decodeState.totalChunks);
        QString tempPath = _decodeState.tempDir + "/" + chunkName;

        // 用 decompress_read 取出原始数据
        int decBufSize = cimbar_decode_get_decompress_bufsize();
        // 从 manifest 获取该 chunk 的预期大小
        QJsonArray chunkInfos = _decodeState.manifest.value("chunks").toArray();
        qint64 expectedSize = 0;
        if (chunkIdx < chunkInfos.size()) {
            expectedSize = chunkInfos.at(chunkIdx).toObject().value("size").toInt();
        }
        int bufSize = (expectedSize > 0) ? std::max(decBufSize, (int)expectedSize + 1024) : decBufSize;
        QByteArray decBuf;
        decBuf.resize(bufSize);
        int bytesRead = cimbar_decode_decompress_read((uint32_t)fileId,
            reinterpret_cast<unsigned char*>(decBuf.data()), bufSize);
        if (bytesRead > 0) {
            QFile f(tempPath);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(decBuf.data(), bytesRead);
                f.close();
                _decodeState.chunks[chunkIdx] = tempPath;
                _decodeLabel->setText(QStringLiteral("块 %1/%2 已接收")
                                      .arg(chunkIdx + 1).arg(_decodeState.totalChunks));
            }
        }
        // 检查是否全部完成
        if (_decodeState.chunks.size() >= _decodeState.totalChunks) {
            reassembleChunks();
        }
        return;
    }

    // 单文件模式：取文件名 + 保存
    QString saveName = decodedName.isEmpty() ?
                       QStringLiteral("stream_%1.dat").arg((qlonglong)fileId) : decodedName;

    QString savePath = QFileDialog::getSaveFileName(this, QStringLiteral("保存解码文件"), saveName);
    if (savePath.isEmpty()) {
        _decodeLabel->setText(QStringLiteral("已取消保存。"));
        stopAll();
        return;
    }

    int decBufSize = cimbar_decode_get_decompress_bufsize();
    QByteArray decBuf;
    decBuf.resize(decBufSize);
    int bytesRead = cimbar_decode_decompress_read((uint32_t)fileId,
        reinterpret_cast<unsigned char*>(decBuf.data()), decBufSize);
    if (bytesRead > 0) {
        QFile f(savePath);
        if (f.open(QIODevice::WriteOnly)) {
            f.write(decBuf.data(), bytesRead);
            f.close();
            _decodeLabel->setText(QStringLiteral("文件已保存到：%1 (%2 字节)")
                                  .arg(savePath).arg(bytesRead));
        }
    }
    stopAll();
}

// 拼接所有 chunk 还原原文件（对应 aardio reassembleChunks 904-1005 行）
// C3 修复：使用 _decodeState 替代旧的 _decodeManifest/_decodeChunks
void MainWindow::reassembleChunks()
{
    _decodeTimer->stop();
    _decodeLabel->setText(QStringLiteral("所有块已接收，正在校验与拼接..."));
    _progress->setValue(0);

    QJsonObject manifest = _decodeState.manifest;
    int chunkCount = _decodeState.totalChunks;
    QString originalName = _decodeState.originalName;
    if (originalName.isEmpty()) originalName = "output.bin";

    // 逐块校验 SHA-256
    QJsonArray chunks = manifest.value("chunks").toArray();
    for (int i = 0; i < chunkCount; ++i) {
        QString chunkPath = _decodeState.chunks.value(i);
        if (chunkPath.isEmpty() || !QFile::exists(chunkPath)) {
            _decodeLabel->setText(QStringLiteral("块 %1 缺失！").arg(i));
            stopAll();
            return;
        }
        QString expectedSha = chunks.at(i).toObject().value("sha256").toString();
        QString actualSha = fileSha256(chunkPath);
        if (!expectedSha.isEmpty() && actualSha != expectedSha) {
            _decodeLabel->setText(QStringLiteral("块 %1 校验失败！").arg(i));
            stopAll();
            return;
        }
        _progress->setValue((i + 1) * 50 / chunkCount);
        QGuiApplication::processEvents();
    }

    // 保存对话框
    QString savePath = QFileDialog::getSaveFileName(this, QStringLiteral("保存解码文件"), originalName);
    if (savePath.isEmpty()) {
        _decodeLabel->setText(QStringLiteral("已取消保存。"));
        stopAll();
        return;
    }

    // 流式拼接 + 增量 SHA-256
    QFile out(savePath);
    if (!out.open(QIODevice::WriteOnly)) {
        _decodeLabel->setText(QStringLiteral("保存失败！无法创建文件。"));
        stopAll();
        return;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    qint64 totalWritten = 0;
    for (int i = 0; i < chunkCount; ++i) {
        QFile f(_decodeState.chunks.value(i));
        if (!f.open(QIODevice::ReadOnly)) {
            out.close();
            _decodeLabel->setText(QStringLiteral("无法读取块 %1").arg(i));
            stopAll();
            return;
        }
        const qint64 bufSize = 1024 * 1024;
        while (!f.atEnd()) {
            QByteArray data = f.read(bufSize);
            if (data.isEmpty()) break;
            out.write(data);
            hash.addData(data);
            totalWritten += data.size();
        }
        f.close();
        _progress->setValue(50 + (i + 1) * 40 / chunkCount);
        QGuiApplication::processEvents();
    }
    out.close();

    // 整体 SHA-256 校验
    QString finalSha = QString::fromLatin1(hash.result().toHex());
    QString expectedTotal = manifest.value("sha256").toString();
    if (!expectedTotal.isEmpty() && finalSha != expectedTotal) {
        _decodeLabel->setText(QStringLiteral("整体校验失败！"));
        stopAll();
        return;
    }
    _decodeLabel->setText(QStringLiteral("校验通过，已保存：%1 (%2 字节)").arg(savePath).arg(totalWritten));
    _progress->setValue(100);
    stopAll();
}

// ===== 设置对话框 =====
void MainWindow::onSettings()
{
    SettingsDialog dlg(_settings, this);
    if (dlg.exec() == QDialog::Accepted) {
        _settings = dlg.values();
        saveSettings();
    }
}

// 关于对话框：显示动态库版本 + 界面功能版本
void MainWindow::onAbout()
{
    // 动态库版本：调用 cimbar_get_version() API
    QString dllVer = QString::fromUtf8(cimbar_get_version());
    // 界面功能版本：来自 QApplication::applicationVersion()（main.cpp 中设置的 1.2.0）
    QString uiVer = QApplication::applicationVersion();

    QString msg = QString("动态库版本 v%1\n界面功能版本 v%2")
                      .arg(dllVer).arg(uiVer);
    QMessageBox::information(this, QStringLiteral("关于 看穿"), msg);
}

// ===== 停止全部 =====
void MainWindow::stopAll()
{
    if (_encodeTimer) _encodeTimer->stop();
    if (_decodeTimer) _decodeTimer->stop();
    cimbar_cam_close();
    _cameraOpen = false;
    _camBtn->setText(QStringLiteral("摄像头"));
    cimbar_encode_cleanup();
    cimbar_decode_cleanup();

    _bigFile.active = false;
    _bigFile.currentIdx = -1;

    // C3 修复：重置接收端 _decodeState，清理临时目录
    if (_decodeState.active) {
        if (!_decodeState.tempDir.isEmpty()) {
            QDir td(_decodeState.tempDir);
            if (td.exists()) td.removeRecursively();
        }
        _decodeState.active = false;
        _decodeState.manifest = QJsonObject();
        _decodeState.chunks.clear();
        _decodeState.tempDir.clear();
        _decodeState.encodeIdBase = 0;
        _decodeState.totalChunks = 0;
        _decodeState.originalName.clear();
    }

    setMode("idle");
    _encodeFilePath.clear();
    _mirrorFlip = false;
    _camZoom = 1.0;
    _progress->setValue(0);
    _encodeLabel->setText(QStringLiteral("试试拖放一个小文件!"));
    _decodeLabel->setText(QString());
    _canvas->setFrame(QImage());
    _canvas->update();
}

// ===== 滚轮缩放（对应 aardio ZOOM_LEVELS）=====
void MainWindow::wheelEvent(QWheelEvent* e)
{
    if (_mode != "decoding") return;
    int delta = e->angleDelta().y();
    bool zoomIn = delta > 0;
    // 找最近档位
    for (int i = 0; i < 5; ++i) {
        if (zoomIn && ZOOM_LEVELS[i] > _camZoom + 0.01) {
            _camZoom = ZOOM_LEVELS[i];
            _canvas->setCamZoom(_camZoom);
            return;
        }
    }
    for (int i = 4; i >= 0; --i) {
        if (!zoomIn && ZOOM_LEVELS[i] < _camZoom - 0.01) {
            _camZoom = ZOOM_LEVELS[i];
            _canvas->setCamZoom(_camZoom);
            return;
        }
    }
}

// ===== 拖放 =====
void MainWindow::dragEnterEvent(QDragEnterEvent* e)
{
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e)
{
    QList<QUrl> urls = e->mimeData()->urls();
    if (!urls.isEmpty()) {
        QString path = urls.first().toLocalFile();
        if (!path.isEmpty()) startEncodingFile(path);
    }
}

void MainWindow::closeEvent(QCloseEvent*)
{
    stopAll();
}
