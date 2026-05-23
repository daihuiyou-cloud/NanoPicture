#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("图片压缩工具"));
    QApplication::setOrganizationName(QStringLiteral("NanoPicture"));
    QApplication::addLibraryPath(QCoreApplication::applicationDirPath());
    QApplication::addLibraryPath(QCoreApplication::applicationDirPath() + QDir::separator() + QStringLiteral("plugins"));

    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPointSize(10);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}
