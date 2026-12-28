#pragma once

#include <QQuickItem>
#include <QRectF>
#include <QUrl>

class QQuickWindow;
class QTimer;
class NativeWebView;

class NativeWebViewPrivate {
public:
    explicit NativeWebViewPrivate(NativeWebView *q);
    ~NativeWebViewPrivate();

    void setWindow(QQuickWindow *window);
    void setGeometry(const QRectF &sceneRect);
    void setUrl(const QUrl &url);
    void goBack();
    void goForward();
    void reload();

    NativeWebView *q = nullptr;
    QQuickWindow *window = nullptr;
    QRectF geometry;
    QUrl pendingUrl;

#ifdef Q_OS_MACOS
    void *webView = nullptr;      // WKWebView*
    void *navDelegate = nullptr;  // HyperionNavDelegate*
    bool created = false;

    void createWebView();
    void updateFrame();
#elif defined(Q_OS_LINUX)
    void *gtkWindow = nullptr;
    void *gtkWebView = nullptr;
    void *xDisplay = nullptr;
    unsigned long childXid = 0;
    QTimer *pump = nullptr;
    bool created = false;

    void createWebView();
    void updateFrame();
#endif
};
