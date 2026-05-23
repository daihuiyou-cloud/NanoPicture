#include "MainWindow.h"

#include "CompareImageWidget.h"

#include <QApplication>
#include <QBuffer>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QStandardPaths>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
constexpr int kDefaultQuality = 75;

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
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(uiText(L"\u56fe\u7247\u538b\u7f29\u5de5\u5177"));
    setMinimumSize(1100, 720);
    resize(1450, 880);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground);
    setAcceptDrops(true);

    buildUi();
    m_isDarkTheme = detectSystemDarkTheme();
    applyStyle();
    setStatus(uiText(L"\u62d6\u52a8\u6ed1\u5757\u6216\u62d6\u52a8\u4e2d\u95f4\u7ebf\uff0c\u5b9e\u65f6\u9884\u89c8\u6548\u679c"));
}

void MainWindow::buildUi()
{
    QWidget *shell = new QWidget(this);
    shell->setObjectName(QStringLiteral("shell"));
    setCentralWidget(shell);

    QVBoxLayout *root = new QVBoxLayout(shell);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(10);

    m_titleBar = buildTitleBar();
    root->addWidget(m_titleBar);

    m_preview = new CompareImageWidget(this);
    root->addWidget(m_preview, 1);
    connect(m_preview, &CompareImageWidget::openRequested, this, &MainWindow::openImage);
    connect(m_preview, &CompareImageWidget::fileDropped, this, &MainWindow::handlePath);

    root->addWidget(buildControlPanel());
}

QWidget *MainWindow::buildTitleBar()
{
    QWidget *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("titleBar"));
    bar->setFixedHeight(58);

    QHBoxLayout *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(10, 0, 8, 0);
    layout->setSpacing(14);

    QLabel *icon = new QLabel(bar);
    icon->setPixmap(createAppIcon());
    icon->setFixedSize(48, 48);
    layout->addWidget(icon);

    QLabel *title = new QLabel(uiText(L"\u56fe\u7247\u538b\u7f29\u5de5\u5177"), bar);
    title->setObjectName(QStringLiteral("appTitle"));
    layout->addWidget(title);
    layout->addStretch(1);

    QWidget *filePill = new QWidget(bar);
    filePill->setObjectName(QStringLiteral("filePill"));
    QHBoxLayout *pillLayout = new QHBoxLayout(filePill);
    pillLayout->setContentsMargins(22, 0, 18, 0);
    pillLayout->setSpacing(11);

    QLabel *picIcon = new QLabel(uiText(L"\u25a3"), filePill);
    picIcon->setObjectName(QStringLiteral("pillIcon"));
    pillLayout->addWidget(picIcon);

    m_fileNameLabel = new QLabel(uiText(L"\u9009\u62e9\u56fe\u7247"), filePill);
    m_fileNameLabel->setObjectName(QStringLiteral("fileName"));
    pillLayout->addWidget(m_fileNameLabel);

    QPushButton *closeDot = new QPushButton(QStringLiteral("x"), filePill);
    closeDot->setObjectName(QStringLiteral("closeDot"));
    closeDot->setFixedSize(24, 24);
    closeDot->setCursor(Qt::PointingHandCursor);
    pillLayout->addWidget(closeDot);
    filePill->setFixedSize(240, 56);
    layout->addWidget(filePill);

    layout->addStretch(1);

    QWidget *windowControls = new QWidget(bar);
    windowControls->setObjectName(QStringLiteral("windowControls"));
    QHBoxLayout *controlLayout = new QHBoxLayout(windowControls);
    controlLayout->setContentsMargins(6, 4, 6, 4);
    controlLayout->setSpacing(6);

    QPushButton *settings = createWindowButton(uiText(L"\u2699"), QStringLiteral("settingsButton"));
    QPushButton *minimize = createWindowButton(uiText(L"\u2212"), QStringLiteral("windowButton"));
    QPushButton *maximize = createWindowButton(uiText(L"\u25a1"), QStringLiteral("windowButton"));
    QPushButton *close = createWindowButton(uiText(L"\u00d7"), QStringLiteral("closeButton"));

    controlLayout->addWidget(settings);
    controlLayout->addWidget(minimize);
    controlLayout->addWidget(maximize);
    controlLayout->addWidget(close);
    layout->addWidget(windowControls);

    connect(settings, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this,
                                 uiText(L"\u5173\u4e8e"),
                                 uiText(L"NanoPicture \u56fe\u7247\u538b\u7f29\u5de5\u5177\n\u652f\u6301\u62d6\u62fd\u5bfc\u5165\u3001\u5b9e\u65f6\u8d28\u91cf\u9884\u89c8\u548c JPG \u4fdd\u5b58\u3002"));
    });
    connect(closeDot, &QPushButton::clicked, this, &MainWindow::clearImage);
    connect(minimize, &QPushButton::clicked, this, &MainWindow::showMinimized);
    connect(maximize, &QPushButton::clicked, this, [this]() {
        isMaximized() ? showNormal() : showMaximized();
    });
    connect(close, &QPushButton::clicked, this, &MainWindow::close);

    return bar;
}

