# Hyperion Lean (Qt6 QML + native WebKit)

Small prototype branch for the Arc-like browser experiment:

- **UI:** one shared QML shell (`lean/qml/main.qml`), no QtWebEngine, no Qt Quick Controls (only `QtQuick`, `QtQuick.Window`, `QtQml`).
- **Engine:** native system WebKit per OS behind `NativeWebView`:
  - macOS: `WKWebView` embedded as an `NSView` subview (`nativewebview_mac.mm`).
  - Linux: `WebKitGTK` (`webkit2gtk-4.1`) embedded via X11 child-window reparenting (`nativewebview_linux.cpp`), currently X11/XWayland (`QT_QPA_PLATFORM=xcb`).
- **Core:** prototype shell only (URL bar, back/forward/reload, sidebar, basic tabs, new tab). No persistence/history/downloads yet.

## Build

### macOS

```bash
brew install qtbase qtdeclarative
cmake -S lean -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build --parallel 4
open -n build/hyperion-lean.app --args https://example.com
```

Deploy/trim (CI does this too):

```bash
macdeployqt build/hyperion-lean.app -qmldir=lean/qml -always-overwrite -no-codesign
python3 lean/scripts/trim_macos.py build/hyperion-lean.app
codesign --force --deep --sign - build/hyperion-lean.app
```

### Linux (Ubuntu 24.04)

System deps:

```bash
sudo apt-get install -y \
  cmake g++ pkg-config \
  qt6-base-dev qt6-declarative-dev qt6-declarative-dev-tools \
  libwebkit2gtk-4.1-dev libgtk-3-dev libx11-dev \
  libgl1-mesa-dev libxkbcommon-dev \
  qml6-module-qtquick qml6-module-qtquick-window \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript
```

Build/run:

```bash
cmake -S lean -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
# needs an X11 display (Xorg or XWayland); embeds WebKitGTK as an X11 child window
./build/hyperion-lean https://example.com
```

Headless smoke test (CI): `xvfb-run -a env LIBGL_ALWAYS_SOFTWARE=1 build/hyperion-lean about:blank`.

## Measured artifact sizes (CI, Qt 6.12 / Ubuntu 24.04)

| Artifact | Size |
|---|---|
| macOS `hyperion-lean.app` (trimmed, after `macdeployqt` + `trim_macos.py`) | ~75 MiB (was ~127 MiB before trim) |
| macOS zip | measured by CI |
| Linux binary (`strip`, dynamically linked to system Qt6/WebKitGTK) | ~59 KiB |
| Linux tar.gz | ~19 KiB |

Most macOS size is unavoidable QtCore/QtGui/QtQuick + ICU (~32 MiB `libicudata`) + FreeType/HarfBuzz/etc. The Linux ELF is tiny because it uses the distro Qt6/WebKitGTK runtime rather than bundling Qt/Chromium.

## Known limitations / next steps

- Linux embedding uses X11 reparenting; native Wayland embedding needs a nested compositor or native GTK host.
- No QtWebEngine by design; site compatibility follows WebKitGTK / WKWebView.
- Prototype lacks persistent tabs/session restore, download handling, permissions UI, find-in-page, history, bookmarks, profiles, and split view.
- `NativeWebView` API is intentionally small (`url`, `title`, `loading`, `goBack`, `goForward`, `reload`, `loadUrl`) to keep the engine adapter swappable.
