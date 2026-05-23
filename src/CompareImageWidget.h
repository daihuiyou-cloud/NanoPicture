#pragma once

#include <QImage>
#include <QWidget>

class CompareImageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CompareImageWidget(QWidget *parent = nullptr);

    void setImages(const QImage &original, const QImage &compressed);
    void setInfo(const QString &originalSize,
                 const QString &compressedSize,
                 const QString &dimensions);
    void setFileName(const QString &fileName);
    void setDarkTheme(bool enabled);
    void setZoom(int percent);

signals:
    void openRequested();
    void fileDropped(const QString &filePath);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QRectF contentRect() const;
    QRectF imageTargetRect() const;
    QRectF zoomControlRect() const;
    QRectF zoomOutRect() const;
    QRectF zoomInRect() const;
    QRectF zoomFullRect() const;
    QRectF sourceRectFor(const QImage &image, const QRectF &target) const;
    void drawImagePair(QPainter &painter, const QRectF &target);
    void drawEmptyState(QPainter &painter, const QRectF &target);
    void drawBadges(QPainter &painter, const QRectF &target);
    void drawDivider(QPainter &painter, const QRectF &target);
    void drawZoomControls(QPainter &painter, const QRectF &target);
    bool handleZoomControlClick(const QPoint &position);
    bool isOverInteractiveControl(const QPoint &position) const;
    void updateDivider(const QPoint &position);
    bool acceptsFile(const QString &path) const;

    QImage m_original;
    QImage m_compressed;
    QString m_originalSize;
    QString m_compressedSize;
    QString m_dimensions;
    QString m_fileName;
    qreal m_divider = 0.5;
    bool m_draggingDivider = false;
    bool m_darkTheme = false;
    int m_zoomPercent = 100;
};