QWidget *MainWindow::buildControlPanel()
{
    QWidget *panel = new QWidget(this);
    panel->setObjectName(QStringLiteral("controlPanel"));
    panel->setFixedHeight(290);

    QHBoxLayout *outer = new QHBoxLayout(panel);
    outer->setContentsMargins(34, 24, 34, 26);
    outer->setSpacing(30);

    QWidget *left = new QWidget(panel);
    QVBoxLayout *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(18);

    QHBoxLayout *head = new QHBoxLayout;
    QLabel *lockIcon = new QLabel(QStringLiteral("#"), left);
    lockIcon->setObjectName(QStringLiteral("smallBlueIcon"));
    lockIcon->setFixedSize(28, 28);
    lockIcon->setAlignment(Qt::AlignCenter);
    head->addWidget(lockIcon);

    QLabel *caption = new QLabel(uiText(L"\u538b\u7f29\u7a0b\u5ea6"), left);
    caption->setObjectName(QStringLiteral("sectionTitle"));
    head->addWidget(caption);

    QLabel *question = new QLabel(QStringLiteral("?"), left);
    question->setObjectName(QStringLiteral("questionBadge"));
    question->setAlignment(Qt::AlignCenter);
    question->setFixedSize(22, 22);
    head->addWidget(question);
    head->addStretch();
    leftLayout->addLayout(head);

    QVBoxLayout *sliderBlock = new QVBoxLayout;
    sliderBlock->setContentsMargins(0, 0, 0, 0);
    sliderBlock->setSpacing(2);

    m_qualityBubble = new QLabel(QString::number(kDefaultQuality) + QStringLiteral("%"), left);
    m_qualityBubble->setObjectName(QStringLiteral("qualityBubble"));
    m_qualityBubble->setAlignment(Qt::AlignCenter);
    m_qualityBubble->setFixedSize(68, 38);
    sliderBlock->addWidget(m_qualityBubble, 0, Qt::AlignHCenter);

    QHBoxLayout *sliderRow = new QHBoxLayout;
    QLabel *smallLabel = new QLabel(uiText(L"\u66f4\u5c0f\u4f53\u79ef"), left);
    QLabel *qualityLabel = new QLabel(uiText(L"\u66f4\u9ad8\u753b\u8d28"), left);
    smallLabel->setObjectName(QStringLiteral("axisLabel"));
    qualityLabel->setObjectName(QStringLiteral("axisLabel"));

    m_qualitySlider = new QSlider(Qt::Horizontal, left);
    m_qualitySlider->setRange(5, 100);
    m_qualitySlider->setTickPosition(QSlider::TicksBelow);
    m_qualitySlider->setTickInterval(12);
    m_qualitySlider->setValue(kDefaultQuality);

    sliderRow->addWidget(smallLabel);
    sliderRow->addWidget(m_qualitySlider, 1);
    sliderRow->addWidget(qualityLabel);
    sliderBlock->addLayout(sliderRow);
    leftLayout->addLayout(sliderBlock);

    QWidget *metrics = new QWidget(left);
    metrics->setObjectName(QStringLiteral("metricsPanel"));
    QHBoxLayout *metricsLayout = new QHBoxLayout(metrics);
    metricsLayout->setContentsMargins(22, 16, 22, 16);
    metricsLayout->setSpacing(10);
    metricsLayout->addWidget(createMetricCard(QColor("#136cff"), QStringLiteral("O"), uiText(L"\u539f\u59cb\u5927\u5c0f"), &m_originalValue));
    metricsLayout->addWidget(createMetricCard(QColor("#12c996"), QStringLiteral("C"), uiText(L"\u538b\u7f29\u540e\u5927\u5c0f"), &m_compressedValue));
    metricsLayout->addWidget(createMetricCard(QColor("#7458f4"), QStringLiteral("D"), uiText(L"\u51cf\u5c11\u5927\u5c0f"), &m_savedValue));
    metricsLayout->addWidget(createMetricCard(QColor("#ff980e"), QStringLiteral("%"), uiText(L"\u51cf\u5c11\u6bd4\u4f8b"), &m_ratioValue));
    leftLayout->addWidget(metrics);

    m_statusLabel = new QLabel(left);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    leftLayout->addWidget(m_statusLabel);

    outer->addWidget(left, 1);

    QFrame *separator = new QFrame(panel);
    separator->setObjectName(QStringLiteral("verticalSeparator"));
    separator->setFixedWidth(1);
    outer->addWidget(separator);

    QWidget *right = new QWidget(panel);
    right->setFixedWidth(370);
    QVBoxLayout *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 20, 0, 20);
    rightLayout->setSpacing(16);

    QLabel *saveLabel = new QLabel(uiText(L"\u4fdd\u5b58\u5230"), right);
    saveLabel->setObjectName(QStringLiteral("saveLabel"));
    rightLayout->addWidget(saveLabel);

    QHBoxLayout *pathRow = new QHBoxLayout;
    pathRow->setSpacing(0);
    m_outputEdit = new QLineEdit(right);
    m_outputEdit->setObjectName(QStringLiteral("pathEdit"));
    QString desktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (desktop.isEmpty()) {
        desktop = QDir::homePath();
    }
    m_outputEdit->setText(QDir::toNativeSeparators(desktop));
    QPushButton *folder = new QPushButton(QStringLiteral("..."), right);
    folder->setObjectName(QStringLiteral("folderButton"));
    folder->setFixedSize(56, 52);
    pathRow->addWidget(m_outputEdit, 1);
    pathRow->addWidget(folder);
    rightLayout->addLayout(pathRow);

    m_saveButton = new QPushButton(uiText(L"\u2193  \u4fdd\u5b58\u56fe\u7247"), right);
    m_saveButton->setObjectName(QStringLiteral("primaryButton"));
    m_saveButton->setCursor(Qt::PointingHandCursor);
    m_saveButton->setFixedHeight(72);
    rightLayout->addWidget(m_saveButton);
    rightLayout->addStretch();

    outer->addWidget(right);

    connect(m_qualitySlider, &QSlider::valueChanged, this, &MainWindow::updateCompression);
    connect(folder, &QPushButton::clicked, this, &MainWindow::chooseOutputDir);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::saveImage);

    refreshMetrics();
    return panel;
}

