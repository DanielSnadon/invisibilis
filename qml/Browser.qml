pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtWebEngine

Window {
    id: browser
    required property var bridge
    title: "invisibilis"
    color: "transparent"
    width: 1000
    height: 720
    flags: Qt.FramelessWindowHint
           | (Qt.platform.os === "windows" ? Qt.Tool | Qt.WindowStaysOnTopHint : 0)
    property bool geometryEditing: false
    property bool panelOpen: false
    property bool settingsOpen: false
    property var tabs: []
    property bool sessionReady: false
    property WebEngineView currentPage: null
    property WebEngineProfile sharedProfile: null
    readonly property int minZoom: 25
    readonly property int maxZoom: 500
    readonly property int zoomPercent: currentPage ? Math.round(currentPage.zoomFactor * 100) : 100
    readonly property real visibilityFraction: browser.bridge.transparency / 100

    onClosing: (event) => {
        event.accepted = false
        browser.bridge.conceal()
    }

    onVisibleChanged: {
        leaveDelay.stop()
        if (!visible) {
            panelOpen = false
            geometryEditing = false
        }
    }

    onTabsChanged: scheduleSessionSave()
    onCurrentPageChanged: scheduleSessionSave()

    function scheduleSessionSave() {
        if (sessionReady)
            Qt.callLater(saveSession)
    }

    function saveSession() {
        bridge.storeSession(tabs.map(page => page.url.toString()), tabs.indexOf(currentPage))
    }

    onGeometryEditingChanged: {
        leaveDelay.stop()
        if (geometryEditing)
            panelOpen = false
        else
            bridge.storeFrame()
    }

    function addTab(url, activate) {
        const page = pageComponent.createObject(pages)
        tabs = tabs.concat([page])
        if (activate || currentPage === null)
            currentPage = page
        if (url)
            page.url = url
        return page
    }

    function closeTab(page) {
        const index = tabs.indexOf(page)
        if (index < 0)
            return
        const remaining = tabs.filter(candidate => candidate !== page)
        if (page === currentPage)
            currentPage = remaining[Math.min(index, remaining.length - 1)] || null
        tabs = remaining
        page.destroy()
        if (tabs.length === 0)
            addTab(null, true)
    }

    function openAddress(url) {
        if (currentPage && browser.bridge.displayAddress(currentPage.url) === "")
            currentPage.url = url
        else
            addTab(url, true)
    }

    function focusAddress() {
        geometryEditing = false
        panelOpen = true
        settingsOpen = false
        address.forceActiveFocus()
        address.selectAll()
    }

    function togglePanel() {
        panelOpen = !panelOpen
        if (panelOpen)
            focusAddress()
        else if (currentPage)
            currentPage.forceActiveFocus()
    }

    function setPageZoom(percent) {
        if (currentPage)
            currentPage.zoomFactor = Math.max(minZoom, Math.min(maxZoom, percent)) / 100
    }

    function navigate(value) {
        const url = browser.bridge.resolve(value)
        if (url && url.toString() !== "" && currentPage) {
            currentPage.url = url
            currentPage.forceActiveFocus()
            panelOpen = false
        }
    }

    Component.onCompleted: {
        sharedProfile = browserProfile.createProfile()
        for (const address of bridge.sessionUrls)
            addTab(address, false)
        if (tabs.length === 0)
            addTab(null, true)
        else
            currentPage = tabs[Math.min(Math.max(bridge.sessionIndex, 0), tabs.length - 1)]
        sessionReady = true
    }

    HoverHandler {
        parent: sheet
        blocking: false
        onHoveredChanged: {
            if (hovered)
                leaveDelay.stop()
            else if (browser.visible && !browser.geometryEditing && browser.bridge.stealth)
                leaveDelay.restart()
        }
    }

    Timer {
        id: leaveDelay
        interval: 260
        onTriggered: browser.bridge.conceal()
    }

    Shortcut { sequence: "Ctrl+Shift+M"; onActivated: browser.geometryEditing = !browser.geometryEditing }
    Shortcut { sequence: "Ctrl+L"; onActivated: browser.focusAddress() }
    Shortcut {
        sequence: "Ctrl+T"
        onActivated: {
            browser.addTab(null, true)
            browser.focusAddress()
        }
    }
    Shortcut { sequence: "Ctrl+W"; onActivated: browser.closeTab(browser.currentPage) }
    Shortcut { sequence: "Ctrl+R"; onActivated: if (browser.currentPage) browser.currentPage.reload() }
    Shortcut { sequences: [StandardKey.ZoomIn, "Ctrl+="]; onActivated: browser.setPageZoom(browser.zoomPercent + 10) }
    Shortcut { sequences: [StandardKey.ZoomOut]; onActivated: browser.setPageZoom(browser.zoomPercent - 10) }
    Shortcut { sequence: "Ctrl+0"; onActivated: browser.setPageZoom(100) }
    Shortcut { sequence: "Ctrl+Shift+0"; onActivated: browser.bridge.transparency = 100 }
    Shortcut {
        sequence: "Esc"
        onActivated: {
            if (browser.geometryEditing)
                browser.geometryEditing = false
            else if (browser.panelOpen)
                browser.togglePanel()
        }
    }

    BrowserProfile { id: browserProfile }

    Component {
        id: pageComponent
        WebEngineView {
            id: webPage
            anchors.fill: parent
            visible: browser.currentPage === webPage
            profile: browser.sharedProfile
            backgroundColor: browser.palette.window
            url: "about:blank"
            settings.forceDarkMode: browser.bridge.darkTheme
            settings.localContentCanAccessFileUrls: false
            settings.localContentCanAccessRemoteUrls: false
            onNewWindowRequested: (request) => {
                if (request.userInitiated) {
                    const page = browser.addTab(null, request.destination !== WebEngineNewWindowRequest.InNewBackgroundTab)
                    request.openIn(page)
                }
            }
            onUrlChanged: browser.scheduleSessionSave()
            onWindowCloseRequested: browser.closeTab(webPage)
        }
    }

    Item {
        id: sheet
        x: browser.bridge.frame.x
        y: browser.bridge.frame.y
        width: browser.bridge.frame.width
        height: browser.bridge.frame.height

        Item {
            id: pages
            anchors.fill: parent
            opacity: browser.visibilityFraction
            layer.enabled: opacity < 1

            Rectangle {
                anchors.fill: parent
                color: browser.palette.window
            }
        }

        Rectangle {
            id: panel
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: controls.implicitHeight + 20
            visible: browser.panelOpen
            color: Qt.rgba(browser.palette.window.r, browser.palette.window.g, browser.palette.window.b, 0.94)
            border.color: browser.palette.mid
            border.width: 1
            opacity: browser.visibilityFraction
            layer.enabled: opacity < 1

            ColumnLayout {
                id: controls
                anchors.fill: parent
                anchors.margins: 10
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Glyph {
                        text: "‹"; latin: "Retro"; russian: "Назад"
                        enabled: browser.currentPage && browser.currentPage.canGoBack
                        onClicked: browser.currentPage.goBack()
                    }
                    Glyph {
                        text: "›"; latin: "Porro"; russian: "Вперёд"
                        enabled: browser.currentPage && browser.currentPage.canGoForward
                        onClicked: browser.currentPage.goForward()
                    }
                    Glyph {
                        text: browser.currentPage && browser.currentPage.loading ? "×" : "↻"
                        latin: text === "×" ? "Siste" : "Renova"
                        russian: text === "×" ? "Остановить" : "Обновить"
                        onClicked: {
                            if (browser.currentPage.loading)
                                browser.currentPage.stop()
                            else
                                browser.currentPage.reload()
                        }
                    }

                    TextField {
                        id: address
                        Layout.fillWidth: true
                        Layout.preferredHeight: 27
                        font.pixelSize: 11
                        selectByMouse: true
                        color: browser.palette.text
                        selectionColor: browser.palette.highlight
                        selectedTextColor: browser.palette.highlightedText
                        Accessible.name: "Inscriptio vel quaestio / Адрес или поиск"
                        placeholderText: ""
                        text: browser.currentPage ? browser.bridge.displayAddress(browser.currentPage.url) : ""
                        background: Rectangle {
                            color: browser.palette.base
                            border.color: address.activeFocus ? browser.palette.highlight : browser.palette.mid
                            radius: 4
                        }
                        Caption {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            visible: address.text.length === 0
                            latin: "Inscriptio vel quaestio"; russian: "Адрес или поиск"
                        }
                        onAccepted: browser.navigate(text)
                    }
                    Glyph {
                        objectName: "zoomOut"
                        text: "−"; latin: "Minue"; russian: "Уменьшить масштаб"
                        enabled: browser.currentPage !== null && browser.zoomPercent > browser.minZoom
                        onClicked: browser.setPageZoom(browser.zoomPercent - 10)
                    }
                    Glyph {
                        objectName: "zoomReset"
                        implicitWidth: 42
                        text: browser.zoomPercent + "%"
                        latin: "Scala"; russian: "Сбросить масштаб"
                        accessibleValue: text
                        onClicked: browser.setPageZoom(100)
                    }
                    Glyph {
                        objectName: "zoomIn"
                        text: "+"; latin: "Auge"; russian: "Увеличить масштаб"
                        enabled: browser.currentPage !== null && browser.zoomPercent < browser.maxZoom
                        onClicked: browser.setPageZoom(browser.zoomPercent + 10)
                    }
                    Glyph {
                        objectName: "themeToggle"
                        text: browser.bridge.darkTheme ? "☀" : "☾"
                        latin: browser.bridge.darkTheme ? "Thema lucidum" : "Thema obscurum"
                        russian: browser.bridge.darkTheme ? "Светлая тема" : "Тёмная тема"
                        onClicked: browser.bridge.darkTheme = !browser.bridge.darkTheme
                    }
                    Glyph {
                        text: "⚙"; latin: "Optiones"; russian: "Настройки"
                        checkable: true
                        checked: browser.settingsOpen
                        onClicked: browser.settingsOpen = !browser.settingsOpen
                    }
                    Glyph {
                        text: "−"; latin: "Cela"; russian: "Скрыть в трей"
                        onClicked: browser.bridge.conceal()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 5

                    TabBar {
                        id: tabBar
                        Layout.fillWidth: true
                        Layout.preferredHeight: 27
                        spacing: 3
                        currentIndex: browser.tabs.indexOf(browser.currentPage)
                        background: Item {}

                        Repeater {
                            model: browser.tabs
                            TabButton {
                                id: tab
                                required property var modelData
                                width: Math.min(196, Math.max(105, tabLabel.implicitWidth + 34))
                                height: 27
                                onClicked: browser.currentPage = modelData
                                Accessible.name: tab.modelData.title || "Nova / Новая"
                                background: Rectangle {
                                    color: browser.currentPage === tab.modelData ? browser.palette.dark
                                          : tab.hovered ? browser.palette.button : browser.palette.alternateBase
                                    radius: 4
                                }
                                contentItem: Item {
                                    Text {
                                        id: tabLabel
                                        anchors.left: parent.left
                                        anchors.leftMargin: 4
                                        anchors.right: closeTabButton.left
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: tab.modelData.title || ""
                                        textFormat: Text.PlainText
                                        color: browser.palette.text
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                    }
                                    Caption {
                                        anchors.left: tabLabel.left
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: tabLabel.text.length === 0
                                        textSize: 10
                                        latin: "Nova"; russian: "Новая"
                                    }
                                    Glyph {
                                        id: closeTabButton
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 20; height: 20
                                        text: "×"; latin: "Claude"; russian: "Закрыть"
                                        onClicked: browser.closeTab(tab.modelData)
                                    }
                                }
                            }
                        }
                    }

                    Glyph {
                        text: "+"; latin: "Nova tabula"; russian: "Новая вкладка"
                        onClicked: {
                            browser.addTab(null, true)
                            browser.focusAddress()
                        }
                    }
                    Caption { latin: "Visibilitas"; russian: "Видимость" }
                    Slider {
                        id: level
                        Layout.preferredWidth: 108
                        Layout.preferredHeight: 22
                        from: 1; to: 100; stepSize: 1
                        value: browser.bridge.transparency
                        Accessible.name: "Visibilitas / Видимость"
                        onMoved: browser.bridge.transparency = value
                        background: Rectangle {
                            x: level.leftPadding
                            y: level.topPadding + level.availableHeight / 2 - height / 2
                            width: level.availableWidth
                            height: 2
                            color: browser.palette.mid
                        }
                        handle: Rectangle {
                            x: level.leftPadding + level.visualPosition * (level.availableWidth - width)
                            y: level.topPadding + level.availableHeight / 2 - height / 2
                            width: 9; height: 9; radius: 5
                            color: level.activeFocus ? browser.palette.highlight : browser.palette.text
                        }
                    }
                    Text {
                        Layout.preferredWidth: 32
                        text: browser.bridge.transparency + "%"
                        color: browser.palette.text
                        font.pixelSize: 10
                    }
                }

                ColumnLayout {
                    visible: browser.settingsOpen
                    Layout.fillWidth: true
                    spacing: 5

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: browser.palette.mid }

                    RowLayout {
                        spacing: 7
                        Caption { latin: "Clavis universalis"; russian: "Глобальный хоткей" }
                        TextField {
                            id: keyField
                            Layout.preferredWidth: 144
                            Layout.preferredHeight: 27
                            font.pixelSize: 10
                            color: browser.palette.text
                            selectionColor: browser.palette.highlight
                            selectByMouse: true
                            Accessible.name: "Clavis universalis / Глобальный хоткей"
                            placeholderText: browser.bridge.shortcutExample
                            placeholderTextColor: browser.palette.placeholderText
                            text: browser.bridge.shortcut
                            onAccepted: browser.bridge.setShortcut(text)
                            background: Rectangle { radius: 4; color: browser.palette.base; border.color: browser.palette.mid }
                        }
                        Glyph {
                            text: "✓"; latin: "Serva"; russian: "Сохранить"
                            onClicked: browser.bridge.setShortcut(keyField.text)
                        }
                        Connections {
                            target: browser.bridge
                            function onShortcutChanged() {
                                if (browser.bridge.shortcutStatus === "saved")
                                    keyField.text = browser.bridge.shortcut
                            }
                        }
                        Caption {
                            visible: browser.bridge.shortcutStatus !== ""
                            latin: ({
                                saved: "Servata", busy: "Occupata", invalid: "Forma invalida",
                                failed: "Non servata"
                            })[browser.bridge.shortcutStatus] || ""
                            russian: ({
                                saved: "Сохранён", busy: "Занят", invalid: "Неверная комбинация",
                                failed: "Не сохранён"
                            })[browser.bridge.shortcutStatus] || ""
                        }
                    }
                    RowLayout {
                        spacing: 6
                        Switch {
                            id: stealthToggle
                            Layout.preferredHeight: 22
                            checked: browser.bridge.stealth
                            Accessible.name: "Modus occultus / Скрытный режим"
                            onToggled: browser.bridge.setStealth(checked)
                            indicator: Rectangle {
                                x: stealthToggle.leftPadding
                                y: (stealthToggle.height - height) / 2
                                width: 25; height: 12; radius: 6
                                color: stealthToggle.checked ? browser.palette.highlight : browser.palette.button
                                border.color: browser.palette.mid
                                Rectangle {
                                    x: stealthToggle.checked ? 14 : 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 8; height: 8; radius: 4
                                    color: stealthToggle.checked ? browser.palette.highlightedText : browser.palette.text
                                }
                            }
                        }
                        Caption { latin: "Modus occultus"; russian: "Скрытный режим" }
                        Item { Layout.fillWidth: true }
                        Glyph {
                            text: "↔"; latin: "Fenestra"; russian: "Размер и положение окна"
                            onClicked: browser.geometryEditing = true
                        }
                        Caption { latin: "Fenestra"; russian: "Окно" }
                    }
                }
            }
        }

        FrameEditor {
            anchors.fill: parent
            visible: browser.geometryEditing
            surface: browser.contentItem
            frame: browser.bridge.frame
            onDragged: (initial, delta, edges) => browser.bridge.dragFrame(initial, delta, edges)
            onSaved: browser.bridge.storeFrame()
            onReset: browser.bridge.resetFrame()
            onDone: browser.geometryEditing = false
        }

        AbstractButton {
            id: menuButton
            objectName: "menuButton"
            opacity: browser.visibilityFraction
            layer.enabled: opacity < 1
            visible: !browser.geometryEditing
            width: 28
            height: 22
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            hoverEnabled: true
            Accessible.name: "Aperi tabulas / Открыть панель"
            background: Rectangle { color: menuButton.hovered ? browser.palette.button : browser.palette.window; radius: 4 }
            contentItem: Item {
                Row {
                    anchors.centerIn: parent
                    spacing: 3
                    Repeater {
                        model: 3
                        Rectangle { width: 3; height: 3; radius: 1.5; color: browser.palette.buttonText }
                    }
                }
            }
            onClicked: browser.togglePanel()
        }
    }
}
