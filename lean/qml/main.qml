import QtQuick
import QtQuick.Window
import Hyperion 1.0

Window {
    id: root
    width: 1280
    height: 800
    visible: true
    title: "Hyperion Lean"
    color: "#181825"

    property int currentTab: 0
    readonly property int sidebarWidth: 240
    readonly property int topBarHeight: 44

    Component.onCompleted: {
        if (typeof initialUrl !== "undefined" && initialUrl && initialUrl.length > 0 && initialUrl !== "about:blank") {
            addressBar.text = initialUrl
            web.loadUrl(initialUrl)
        }
    }

    ListModel {
        id: tabsModel
        ListElement { title: "New Tab"; url: "about:blank" }
    }

    Rectangle {
        id: sidebar
        x: 0
        y: 0
        width: root.sidebarWidth
        height: root.height
        color: "#11111b"

        Rectangle {
            id: brand
            x: 0
            y: 0
            width: parent.width
            height: 52
            color: "transparent"
            Text {
                x: 16
                anchors.verticalCenter: parent.verticalCenter
                text: "HYPERION"
                color: "#cdd6f4"
                font.pixelSize: 14
                font.bold: true
                font.letterSpacing: 1.5
            }
        }

        Rectangle {
            id: spacePill
            x: 12
            y: 56
            width: parent.width - 24
            height: 34
            radius: 8
            color: "#1e1e2e"
            Text {
                x: 12
                anchors.verticalCenter: parent.verticalCenter
                text: "›  Space 1"
                color: "#a6adc8"
                font.pixelSize: 13
            }
        }

        ListView {
            id: tabList
            x: 8
            y: 100
            width: parent.width - 16
            height: parent.height - y - 56
            spacing: 4
            clip: true
            model: tabsModel

            delegate: Rectangle {
                width: tabList.width
                height: 38
                radius: 7
                color: index === root.currentTab ? "#313244" : (tabMouse.containsMouse ? "#1e1e2e" : "transparent")

                Rectangle {
                    x: 0
                    width: 3
                    height: parent.height - 12
                    y: 6
                    radius: 2
                    color: index === root.currentTab ? "#cba6f7" : "transparent"
                }

                Text {
                    x: 14
                    width: parent.width - 32
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    text: model.title && model.title.length > 0 ? model.title : "New Tab"
                    color: index === root.currentTab ? "#cdd6f4" : "#a6adc8"
                    font.pixelSize: 13
                }

                MouseArea {
                    id: tabMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        root.currentTab = index
                        web.url = model.url
                        web.forceActiveFocus()
                    }
                }
            }
        }

        Rectangle {
            id: newTabButton
            x: 12
            y: parent.height - 44
            width: parent.width - 24
            height: 32
            radius: 8
            color: newTabMouse.containsMouse ? "#313244" : "transparent"
            border.color: "#313244"
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: "+  New Tab"
                color: "#a6adc8"
                font.pixelSize: 12
            }

            MouseArea {
                id: newTabMouse
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    tabsModel.append({ title: "New Tab", url: "about:blank" })
                    root.currentTab = tabsModel.count - 1
                    web.url = "about:blank"
                    addressBar.text = "about:blank"
                }
            }
        }
    }

    Rectangle {
        id: topBar
        x: root.sidebarWidth
        y: 0
        width: root.width - root.sidebarWidth
        height: root.topBarHeight
        color: "#181825"

        Rectangle {
            id: backButton
            x: 8
            y: 7
            width: 30
            height: 30
            radius: 6
            color: backMouse.containsMouse ? "#313244" : "transparent"
            Text { anchors.centerIn: parent; text: "←"; color: "#cdd6f4"; font.pixelSize: 16 }
            MouseArea { id: backMouse; anchors.fill: parent; hoverEnabled: true; onClicked: web.goBack() }
        }
        Rectangle {
            id: forwardButton
            x: 42
            y: 7
            width: 30
            height: 30
            radius: 6
            color: forwardMouse.containsMouse ? "#313244" : "transparent"
            Text { anchors.centerIn: parent; text: "→"; color: "#cdd6f4"; font.pixelSize: 16 }
            MouseArea { id: forwardMouse; anchors.fill: parent; hoverEnabled: true; onClicked: web.goForward() }
        }
        Rectangle {
            id: reloadButton
            x: 76
            y: 7
            width: 30
            height: 30
            radius: 6
            color: reloadMouse.containsMouse ? "#313244" : "transparent"
            Text { anchors.centerIn: parent; text: "⟳"; color: "#cdd6f4"; font.pixelSize: 17 }
            MouseArea { id: reloadMouse; anchors.fill: parent; hoverEnabled: true; onClicked: web.reload() }
        }

        Rectangle {
            id: addressShell
            x: 114
            y: 6
            width: parent.width - 126
            height: 32
            radius: 8
            color: "#1e1e2e"
            border.color: addressBar.activeFocus ? "#89b4fa" : "#313244"
            border.width: 1

            TextInput {
                id: addressBar
                x: 12
                width: parent.width - 24
                anchors.verticalCenter: parent.verticalCenter
                color: "#cdd6f4"
                selectionColor: "#45475a"
                selectedTextColor: "#cdd6f4"
                font.pixelSize: 13
                clip: true
                text: "about:blank"
                onAccepted: {
                    web.loadUrl(text)
                    focus = false
                }
                Keys.onEscapePressed: focus = false
            }
        }
    }

    NativeWebView {
        id: web
        x: root.sidebarWidth
        y: root.topBarHeight
        width: root.width - root.sidebarWidth
        height: root.height - root.topBarHeight
        url: "about:blank"
        focus: true

        onUrlChanged: {
            if (url.toString().length > 0) {
                addressBar.text = url.toString()
                tabsModel.setProperty(root.currentTab, "url", url.toString())
            }
        }
        onTitleChanged: {
            if (title.length > 0) {
                tabsModel.setProperty(root.currentTab, "title", title)
                root.title = title + " — Hyperion Lean"
            }
        }
    }
}
