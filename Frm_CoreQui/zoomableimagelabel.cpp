#include "ZoomableImageLabel.h"
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QApplication>
#include <QCursor>
#include <QDebug>

ZoomableImageLabel::ZoomableImageLabel(QWidget *parent)
    : QLabel(parent)
    , m_scaleFactor(1.0)
    , m_dragging(false)
{
    setAlignment(Qt::AlignCenter);
    setMinimumSize(100, 100);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::OpenHandCursor);
}

void ZoomableImageLabel::setPixmap(const QPixmap &pixmap)
{
    m_originalPixmap = pixmap;
    resetZoom();
}

void ZoomableImageLabel::resetZoom()
{
    m_scaleFactor = 1.0;
    m_imagePosition = QPoint(0, 0);
    updateScaledPixmap();
}

void ZoomableImageLabel::zoomIn()
{
    m_scaleFactor *= 1.2;
    updateScaledPixmap();
}

void ZoomableImageLabel::zoomOut()
{
    m_scaleFactor /= 1.2;
    if (m_scaleFactor < 0.1) m_scaleFactor = 0.1;
    updateScaledPixmap();
}

void ZoomableImageLabel::fitToWindow()
{
    if (m_originalPixmap.isNull()) return;

    QSize labelSize = size();
    QSize pixmapSize = m_originalPixmap.size();

    double scaleX = (double)labelSize.width() / pixmapSize.width();
    double scaleY = (double)labelSize.height() / pixmapSize.height();

    m_scaleFactor = qMin(scaleX, scaleY);
    m_imagePosition = QPoint(0, 0);
    updateScaledPixmap();
}

void ZoomableImageLabel::wheelEvent(QWheelEvent *event)
{
    if (m_originalPixmap.isNull()) {
        QLabel::wheelEvent(event);
        return;
    }

    if (event->angleDelta().y() > 0) {
        // 滚轮向上，放大
        zoomIn();
    } else {
        // 滚轮向下，缩小
        zoomOut();
    }

    event->accept();
}

void ZoomableImageLabel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !m_originalPixmap.isNull()) {
        m_dragging = true;
        m_dragStartPosition = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
    } else {
        QLabel::mousePressEvent(event);
    }
}

void ZoomableImageLabel::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && !m_originalPixmap.isNull()) {
        QPoint delta = event->pos() - m_dragStartPosition;
        m_imagePosition += delta;
        m_dragStartPosition = event->pos();
        adjustImagePosition();
        update();
        event->accept();
    } else {
        QLabel::mouseMoveEvent(event);
    }
}

void ZoomableImageLabel::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_dragging) {
        m_dragging = false;
        setCursor(Qt::OpenHandCursor);
        event->accept();
    } else {
        QLabel::mouseReleaseEvent(event);
    }
}

void ZoomableImageLabel::paintEvent(QPaintEvent *event)
{
    if (m_originalPixmap.isNull()) {
        QLabel::paintEvent(event);
        return;
    }

    QPainter painter(this);

    // 绘制背景
    painter.fillRect(rect(), QBrush(QColor(240, 240, 240)));

    // 计算图片绘制位置（居中 + 拖动偏移）
    QSize scaledSize = m_scaledPixmap.size();
    QPoint drawPos((width() - scaledSize.width()) / 2 + m_imagePosition.x(),
                   (height() - scaledSize.height()) / 2 + m_imagePosition.y());

    // 绘制图片
    painter.drawPixmap(drawPos, m_scaledPixmap);

    // 如果图片被缩放，显示缩放比例
    if (m_scaleFactor != 1.0) {
        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 10));
        painter.drawText(10, 20, QString("缩放: %1%").arg(qRound(m_scaleFactor * 100)));
    }
}

void ZoomableImageLabel::updateScaledPixmap()
{
    if (m_originalPixmap.isNull()) return;

    QSize newSize = m_originalPixmap.size() * m_scaleFactor;
    m_scaledPixmap = m_originalPixmap.scaled(newSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    adjustImagePosition();
    update();
}

void ZoomableImageLabel::adjustImagePosition()
{
    if (m_originalPixmap.isNull()) return;

    QSize scaledSize = m_scaledPixmap.size();
    QSize labelSize = size();

    // 限制拖动范围，防止图片被拖出视野
    int maxX = (scaledSize.width() - labelSize.width()) / 2;
    int maxY = (scaledSize.height() - labelSize.height()) / 2;

    if (maxX < 0) maxX = 0;
    if (maxY < 0) maxY = 0;

    m_imagePosition.setX(qBound(-maxX, m_imagePosition.x(), maxX));
    m_imagePosition.setY(qBound(-maxY, m_imagePosition.y(), maxY));
}
