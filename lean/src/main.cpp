#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QtQml>

#include "nativewebview.h"

int main(int argc, char **argv)
{
#ifdef Q_OS_LINUX
    // WebKitGTK embedding uses X11 child-window embedding; use xcb when X11/XWayland is available.
    if (!qEnvironmentVariableIsEmpty("DISPLAY") && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "xcb");
    if (qEnvironmentVariableIsEmpty("WEBKIT_DISABLE_DMABUF_RENDERER"))
        qputenv("WEBKIT_DISABLE_DMABUF_RENDERER", "1");
#endif

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Hyperion Lean"));
    QGuiApplication::setOrganizationName(QStringLiteral("Hyperion"));

    qmlRegisterType<NativeWebView>("Hyperion", 1, 0, "NativeWebView");

    QString startUrl = QStringLiteral("about:blank");
    if (argc > 1 && argv[1] && argv[1][0] != '-')
        startUrl = QString::fromLocal8Bit(argv[1]);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("initialUrl"), startUrl);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;
    return app.exec();
}
