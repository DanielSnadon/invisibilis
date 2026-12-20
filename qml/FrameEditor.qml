pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: editor
    required property Item surface
    required property rect frame
    signal dragged(rect initial, point delta, int edges)
    signal saved()
    signal reset()
    signal done()

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: editor.palette.mid
    }

    Rectangle {
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 8
        width: moveLabel.implicitWidth + 26
        height: 28
        color: editor.palette.button
        radius: 4

        Caption {
            id: moveLabel
            anchors.centerIn: parent
            latin: "Move"
            russian: "Перетащить окно"
        }

        Handle {
            anchors.fill: parent
            edges: 0
            cursorShape: Qt.SizeAllCursor
        }
    }

    Row {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 8
        anchors.rightMargin: 16
        spacing: 4

        Glyph {
            text: "⤢"; latin: "Amplifica"; russian: "Во весь экран"
            onClicked: editor.reset()
        }
        Glyph {
            text: "✓"; latin: "Perfice"; russian: "Готово"
            onClicked: editor.done()
        }
    }

    Repeater {
        model: [
            {left: true, top: true},
            {left: false, top: true},
            {left: true, top: false},
            {left: false, top: false}
        ]

        Handle {
            required property var modelData
            width: 15
            height: 15
            x: modelData.left ? 0 : editor.width - width
            y: modelData.top ? 0 : editor.height - height
            edges: (modelData.left ? Qt.LeftEdge : Qt.RightEdge)
                   | (modelData.top ? Qt.TopEdge : Qt.BottomEdge)
            cursorShape: modelData.left === modelData.top ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor

            Rectangle {
                anchors.centerIn: parent
                width: 7
                height: 7
                color: editor.palette.buttonText
                radius: 1
            }
        }
    }

    component Handle: MouseArea {
        id: handle
        required property int edges
        property rect startFrame
        property point startPoint
        acceptedButtons: Qt.LeftButton
        preventStealing: true

        onPressed: mouse => {
            handle.startFrame = editor.frame
            handle.startPoint = handle.mapToItem(editor.surface, mouse.x, mouse.y)
        }
        onPositionChanged: mouse => {
            if (handle.pressed) {
                const point = handle.mapToItem(editor.surface, mouse.x, mouse.y)
                editor.dragged(handle.startFrame, Qt.point(point.x - handle.startPoint.x,
                                                          point.y - handle.startPoint.y), handle.edges)
            }
        }
        onReleased: editor.saved()
        onCanceled: editor.saved()
    }
}