QWidget *MainWindow::createMetricCard(const QColor &iconColor,
                                      const QString &icon,
                                      const QString &label,
                                      QLabel **valueLabel)
{
    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("metricCard"));

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(10, 0, 10, 0);
    layout->setSpacing(12);

    QLabel *iconBox = new QLabel(icon, card);
    iconBox->setAlignment(Qt::AlignCenter);
    iconBox->setFixedSize(40, 40);
    iconBox->setStyleSheet(QStringLiteral("QLabel { color: white; border-radius: 8px; font-size: 18px; font-weight: 700; background: %1; }").arg(iconColor.name()));
    layout->addWidget(iconBox);

    QVBoxLayout *texts = new QVBoxLayout;
    texts->setContentsMargins(0, 0, 0, 0);
    texts->setSpacing(2);
    QLabel *labelWidget = new QLabel(label, card);
    labelWidget->setObjectName(QStringLiteral("metricLabel"));
    *valueLabel = new QLabel(QStringLiteral("--"), card);
    (*valueLabel)->setObjectName(QStringLiteral("metricValue"));
    texts->addWidget(labelWidget);
    texts->addWidget(*valueLabel);
    layout->addLayout(texts);
    return card;
}

QPushButton *MainWindow::createWindowButton(const QString &text, const QString &objectName)
{
    QPushButton *button = new QPushButton(text, this);
    button->setObjectName(objectName);
    button->setFixedSize(38, 38);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

void MainWindow::applyStyle()
{
    if (m_preview) {
        m_preview->setDarkTheme(m_isDarkTheme);
    }

    const QString shellBg = m_isDarkTheme
        ? QStringLiteral("qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #0b1020, stop:0.5 #111827, stop:1 #050812)")
        : QStringLiteral("qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #f8fbff, stop:0.45 #eef5ff, stop:1 #f7fbff)");
    const QString panelBg = m_isDarkTheme ? QStringLiteral("rgba(15, 23, 42, 225)") : QStringLiteral("rgba(255, 255, 255, 190)");
    const QString pillBg = m_isDarkTheme ? QStringLiteral("rgba(15, 23, 42, 210)") : QStringLiteral("rgba(255, 255, 255, 180)");
    const QString metricsBg = m_isDarkTheme ? QStringLiteral("rgba(30, 41, 59, 210)") : QStringLiteral("rgba(246, 249, 255, 190)");
    const QString text = m_isDarkTheme ? QStringLiteral("#f8fafc") : QStringLiteral("#07111f");
    const QString muted = m_isDarkTheme ? QStringLiteral("#cbd5e1") : QStringLiteral("#53647e");
    const QString border = m_isDarkTheme ? QStringLiteral("#475569") : QStringLiteral("#c9d6ea");
    const QString fieldBg = m_isDarkTheme ? QStringLiteral("#0f172a") : QStringLiteral("#f9fbff");
    const QString sliderBg = m_isDarkTheme ? QStringLiteral("#334155") : QStringLiteral("#cbd7ea");
    const QString separator = m_isDarkTheme ? QStringLiteral("#334155") : QStringLiteral("#d3deee");
    const QString controlsBg = m_isDarkTheme ? QStringLiteral("rgba(15, 23, 42, 65)") : QStringLiteral("rgba(255, 255, 255, 145)");

    QString sheet = QStringLiteral(R"(
        QWidget#shell { background: __SHELL__; border: 1px solid __BORDER__; border-radius: 22px; }
        QWidget#titleBar { background: transparent; }
        QLabel#appTitle { color: __TEXT__; font-size: 28px; font-weight: 800; }
        QWidget#filePill { background: __PILL__; border: 1px solid __BORDER__; border-radius: 18px; }
        QLabel#pillIcon { color: #8b7cff; font-size: 18px; font-weight: 800; }
        QLabel#fileName { color: __TEXT__; font-size: 18px; font-weight: 700; }
        QPushButton#closeDot {
            color: __MUTED__; background: __SLIDER__; border: none;
            border-radius: 12px; font-size: 16px; font-weight: 700;
        }
        QPushButton#closeDot:hover { color: white; background: #475569; }
        QWidget#windowControls {
            background: __CONTROLS__;
            border: 1px solid __BORDER__;
            border-radius: 16px;
        }
        QPushButton#windowButton, QPushButton#settingsButton, QPushButton#closeButton {
            color: __TEXT__; border: none; background: transparent; font-size: 21px; font-weight: 700;
        }
        QPushButton#settingsButton { font-size: 20px; }
        QPushButton#windowButton:hover, QPushButton#settingsButton:hover { background: __SLIDER__; border-radius: 12px; }
        QPushButton#closeButton:hover { color: white; background: #e5484d; border-radius: 12px; }
        QWidget#controlPanel { background: __PANEL__; border: 1px solid __BORDER__; border-radius: 20px; }
        QLabel#sectionTitle, QLabel#saveLabel { color: __TEXT__; font-size: 20px; font-weight: 800; }
        QLabel#smallBlueIcon { color: #1467f2; font-size: 24px; font-weight: 900; }
        QLabel#questionBadge { background: __SLIDER__; color: __MUTED__; border-radius: 11px; font-weight: 800; }
        QLabel#axisLabel { color: __MUTED__; font-size: 15px; font-weight: 600; }
        QLabel#qualityBubble { color: white; background: #125cff; border-radius: 11px; font-size: 17px; font-weight: 800; }
        QSlider::groove:horizontal { height: 8px; background: __SLIDER__; border-radius: 4px; }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #83d3ff, stop:1 #1264ff);
            border-radius: 4px;
        }
        QSlider::handle:horizontal {
            width: 28px; height: 28px; margin: -11px 0; border-radius: 14px;
            background: #1264ff; border: 4px solid white;
        }
        QWidget#metricsPanel { background: __METRICS__; border-radius: 12px; }
        QWidget#metricCard { background: transparent; }
        QLabel#metricLabel { color: __MUTED__; font-size: 13px; font-weight: 600; }
        QLabel#metricValue { color: __TEXT__; font-size: 21px; font-weight: 900; }
        QLabel#statusLabel { color: __MUTED__; font-size: 14px; padding-left: 6px; }
        QFrame#verticalSeparator { background: __SEPARATOR__; border: none; }
        QLineEdit#pathEdit {
            color: __TEXT__; background: __FIELD__; border: 1px solid __BORDER__;
            border-top-left-radius: 9px; border-bottom-left-radius: 9px; padding: 0 16px; font-size: 17px;
        }
        QPushButton#folderButton {
            color: __TEXT__; background: __FIELD__; border: 1px solid __BORDER__; border-left: none;
            border-top-right-radius: 9px; border-bottom-right-radius: 9px; font-size: 18px; font-weight: 800;
        }
        QPushButton#primaryButton {
            color: white; background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #178dff, stop:1 #0a53f5);
            border: 1px solid #1b6fff; border-radius: 10px; font-size: 22px; font-weight: 900;
        }
        QPushButton#primaryButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #26a0ff, stop:1 #1164ff);
        }
        QPushButton#primaryButton:disabled { background: #a8b8d5; border-color: #a8b8d5; }
    )");

    sheet.replace(QStringLiteral("__SHELL__"), shellBg);
    sheet.replace(QStringLiteral("__PANEL__"), panelBg);
    sheet.replace(QStringLiteral("__PILL__"), pillBg);
    sheet.replace(QStringLiteral("__METRICS__"), metricsBg);
    sheet.replace(QStringLiteral("__TEXT__"), text);
    sheet.replace(QStringLiteral("__MUTED__"), muted);
    sheet.replace(QStringLiteral("__BORDER__"), border);
    sheet.replace(QStringLiteral("__FIELD__"), fieldBg);
    sheet.replace(QStringLiteral("__SLIDER__"), sliderBg);
    sheet.replace(QStringLiteral("__SEPARATOR__"), separator);
    sheet.replace(QStringLiteral("__CONTROLS__"), controlsBg);
    setStyleSheet(sheet);
}

