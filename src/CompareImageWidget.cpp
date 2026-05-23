#include "CompareImageWidget.h"

#include <QDragEnterEvent>
#include <QFileInfo>
#include <QLinearGradient>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QUrl>
#include <QWheelEvent>

namespace {
constexpr qreal kRadius = 20.0;
constexpr int kZoomStep = 10;
constexpr int kMinZoom = 25;
constexpr int kMaxZoom = 300;

QString uiText(const wchar_t *text)
{
    return QString::fromWCharArray(text);
}

QStringList supportedExtensions()
{
    return {QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("png"),
            QStringLiteral("bmp"), QStringLiteral("webp"), QStringLiteral("tif"),
            QStringLiteral("tiff")};
}

void drawRoundedTextBox(QPainter &painter,
                        const QRectF &rect,
                        const QColor &fill,
                        const QStringList &lines,
                        const QColor &textColor,
                        int titleLines = 0)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, 12, 12);

    QFont font = painter.font();
    font.setPointSize(11);
    painter.setFont(font);
    painter.setPen(textColor);

    qreal y = rect.top() + 25;
    for (int i = 0; i < lines.size(); ++i) {
        if (i < titleLines) {
            QFont titleFont = font;
            titleFont.setPointSize(12);
            titleFont.setBold(true);
            painter.setFont(titleFont);
        } else {
            painter.setFont(font);
        }
        painter.drawText(QRectF(rect.left() + 17, y - 15, rect.width() - 34, 25),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         lines.at(i));
        y += 30;
    }
    painter.restore();
}
}

CompareImageWidget::CompareImageWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(390);
    setAcceptDrops(true);
    setMouseTracking(true);
}

void CompareImageWidget::setImages(const QImage &original, const QImage &compressed)
{
    m_original = original;
    m_compressed = compressed;
    update();
}

void CompareImageWidget::setInfo(const QString &originalSize,
                                 const QString &compressedSize,
                                 const QString &dimensions)
{
    m_originalSize = originalSize;
    m_compressedSize = compressedSize;
    m_dimensions = dimensions;
    update();
}

void CompareImageWidget::setFileName(const QString &fileName)
{
    m_fileName = fileName;
    update();
}

void CompareImageWidget::setDarkTheme(bool enabled)
{
    if (m_darkTheme == enabled) {
        return;
    }
    m_darkTheme = enabled;
    update();
}

void CompareImageWidget::setZoom(int percent)
{
    m_zoomPercent = qBound(kMinZoom, percent, kMaxZoom);
    update();
}

QRectF CompareImageWidget::contentRect() const
{
    return rect().adjusted(0, 0, -1, -1);
}

QRectF CompareImageWidget::imageTargetRect() const
{
    QRectF target = contentRect().adjusted(4, 4, -4, -4);
    if (m_original.isNull()) {
        return target;
    }

    qreal scale = qMax(target.width() / m_original.width(), target.height() / m_original.height());
    scale *= m_zoomPercent / 100.0;
    QSizeF size(m_original.width() * scale, m_original.height() * scale);
    QPointF topLeft(target.center().x() - size.width() / 2.0,
                    target.center().y() - size.height() / 2.0);
    return QRectF(topLeft, size);
}

QRectF CompareImageWidget::zoomControlRect() const
{
    QRectF target = contentRect();
    return QRectF(target.right() - 300, target.bottom() - 74, 210, 50);
}

QRectF CompareImageWidget::zoomOutRect() const
{
    QRectF zoom = zoomControlRect();
    return QRectF(zoom.left(), zoom.top(), 65, zoom.height());
}

QRectF CompareImageWidget::zoomInRect() const
{
    QRectF zoom = zoomControlRect();
    return QRectF(zoom.right() - 65, zoom.top(), 65, zoom.height());
}

QRectF CompareImageWidget::zoomFullRect() const
{
    QRectF target = contentRect();
    return QRectF(target.right() - 74, target.bottom() - 74, 50, 50);
}

QRectF CompareImageWidget::sourceRectFor(const QImage &image, const QRectF &target) const
{
    if (image.isNull() || target.isEmpty()) {
        return QRectF();
    }
    return QRectF(0, 0, image.width(), image.height());
}

void CompareImageWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QRectF frame = contentRect();
    QPainterPath clip;
    clip.addRoundedRect(frame, kRadius, kRadius);

    QLinearGradient background(frame.topLeft(), frame.bottomRight());
    background.setColorAt(0, QColor("#1a75ee"));
    background.setColorAt(0.5, QColor("#2498d8"));
    background.setColorAt(1, QColor("#0c4ca8"));

    painter.setPen(QPen(m_darkTheme ? QColor("#2d3748") : QColor("#d9e8ff"), 3));
    painter.setBrush(background);
    painter.drawRoundedRect(frame, kRadius, kRadius);

    painter.save();
    painter.setClipPath(clip);
    QRectF imageRect = imageTargetRect();
    if (m_original.isNull() || m_compressed.isNull()) {
        drawEmptyState(painter, frame);
    } else {
        drawImagePair(painter, imageRect);
        painter.setClipping(false);
        drawBadges(painter, frame);
        drawDivider(painter, frame);
        drawZoomControls(painter, frame);
    }
    painter.restore();
}

