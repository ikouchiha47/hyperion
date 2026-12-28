#include "nativewebview.h"
#include "nativewebview_p.h"

#include <QQuickWindow>
#include <QWindow>
#include <QDebug>

NativeWebView::NativeWebView(QQuickItem *parent)
    : QQuickItem(parent)
    , d(new NativeWebViewPrivate(this))
{
    setFlag(ItemHasContents, false);
    setFlag(ItemIsFocusScope, false);
}

NativeWebView::~NativeWebView()
{
    delete d;
    d = nullptr;
}

void NativeWebView::setUrl(const QUrl &url)
{
    if (m_url == url)
        return;
    m_url = url;
    emit urlChanged();
    d->setUrl(url);
}

void NativeWebView::loadUrl(const QString &text)
{
    const QString s = text.trimmed();
    if (s.isEmpty())
        return;

    QUrl target;
    if (s.startsWith(QLatin1String("about:")) || s.startsWith(QLatin1String("data:"))
        || s.startsWith(QLatin1String("http://")) || s.startsWith(QLatin1String("https://"))
        || s.startsWith(QLatin1String("file://"))) {
        target = QUrl(s);
    } else if (s.contains(QLatin1Char(' ')) || !s.contains(QLatin1Char('.'))) {
        target = QUrl(QStringLiteral("https://duckduckgo.com/?q=")
                      + QString::fromLatin1(QUrl::toPercentEncoding(s)));
    } else {
        target = QUrl(QStringLiteral("https://") + s);
    }
    setUrl(target);
}

void NativeWebView::goBack()
{
    d->goBack();
}

void NativeWebView::goForward()
{
    d->goForward();
}

void NativeWebView::reload()
{
    d->reload();
}

void NativeWebView::setTitleFromPlatform(const QString &title)
{
    if (m_title == title)
        return;
    m_title = title;
    emit titleChanged();
}

void NativeWebView::setUrlFromPlatform(const QUrl &url)
{
    if (m_url == url)
        return;
    m_url = url;
    emit urlChanged();
}

void NativeWebView::setLoadingFromPlatform(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void NativeWebView::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    syncGeometry();
}

void NativeWebView::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange) {
        if (window()) {
            disconnect(window(), nullptr, this, nullptr);
        }
        d->setWindow(value.window);
        if (value.window) {
            connect(value.window, &QWindow::widthChanged, this, [this]() { syncGeometry(); });
            connect(value.window, &QWindow::heightChanged, this, [this]() { syncGeometry(); });
            connect(value.window, &QWindow::visibleChanged, this, [this](bool) { syncGeometry(); });
        }
        syncGeometry();
    }
}

void NativeWebView::syncGeometry()
{
    if (!d || !window())
        return;
    const QRectF sceneRect = mapRectToScene(QRectF(0, 0, width(), height()));
    d->setGeometry(sceneRect);
}