bool MainWindow::detectSystemDarkTheme() const
{
#ifdef Q_OS_WIN
    QSettings settings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                       QSettings::NativeFormat);
    return settings.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#else
    return palette().color(QPalette::Window).lightness() < 128;
#endif
}

QPixmap MainWindow::createAppIcon() const
{
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRectF rect(1, 1, 46, 46);
    QLinearGradient gradient(rect.topLeft(), rect.bottomRight());
    gradient.setColorAt(0, QColor("#63d6ff"));
    gradient.setColorAt(1, QColor("#125cff"));
    painter.setPen(QPen(QColor("#6fc4ff"), 1));
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect, 10, 10);

    painter.setBrush(QColor(255, 255, 255, 235));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QRectF(13, 12, 7, 7));
    QPainterPath mountain;
    mountain.moveTo(10, 34);
    mountain.lineTo(21, 23);
    mountain.lineTo(28, 30);
    mountain.lineTo(34, 21);
    mountain.lineTo(40, 34);
    mountain.closeSubpath();
    painter.drawPath(mountain);
    painter.setBrush(QColor("#1f71ff"));
    QPainterPath cut;
    cut.moveTo(21, 23);
    cut.lineTo(25, 27);
    cut.lineTo(18, 27);
    cut.closeSubpath();
    painter.drawPath(cut);
    return pixmap;
}