void CompareImageWidget::drawImagePair(QPainter &painter, const QRectF &target)
{
    QRectF frame = contentRect();
    qreal dividerX = frame.left() + frame.width() * m_divider;

    painter.save();
    painter.setClipRect(QRectF(frame.left(), frame.top(), dividerX - frame.left(), frame.height()));
    painter.drawImage(target, m_original, sourceRectFor(m_original, target));
    painter.restore();

    painter.save();
    painter.setClipRect(QRectF(dividerX, frame.top(), frame.right() - dividerX, frame.height()));
    painter.drawImage(target, m_compressed, sourceRectFor(m_compressed, target));
    painter.restore();
}

void CompareImageWidget::drawEmptyState(QPainter &painter, const QRectF &target)
{
    QLinearGradient gradient(target.topLeft(), target.bottomRight());
    gradient.setColorAt(0, m_darkTheme ? QColor("#0f172a") : QColor("#eef6ff"));
    gradient.setColorAt(1, m_darkTheme ? QColor("#1e293b") : QColor("#d9eaff"));
    painter.fillRect(target, gradient);

    painter.setPen(QPen(m_darkTheme ? QColor("#64748b") : QColor("#7b8da8"), 2, Qt::DashLine));
    painter.setBrush(m_darkTheme ? QColor(15, 23, 42, 190) : QColor(255, 255, 255, 145));
    QRectF dropRect = target.adjusted(70, 70, -70, -70);
    painter.drawRoundedRect(dropRect, 18, 18);

    QFont title = painter.font();
    title.setPointSize(22);
    title.setBold(true);
    painter.setFont(title);
    painter.setPen(m_darkTheme ? QColor("#f8fafc") : QColor("#111827"));
    painter.drawText(dropRect.adjusted(0, 80, 0, -120),
                     Qt::AlignCenter,
                     uiText(L"\u62d6\u5165\u56fe\u7247\u6216\u53cc\u51fb\u9009\u62e9"));

    QFont subtitle = painter.font();
    subtitle.setPointSize(12);
    subtitle.setBold(false);
    painter.setFont(subtitle);
    painter.setPen(m_darkTheme ? QColor("#cbd5e1") : QColor("#5f6f88"));
    painter.drawText(dropRect.adjusted(0, 150, 0, -75),
                     Qt::AlignCenter,
                     uiText(L"\u652f\u6301 JPG\u3001PNG\u3001BMP\u3001WEBP \u7b49\u5e38\u89c1\u683c\u5f0f"));
}

void CompareImageWidget::drawBadges(QPainter &painter, const QRectF &target)
{
    QRectF leftBadge(target.left() + 28, target.top() + 28, 142, 121);
    drawRoundedTextBox(painter,
                       leftBadge,
                       QColor(15, 42, 78, 205),
                       {uiText(L"\u539f\u56fe"), m_originalSize, m_dimensions},
                       Qt::white,
                       1);

    QRectF rightBadge(target.right() - 170, target.top() + 28, 142, 121);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(15, 42, 78, 205));
    painter.drawRoundedRect(rightBadge, 12, 12);

    QRectF label(rightBadge.left() + 14, rightBadge.top() + 10, 114, 34);
    painter.setBrush(QColor("#1467f2"));
    painter.drawRoundedRect(label, 8, 8);
    painter.setPen(Qt::white);
    QFont labelFont = painter.font();
    labelFont.setPointSize(11);
    labelFont.setBold(true);
    painter.setFont(labelFont);
    painter.drawText(label, Qt::AlignCenter, uiText(L"\u538b\u7f29\u540e"));

    QFont body = painter.font();
    body.setPointSize(11);
    body.setBold(false);
    painter.setFont(body);
    painter.drawText(QRectF(rightBadge.left() + 18, rightBadge.top() + 56, 110, 24),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     m_compressedSize);
    painter.drawText(QRectF(rightBadge.left() + 18, rightBadge.top() + 86, 110, 24),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     m_dimensions);
    painter.restore();
}

void CompareImageWidget::drawDivider(QPainter &painter, const QRectF &target)
{
    qreal x = target.left() + target.width() * m_divider;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(QColor(255, 255, 255, 225), 3));
    painter.drawLine(QPointF(x, target.top()), QPointF(x, target.bottom()));

    QRectF handle(x - 32, target.center().y() - 32, 64, 64);
    painter.setPen(QPen(QColor("#d9e8ff"), 1));
    painter.setBrush(QColor(255, 255, 255, 245));
    painter.drawEllipse(handle);

    QFont font = painter.font();
    font.setPointSize(16);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor("#111827"));
    painter.drawText(handle, Qt::AlignCenter, QStringLiteral("< >"));
    painter.restore();
}

