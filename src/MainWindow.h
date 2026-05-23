#pragma once

#include <QByteArray>
#include <QImage>
#include <QMainWindow>
#include <QtGlobal>

class CompareImageWidget;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
#ifdef Q_OS_WIN
    bool nativeEvent(const QByteArray &eventType, void *message, long *result) override;
#endif
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void openImage();
    void clearImage();
    void chooseOutputDir();
    void saveImage();
    void updateCompression();
    void handlePath(const QString &path);

private:
    void buildUi();
    void applyStyle();
    bool detectSystemDarkTheme() const;
    QWidget *buildTitleBar();
    QWidget *buildControlPanel();
    QWidget *createMetricCard(const QColor &iconColor,
                              const QString &icon,
                              const QString &label,
                              QLabel **valueLabel);
    QPushButton *createWindowButton(const QString &text, const QString &objectName);
    QPixmap createAppIcon() const;
    QString formatBytes(qint64 bytes) const;
    QString makeOutputPath() const;
    QImage imageForJpeg(const QImage &image) const;
    bool isSupportedImage(const QString &path) const;
    void refreshMetrics();
    void setStatus(const QString &message, bool warning = false);
    void setFileNameText(const QString &name);

    CompareImageWidget *m_preview = nullptr;
    QSlider *m_qualitySlider = nullptr;
    QLabel *m_qualityBubble = nullptr;
    QLabel *m_originalValue = nullptr;
    QLabel *m_compressedValue = nullptr;
    QLabel *m_savedValue = nullptr;
    QLabel *m_ratioValue = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_fileNameLabel = nullptr;
    QLineEdit *m_outputEdit = nullptr;
    QPushButton *m_saveButton = nullptr;
    QWidget *m_titleBar = nullptr;

    QImage m_originalImage;
    QImage m_compressedImage;
    QByteArray m_compressedBytes;
    QString m_currentPath;
    qint64 m_originalBytes = 0;
    bool m_windowDragging = false;
    bool m_isDarkTheme = false;
    QPoint m_dragOffset;
};