void MainWindow::openImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        uiText(L"\u9009\u62e9\u56fe\u7247"),
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        QStringLiteral("Images (*.jpg *.jpeg *.png *.bmp *.webp *.tif *.tiff)"));

    if (!path.isEmpty()) {
        handlePath(path);
    }
}

void MainWindow::clearImage()
{
    m_originalImage = QImage();
    m_compressedImage = QImage();
    m_compressedBytes.clear();
    m_currentPath.clear();
    m_originalBytes = 0;

    m_preview->setImages(QImage(), QImage());
    m_preview->setInfo(QString(), QString(), QString());
    m_preview->setFileName(QString());
    m_preview->setZoom(100);
    m_qualitySlider->setValue(kDefaultQuality);
    setFileNameText(uiText(L"\u9009\u62e9\u56fe\u7247"));
    refreshMetrics();
    setStatus(uiText(L"\u5df2\u5173\u95ed\u5f53\u524d\u56fe\u7247\uff0c\u53ef\u7ee7\u7eed\u62d6\u5165\u65b0\u56fe\u7247"));
}

void MainWindow::chooseOutputDir()
{
    const QString dir = QFileDialog::getExistingDirectory(this,
                                                         uiText(L"\u9009\u62e9\u4fdd\u5b58\u76ee\u5f55"),
                                                         m_outputEdit->text());
    if (!dir.isEmpty()) {
        m_outputEdit->setText(QDir::toNativeSeparators(dir));
    }
}

