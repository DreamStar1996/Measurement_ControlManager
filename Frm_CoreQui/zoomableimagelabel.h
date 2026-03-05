#ifndef ZOOMABLEIMAGELABEL_H
#define ZOOMABLEIMAGELABEL_H

#include <QLabel>
#include <QPixmap>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QPoint>

class ZoomableImageLabel : public QLabel
{
    Q_OBJECT

public:
    explicit ZoomableImageLabel(QWidget *parent = nullptr);

    void setPixmap(const QPixmap &pixmap);
    void resetZoom();
    void zoomIn();
    void zoomOut();
    void fitToWindow();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_originalPixmap;
    QPixmap m_scaledPixmap;
    double m_scaleFactor;
    QPoint m_dragStartPosition;
    QPoint m_imagePosition;
    bool m_dragging;

    void updateScaledPixmap();
    void adjustImagePosition();
};

#endif // ZOOMABLEIMAGELABEL_H