void CompareImageWidget::drawZoomControls(QPainter &painter, const QRectF &)
{
    QRectF zoom = zoomControlRect();
    QRectF full = zoomFullRect();

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(13, 33, 62, 205));
    painter.drawRoundedRect(zoom, 10, 10);
    painter.drawRoundedRect(full, 10, 10);

    painter.setPen(QColor(255, 255, 255, 80));
    painter.drawLine(QPointF(zoom.left() + 65, zoom.top() + 10), QPointF(zoom.left() + 65, zoom.bottom() - 10));
    painter.drawLine(QPointF(zoom.right() - 65, zoom.top() + 10), QPointF(zoom.right() - 65, zoom.bottom() - 10));

    QFont font = painter.font();
    font.setPointSize(12);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(zoomOutRect(), Qt::AlignCenter, QStringLiteral("-"));
    painter.drawText(QRectF(zoom.left() + 65, zoom.top(), 80, zoom.height()),
                     Qt::AlignCenter,
                     QString::number(m_zoomPercent) + QStringLiteral("%"));
    painter.drawText(zoomInRect(), Qt::AlignCenter, QStringLiteral("+"));

    const qreal left = full.left() + 15;
    const qreal top = full.top() + 15;
    const qreal right = full.right() - 15;
    const qreal bottom = full.bottom() - 15;
    painter.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(QPointF(left, top + 8), QPointF(left, top));
    painter.drawLine(QPointF(left, top), QPointF(left + 8, top));
    painter.drawLine(QPointF(right - 8, top), QPointF(right, top));
    painter.drawLine(QPointF(right, top), QPointF(right, top + 8));
    painter.drawLine(QPointF(left, bottom - 8), QPointF(left, bottom));
    painter.drawLine(QPointF(left, bottom), QPointF(left + 8, bottom));
    painter.drawLine(QPointF(right - 8, bottom), QPointF(right, bottom));
    painter.drawLine(QPointF(right, bottom), QPointF(right, bottom - 8));
    painter.restore();
}

bool CompareImageWidget::handleZoomControlClick(const QPoint &position)
{
    if (m_original.isNull()) {
        return false;
    }

    if (zoomOutRect().contains(position)) {
        setZoom(m_zoomPercent - kZoomStep);
        return true;
    }

    if (zoomInRect().contains(position)) {
        setZoom(m_zoomPercent + kZoomStep);
        return true;
    }

    if (zoomFullRect().contains(position)) {
        QWidget *topWindow = window();
        if (topWindow->isFullScreen()) {
            topWindow->showNormal();
        } else {
            topWindow->showFullScreen();
        }
        update();
        return true;
    }

    return false;
}

bool CompareImageWidget::isOverInteractiveControl(const QPoint &position) const
{
    if (m_original.isNull()) {
        return false;
    }

    QRectF frame = contentRect();
    qreal dividerX = frame.left() + frame.width() * m_divider;
    return qAbs(position.x() - dividerX) <= 28
           || zoomOutRect().contains(position)
           || zoomInRect().contains(position)
           || zoomFullRect().contains(position);
}

void CompareImageWidget::mousePressEvent(QMouseEvent *event)
{
    if (handleZoomControlClick(event->pos())) {
        event->accept();
        return;
    }

    QRectF frame = contentRect();
    qreal dividerX = frame.left() + frame.width() * m_divider;
    if (qAbs(event->pos().x() - dividerX) <= 28) {
        m_draggingDivider = true;
        updateDivider(event->pos());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void CompareImageWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggingDivider) {
        updateDivider(event->pos());
        event->accept();
        return;
    }

    setCursor(isOverInteractiveControl(event->pos()) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    QWidget::mouseMoveEvent(event);
}

void CompareImageWidget::mouseReleaseEvent(QMouseEvent *event)
{
    m_draggingDivider = false;
    QWidget::mouseReleaseEvent(event);
}

void CompareImageWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    emit openRequested();
}

void CompareImageWidget::wheelEvent(QWheelEvent *event)
{
    if (m_original.isNull()) {
        QWidget::wheelEvent(event);
        return;
    }

    const int delta = event->angleDelta().y();
    if (delta == 0) {
        QWidget::wheelEvent(event);
        return;
    }

    const int steps = qMax(1, qAbs(delta) / 120);
    const int direction = delta > 0 ? 1 : -1;
    setZoom(m_zoomPercent + direction * kZoomStep * steps);
    event->accept();
}

void CompareImageWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        return;
    }
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && acceptsFile(urls.first().toLocalFile())) {
        event->acceptProposedAction();
    }
}

void CompareImageWidget::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) {
        return;
    }
    const QString path = urls.first().toLocalFile();
    if (acceptsFile(path)) {
        emit fileDropped(path);
        event->acceptProposedAction();
    }
}

void CompareImageWidget::updateDivider(const QPoint &position)
{
    QRectF frame = contentRect();
    m_divider = (position.x() - frame.left()) / frame.width();
    m_divider = qBound<qreal>(0.08, m_divider, 0.92);
    update();
}

bool CompareImageWidget::acceptsFile(const QString &path) const
{
    QFileInfo info(path);
    return info.isFile() && supportedExtensions().contains(info.suffix().toLower());
}