void MainWindow::handlePath(const QString &path)
{
    if (!isSupportedImage(path)) {
        setStatus(uiText(L"\u4e0d\u652f\u6301\u7684\u56fe\u7247\u683c\u5f0f\uff0c\u8bf7\u9009\u62e9 JPG\u3001PNG\u3001BMP\u3001WEBP \u6216 TIFF\u3002"), true);
        return;
    }

    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull()) {
        setStatus(uiText(L"\u56fe\u7247\u8bfb\u53d6\u5931\u8d25\uff1a") + reader.errorString(), true);
        return;
    }

    QFileInfo info(path);
    m_currentPath = path;
    m_originalImage = image;
    m_originalBytes = info.size();
    setFileNameText(info.fileName());
    m_preview->setFileName(info.fileName());
    updateCompression();
}

void MainWindow::updateCompression()
{
    const int quality = m_qualitySlider->value();
    m_qualityBubble->setText(QString::number(quality) + QStringLiteral("%"));
    m_preview->setZoom(100);

    if (m_originalImage.isNull()) {
        m_compressedBytes.clear();
        m_compressedImage = QImage();
        refreshMetrics();
        return;
    }

    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    QImage jpegImage = imageForJpeg(m_originalImage);
    const bool encoded = jpegImage.save(&buffer, "JPG", quality);
    buffer.close();

    QImage preview;
    const bool decoded = encoded && preview.loadFromData(data, "JPG");
    const QString dimensions = QStringLiteral("%1 x %2").arg(m_originalImage.width()).arg(m_originalImage.height());

    if (!encoded || !decoded || preview.isNull()) {
        m_compressedBytes.clear();
        m_compressedImage = jpegImage;
        m_preview->setImages(m_originalImage, m_compressedImage);
        m_preview->setInfo(formatBytes(m_originalBytes), uiText(L"\u9884\u89c8\u5931\u8d25"), dimensions);
        refreshMetrics();
        setStatus(uiText(L"JPG \u63d2\u4ef6\u4e0d\u53ef\u7528\uff0c\u5df2\u663e\u793a\u539f\u56fe\uff1b\u8bf7\u91cd\u65b0\u6784\u5efa\u4ee5\u90e8\u7f72 Qt imageformats \u63d2\u4ef6\u3002"), true);
        return;
    }

    m_compressedBytes = data;
    m_compressedImage = preview;
    m_preview->setImages(m_originalImage, m_compressedImage);
    m_preview->setInfo(formatBytes(m_originalBytes), formatBytes(m_compressedBytes.size()), dimensions);

    refreshMetrics();
    setStatus(uiText(L"\u62d6\u52a8\u6ed1\u5757\u6216\u62d6\u52a8\u4e2d\u95f4\u7ebf\uff0c\u5b9e\u65f6\u9884\u89c8\u6548\u679c"));
}

void MainWindow::saveImage()
{
    if (m_compressedBytes.isEmpty()) {
        setStatus(uiText(L"\u8bf7\u5148\u5bfc\u5165\u4e00\u5f20\u56fe\u7247\u3002"), true);
        return;
    }

    const QString outputPath = makeOutputPath();
    if (outputPath.isEmpty()) {
        setStatus(uiText(L"\u4fdd\u5b58\u76ee\u5f55\u65e0\u6548\u3002"), true);
        return;
    }

    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly)) {
        setStatus(uiText(L"\u4fdd\u5b58\u5931\u8d25\uff1a") + file.errorString(), true);
        return;
    }

    file.write(m_compressedBytes);
    file.close();
    setStatus(uiText(L"\u5df2\u4fdd\u5b58\uff1a") + QDir::toNativeSeparators(outputPath));
}

