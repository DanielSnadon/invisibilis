import QtQuick

Window {
    id: edge
    required property var bridge
    title: "invisibilis"
    width: 3
    height: 320
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus

    HoverHandler {
        onHoveredChanged: {
            if (hovered)
                dwell.restart()
            else
                dwell.stop()
        }
    }

    Timer {
        id: dwell
        interval: 140
        onTriggered: edge.bridge.revealFromEdge()
    }
    onVisibleChanged: if (!visible) dwell.stop()
}
