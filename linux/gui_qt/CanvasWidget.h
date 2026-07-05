#ifndef CANVASWIDGET_H
#define CANVASWIDGET_H

#include <QWidget>
#include <QImage>

// 画布控件：显示 cimbar 编码帧 / 摄像头预览帧
// 对应 aardio 端 custom 控件 + drawCanvas() 逻辑
class CanvasWidget : public QWidget {
    Q_OBJECT
public:
    explicit CanvasWidget(QWidget* parent = nullptr);

    // 设置当前要显示的帧（编码帧或摄像头帧），BGRA 格式
    void setFrame(const QImage& img);

    // 运行模式：影响绘制方式（编码=letterbox，解码=居中正方形+缩放）
    void setMode(const QString& mode);   // "idle" / "encoding" / "decoding" / "testing"

    void setMirrorFlip(bool on);
    void setCamZoom(double zoom);

    // 锚点检测状态：0=未检测到 1=成功 2=需锐化（影响锚点指示器颜色）
    void setScanResult(int result);

    QSize sizeHint() const override { return QSize(600, 600); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    // 绘制锚点指示器（解码/测试模式，四角 L 形线条）
    void drawAnchors(QPainter& p, const QRect& r);

    QImage _frame;          // 当前帧
    QString _mode = "idle";
    bool _mirrorFlip = false;
    double _camZoom = 1.0;
    int _scanResult = 0;
};

#endif // CANVASWIDGET_H