QString MainWindow::makeOutputPath() const
{
    QFileInfo source(m_currentPath);
    QDir dir(QDir::fromNativeSeparators(m_outputEdit->text().trimmed()));
    if (!dir.exists()) {
        return QString();
    }

    QString stem = source.completeBaseName();
    if (stem.isEmpty()) {
        stem = QStringLiteral("image");
    }

    QString candidate = dir.filePath(stem + QStringLiteral("_compressed.jpg"));
    int index = 1;
    while (QFileInfo::exists(candidate)) {
        candidate = dir.filePath(QStringLiteral("%1_compressed_%2.jpg").arg(stem).arg(index++));
    }
    return candidate;
}

QImage MainWindow::imageForJpeg(const QImage &image) const
{
    if (!image.hasAlphaChannel()) {
        return image.convertToFormat(QImage::Format_RGB888);
    }

    QImage filled(image.size(), QImage::Format_RGB888);
    filled.fill(Qt::white);
    QPainter painter(&filled);
    painter.drawImage(0, 0, image);
    return filled;
}

QString MainWindow::formatBytes(qint64 bytes) const
{
    const double kb = bytes / 1024.0;
    if (kb < 1024.0) {
        return QStringLiteral("%1 KB").arg(kb, 0, 'f', kb < 10 ? 1 : 0);
    }
    const double mb = kb / 1024.0;
    return QStringLiteral("%1 MB").arg(mb, 0, 'f', 2);
}

void MainWindow::refreshMetrics()
{
    if (m_originalImage.isNull() || m_originalBytes <= 0 || m_compressedBytes.isEmpty()) {
        m_originalValue->setText(QStringLiteral("--"));
        m_compressedValue->setText(QStringLiteral("--"));
        m_savedValue->setText(QStringLiteral("--"));
        m_ratioValue->setText(QStringLiteral("--"));
        m_saveButton->setEnabled(false);
        return;
    }

    const qint64 compressed = m_compressedBytes.size();
    const qint64 saved = qMax<qint64>(0, m_originalBytes - compressed);
    const double ratio = m_originalBytes > 0 ? saved * 100.0 / m_originalBytes : 0.0;

    m_originalValue->setText(formatBytes(m_originalBytes));
    m_compressedValue->setText(formatBytes(compressed));
    m_savedValue->setText(formatBytes(saved));
    m_ratioValue->setText(QStringLiteral("%1%").arg(ratio, 0, 'f', 1));
    m_ratioValue->setStyleSheet(QStringLiteral("color: #0ca24f;"));
    m_saveButton->setEnabled(true);
}

void MainWindow::setStatus(const QString &message, bool warning)
{
    m_statusLabel->setText(QStringLiteral("i  ") + message);
    if (warning) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #ef4444;"));
        return;
    }
    m_statusLabel->setStyleSheet(m_isDarkTheme ? QStringLiteral("color: #cbd5e1;")
                                               : QStringLiteral("color: #53647e;"));
}

void MainWindow::setFileNameText(const QString &name)
{
    const QString display = name.size() > 18 ? name.left(8) + QStringLiteral("...") + name.right(7) : name;
    m_fileNameLabel->setText(display);
}

bool MainWindow::isSupportedImage(const QString &path) const
{
    QFileInfo info(path);
    return info.isFile() && supportedExtensions().contains(info.suffix().toLower());
}

#ifdef Q_OS_WIN
bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, long *result)
{
    Q_UNUSED(eventType)
    Q_UNUSED(result)

    MSG *msg = static_cast<MSG *>(message);
    if (msg && msg->message == WM_SETTINGCHANGE) {
        const bool darkTheme = detectSystemDarkTheme();
        if (darkTheme != m_isDarkTheme) {
            m_isDarkTheme = darkTheme;
            applyStyle();
            setStatus(uiText(L"\u5df2\u6839\u636e\u7cfb\u7edf\u5207\u6362\u4e3b\u9898"));
        }
    }
    return false;
}
#endif

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_titleBar->geometry().contains(event->pos())) {
        m_windowDragging = true;
        m_dragOffset = event->globalPos() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_windowDragging && !isMaximized()) {
        move(event->globalPos() - m_dragOffset);
        event->accept();
        return;
    }
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    m_windowDragging = false;
    QMainWindow::mouseReleaseEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        return;
    }

    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && isSupportedImage(urls.first().toLocalFile())) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty()) {
        return;
    }
    handlePath(urls.first().toLocalFile());
    event->acceptProposedAction();
}
