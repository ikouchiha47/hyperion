#include "nativewebview_p.h"
#include "nativewebview.h"

#include <QGuiApplication>
#include <QQuickWindow>
#include <QTimer>
#include <QDebug>

// Qt's `signals` macro conflicts with GTK/GIO struct fields named `signals`.
#undef signals
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <webkit2/webkit2.h>
#include <X11/Xlib.h>

namespace {
bool g_gtkReady = false;

bool ensureGtk()
{
    if (g_gtkReady)
        return true;
    int argc = 0;
    char **argv = nullptr;
    g_gtkReady = gtk_init_check(&argc, &argv);
    return g_gtkReady;
}

void onLoadChanged(WebKitWebView *view, WebKitLoadEvent ev, gpointer data)
{
    auto *q = static_cast<NativeWebView *>(data);
    if (ev == WEBKIT_LOAD_STARTED) {
        q->setLoadingFromPlatform(true);
    } else if (ev == WEBKIT_LOAD_FINISHED) {
        q->setLoadingFromPlatform(false);
        const gchar *title = webkit_web_view_get_title(view);
        if (title)
            q->setTitleFromPlatform(QString::fromUtf8(title));
        const gchar *uri = webkit_web_view_get_uri(view);
        if (uri)
            q->setUrlFromPlatform(QUrl(QString::fromUtf8(uri)));
    }
}

void onTitle(GObject *object, GParamSpec *, gpointer data)
{
    auto *q = static_cast<NativeWebView *>(data);
    const gchar *title = webkit_web_view_get_title(WEBKIT_WEB_VIEW(object));
    if (title)
        q->setTitleFromPlatform(QString::fromUtf8(title));
}

void onUri(GObject *object, GParamSpec *, gpointer data)
{
    auto *q = static_cast<NativeWebView *>(data);
    const gchar *uri = webkit_web_view_get_uri(WEBKIT_WEB_VIEW(object));
    if (uri)
        q->setUrlFromPlatform(QUrl(QString::fromUtf8(uri)));
}
} // namespace

NativeWebViewPrivate::NativeWebViewPrivate(NativeWebView *q)
    : q(q)
{
    pump = new QTimer(q);
    pump->setInterval(4);
    QObject::connect(pump, &QTimer::timeout, []() {
        while (g_main_context_pending(nullptr))
            g_main_context_iteration(nullptr, FALSE);
    });
    pump->start();
}

NativeWebViewPrivate::~NativeWebViewPrivate()
{
    if (pump)
        pump->stop();
    if (gtkWindow) {
        gtk_widget_destroy(GTK_WIDGET(gtkWindow));
        gtkWindow = nullptr;
        gtkWebView = nullptr;
        childXid = 0;
    }
    if (xDisplay) {
        XCloseDisplay(static_cast<Display *>(xDisplay));
        xDisplay = nullptr;
    }
}

void NativeWebViewPrivate::setWindow(QQuickWindow *w)
{
    window = w;
}

void NativeWebViewPrivate::createWebView()
{
    if (created || !window)
        return;
    if (QGuiApplication::platformName() != QLatin1String("xcb")) {
        qWarning() << "Hyperion Lean: Linux WebKitGTK embedding currently requires QT_QPA_PLATFORM=xcb (X11/XWayland)";
        return;
    }
    if (!ensureGtk()) {
        qWarning() << "Hyperion Lean: gtk_init_check failed";
        return;
    }
    const WId parent = window->winId();
    if (!parent)
        return;

    GtkWidget *win = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(win), 800, 600);
    GtkWidget *wv = webkit_web_view_new();
    gtk_container_add(GTK_CONTAINER(win), wv);
    g_signal_connect(wv, "load-changed", G_CALLBACK(onLoadChanged), q);
    g_signal_connect(wv, "notify::title", G_CALLBACK(onTitle), q);
    g_signal_connect(wv, "notify::uri", G_CALLBACK(onUri), q);

    gtk_widget_realize(win);
    GdkWindow *gw = gtk_widget_get_window(win);
    if (!gw) {
        qWarning() << "Hyperion Lean: failed to realize GTK window";
        gtk_widget_destroy(win);
        return;
    }
    gtk_widget_show_all(win);

    Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        qWarning() << "Hyperion Lean: XOpenDisplay failed";
        gtk_widget_destroy(win);
        return;
    }
    const unsigned long child = gdk_x11_window_get_xid(gw);
    XReparentWindow(dpy, child, static_cast<Window>(parent), 0, 0);
    XMapWindow(dpy, child);
    XFlush(dpy);

    gtkWindow = win;
    gtkWebView = wv;
    xDisplay = dpy;
    childXid = child;
    created = true;

    if (pendingUrl.isValid())
        setUrl(pendingUrl);
    updateFrame();
}

void NativeWebViewPrivate::updateFrame()
{
    if (!created || !window || !xDisplay)
        return;
    Display *dpy = static_cast<Display *>(xDisplay);
    const double dpr = window->effectiveDevicePixelRatio();
    const int x = qRound(geometry.x() * dpr);
    const int y = qRound(geometry.y() * dpr);
    const int w = qMax(1, qRound(geometry.width() * dpr));
    const int h = qMax(1, qRound(geometry.height() * dpr));
    XMoveResizeWindow(dpy, childXid, x, y, static_cast<unsigned int>(w), static_cast<unsigned int>(h));
    XRaiseWindow(dpy, childXid);
    XFlush(dpy);
}

void NativeWebViewPrivate::setGeometry(const QRectF &sceneRect)
{
    geometry = sceneRect;
    if (!created)
        createWebView();
    updateFrame();
}

void NativeWebViewPrivate::setUrl(const QUrl &url)
{
    pendingUrl = url;
    if (!created)
        createWebView();
    if (!created)
        return;
    const QString s = url.toString();
    auto *wv = WEBKIT_WEB_VIEW(static_cast<GtkWidget *>(gtkWebView));
    if (s == QLatin1String("about:blank")) {
        webkit_web_view_load_html(wv, "<html><body style=\"background:#ffffff\"></body></html>", "about:blank");
        return;
    }
    webkit_web_view_load_uri(wv, s.toUtf8().constData());
}

void NativeWebViewPrivate::goBack()
{
    if (!created)
        return;
    webkit_web_view_go_back(WEBKIT_WEB_VIEW(static_cast<GtkWidget *>(gtkWebView)));
}

void NativeWebViewPrivate::goForward()
{
    if (!created)
        return;
    webkit_web_view_go_forward(WEBKIT_WEB_VIEW(static_cast<GtkWidget *>(gtkWebView)));
}

void NativeWebViewPrivate::reload()
{
    if (!created)
        return;
    webkit_web_view_reload(WEBKIT_WEB_VIEW(static_cast<GtkWidget *>(gtkWebView)));
}
