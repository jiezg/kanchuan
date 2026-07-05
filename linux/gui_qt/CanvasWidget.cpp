#include "CanvasWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <algorithm>

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent)
{
    // 深灰背景
    setAutoFillBackground(false);
    setMinimumSize(300, 300);
}

void CanvasWidget::setFrame(const QImage& img)
{
    _frame = img;
    update();
}

void CanvasWidget::setMode(const QString& mode)
{
    _mode = mode;
    update();
}

void CanvasWidget::setMirrorFlip(bool on)
{
    _mirrorFlip = on;
    update();
}

void CanvasWidget::setCamZoom(double zoom)
{
    _camZoom = zoom;
    update();
}

void CanvasWidget::setScanResult(int result)
{
    _scanResult = result;
    update();
}

void CanvasWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 深灰底色
    p.fillRect(rect(), QColor(0x2B, 0x2B, 0x2B));

    if (_frame.isNull()) return;

    // 画布区域：保持正方形，居中
    int side = std::min(width(), height());
    QRect canvasRect((width() - side) / 2, (height() - side) / 2, side, side);

    // 镜像翻转
    p.save();
    if (_mirrorFlip) {
        p.translate(canvasRect.right(), canvasRect.top());
        p.scale(-1, 1);
    } else {
        p.translate(canvasRect.left(), canvasRect.top());
    }

    if (_mode == "decoding" || _mode == "testing") {
        // 解码模式：取居中最大正方形，按 camZoom 缩放（放大=裁剪边缘）
        int fw = _frame.width();
        int fh = _frame.height();
        int srcSide = std::min(fw, fh);
        int srcX = (fw - srcSide) / 2;
        int srcY = (fh - srcSide) / 2;

        // camZoom > 1: 放大（源区域更小），camZoom < 1: 缩小（源区域更大）
        int zoomedSide = (int)(srcSide / std::max(0.1, _camZoom));
        zoomedSide = std::max(10, std::min(zoomedSide, srcSide));
        int cx = srcX + srcSide / 2;
        int cy = srcY + srcSide / 2;
        int srcLeft = std::max(0, std::min(cx - zoomedSide / 2, fw - zoomedSide));
        int srcTop = std::max(0, std::min(cy - zoomedSide / 2, fh - zoomedSide));

        QRectF srcRect(srcLeft, srcTop, zoomedSide, zoomedSide);
        QRectF dstRect(0, 0, side, side);
        p.drawImage(dstRect, _frame, srcRect);
    } else {
        // 编码模式：等比缩放 + letterbox（保持比例，居中）
        int fw = _frame.width();
        int fh = _frame.height();
        double scale = std::min((double)side / fw, (double)side / fh);
        int dstW = (int)(fw * scale);
        int dstH = (int)(fh * scale);
        int dstX = (side - dstW) / 2;
        int dstY = (side - dstH) / 2;
        p.drawImage(QRect(dstX, dstY, dstW, dstH), _frame);
    }
    p.restore();

    // 锚点指示器（解码/测试模式）
    if (_mode == "decoding" || _mode == "testing") {
        drawAnchors(p, canvasRect);
    }
}

void CanvasWidget::drawAnchors(QPainter& p, const QRect& r)
{
    // 颜色：1=绿（成功）2=黄（需锐化）其他=白（未检测）
    QColor color;
    if (_scanResult == 1) color = QColor(0x00, 0xFF, 0x00);
    else if (_scanResult == 2) color = QColor(0xFF, 0xFF, 0x00);
    else color = QColor(0xFF, 0xFF, 0xFF);

    int cornerLen = std::max(r.width() / 12, 10);
    int gap = 3;
    QPen pen(color, 3);
    p.setPen(pen);

    // 四角 L 形（在 canvasRect 外侧 gap 像素处）
    int x0 = r.left() - gap;
    int y0 = r.top() - gap;
    int x1 = r.right() + gap;
    int y1 = r.bottom() + gap;

    // 左上
    p.drawLine(x0, y0, x0 + cornerLen, y0);
    p.drawLine(x0, y0, x0, y0 + cornerLen);
    // 右上
    p.drawLine(x1, y0, x1 - cornerLen, y0);
    p.drawLine(x1, y0, x1, y0 + cornerLen);
    // 左下
    p.drawLine(x0, y1, x0 + cornerLen, y1);
    p.drawLine(x0, y1, x0, y1 - cornerLen);
    // 右下
    p.drawLine(x1, y1, x1 - cornerLen, y1);
    p.drawLine(x1, y1, x1, y1 - cornerLen);
}
