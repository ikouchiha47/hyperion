#pragma once

#include <QQuickItem>
#include <QString>
#include <QUrl>

class NativeWebViewPrivate;

class NativeWebView : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QUrl url READ url WRITE setUrl NOTIFY urlChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    explicit NativeWebView(QQuickItem *parent = nullptr);
    ~NativeWebView() override;

    QUrl url() const { return m_url; }
    void setUrl(const QUrl &url);

    QString title() const { return m_title; }
    bool loading() const { return m_loading; }

    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void loadUrl(const QString &text);

    // Platform callbacks
    void setTitleFromPlatform(const QString &title);
    void setUrlFromPlatform(const QUrl &url);
    void setLoadingFromPlatform(bool loading);

signals:
    void urlChanged();
    void titleChanged();
    void loadingChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    friend class NativeWebViewPrivate;
    void syncGeometry();

    NativeWebViewPrivate *d = nullptr;
    QUrl m_url;
    QString m_title;
    bool m_loading = false;
};
