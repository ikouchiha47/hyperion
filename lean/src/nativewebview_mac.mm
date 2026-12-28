#include "nativewebview_p.h"
#include "nativewebview.h"

#include <QQuickWindow>
#include <QDebug>

#import <WebKit/WebKit.h>
#import <Cocoa/Cocoa.h>

@interface HyperionNavDelegate : NSObject <WKNavigationDelegate>
@property (nonatomic, assign) NativeWebView *target;
@end

@implementation HyperionNavDelegate
- (void)webView:(WKWebView *)webView didStartProvisionalNavigation:(WKNavigation *)navigation
{
    if (self.target)
        self.target->setLoadingFromPlatform(true);
}

- (void)webView:(WKWebView *)webView didFinishNavigation:(WKNavigation *)navigation
{
    if (!self.target)
        return;
    self.target->setLoadingFromPlatform(false);
    if (webView.title)
        self.target->setTitleFromPlatform(QString::fromNSString(webView.title));
    if (webView.URL && webView.URL.absoluteString)
        self.target->setUrlFromPlatform(QUrl(QString::fromNSString(webView.URL.absoluteString)));
}

- (void)webView:(WKWebView *)webView didFailNavigation:(WKNavigation *)navigation withError:(NSError *)error
{
    if (self.target)
        self.target->setLoadingFromPlatform(false);
}

- (void)webView:(WKWebView *)webView didFailProvisionalNavigation:(WKNavigation *)navigation withError:(NSError *)error
{
    if (self.target)
        self.target->setLoadingFromPlatform(false);
}
@end

NativeWebViewPrivate::NativeWebViewPrivate(NativeWebView *q)
    : q(q)
{
}

NativeWebViewPrivate::~NativeWebViewPrivate()
{
    if (webView) {
        WKWebView *wv = (WKWebView *)webView;
        wv.navigationDelegate = nil;
        [wv removeFromSuperview];
        [wv release];
        webView = nullptr;
    }
    if (navDelegate) {
        HyperionNavDelegate *del = (HyperionNavDelegate *)navDelegate;
        [del release];
        navDelegate = nullptr;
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
    WId wid = window->winId();
    if (!wid)
        return;
    NSView *root = (NSView *)(void *)wid;
    if (!root)
        return;

    WKWebViewConfiguration *cfg = [[WKWebViewConfiguration alloc] init];
    WKWebView *wv = [[WKWebView alloc] initWithFrame:NSZeroRect configuration:cfg];
    [cfg release];
    HyperionNavDelegate *del = [[HyperionNavDelegate alloc] init];
    del.target = q;
    wv.navigationDelegate = del;
    wv.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [root addSubview:wv];

    webView = (void *)wv;
    navDelegate = (void *)del;
    created = true;
}

void NativeWebViewPrivate::updateFrame()
{
    if (!created || !window)
        return;
    NSView *root = (NSView *)(void *)window->winId();
    WKWebView *wv = (WKWebView *)webView;
    if (!root || !wv)
        return;
    NSRect bounds = root.bounds;
    const double sx = window->width() > 0 ? bounds.size.width / double(window->width()) : 1.0;
    const double sy = window->height() > 0 ? bounds.size.height / double(window->height()) : 1.0;
    NSRect frame;
    frame.origin.x = geometry.x() * sx;
    frame.size.width = qMax<qreal>(1.0, geometry.width()) * sx;
    frame.size.height = qMax<qreal>(1.0, geometry.height()) * sy;
    if (root.isFlipped)
        frame.origin.y = geometry.y() * sy;
    else
        frame.origin.y = bounds.size.height - (geometry.y() * sy + frame.size.height);
    [wv setFrame:frame];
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
    WKWebView *wv = (WKWebView *)webView;
    const QString s = url.toString();
    if (s == QLatin1String("about:blank")) {
        [wv loadHTMLString:@"<html><body style=\"background:#ffffff\"></body></html>" baseURL:nil];
        return;
    }
    NSURL *nsurl = [NSURL URLWithString:QString::fromUtf8(s.toUtf8()).toNSString()];
    if (!nsurl)
        return;
    NSURLRequest *req = [NSURLRequest requestWithURL:nsurl];
    [wv loadRequest:req];
}

void NativeWebViewPrivate::goBack()
{
    if (!created)
        return;
    WKWebView *wv = (WKWebView *)webView;
    if ([wv canGoBack])
        [wv goBack];
}

void NativeWebViewPrivate::goForward()
{
    if (!created)
        return;
    WKWebView *wv = (WKWebView *)webView;
    if ([wv canGoForward])
        [wv goForward];
}

void NativeWebViewPrivate::reload()
{
    if (!created)
        return;
    WKWebView *wv = (WKWebView *)webView;
    [wv reload];
}
