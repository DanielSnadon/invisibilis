import QtQuick
import QtQuick.Controls

AbstractButton {
    id: control
    property string latin
    property string russian
    Accessible.name: latin + " / " + russian
    implicitWidth: 29
    implicitHeight: 25
    hoverEnabled: true

    ToolTip.visible: hovered && enabled
    ToolTip.delay: 480
    ToolTip.text: Accessible.name

    contentItem: Text {
        text: control.text
        font.pixelSize: 14
        color: "#e1e6eb"
        opacity: control.enabled ? 1 : 0.32
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        textFormat: Text.PlainText
    }
    background: Rectangle {
        color: control.down ? "#46525a" : control.hovered || control.activeFocus ? "#2a3339" : "transparent"
        radius: 4
    }
}
