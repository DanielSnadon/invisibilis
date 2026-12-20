import QtQuick
import QtQuick.Controls

AbstractButton {
    id: control
    property string latin
    property string russian
    property string accessibleValue
    Accessible.name: latin + " / " + russian
    Accessible.description: accessibleValue
    implicitWidth: 29
    implicitHeight: 25
    hoverEnabled: true

    ToolTip.visible: hovered && enabled
    ToolTip.delay: 480
    ToolTip.text: Accessible.name

    contentItem: Text {
        text: control.text
        font.pixelSize: 14
        color: control.palette.buttonText
        opacity: control.enabled ? 1 : 0.32
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        textFormat: Text.PlainText
    }
    background: Rectangle {
        color: control.down ? control.palette.dark : control.hovered || control.activeFocus ? control.palette.button : "transparent"
        radius: 4
    }
}
