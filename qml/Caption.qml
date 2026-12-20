import QtQuick

Row {
    id: caption
    property string latin
    property string russian
    property int textSize: 11
    spacing: 6

    Text {
        text: caption.latin
        font.pixelSize: caption.textSize
        color: caption.palette.windowText
        textFormat: Text.PlainText
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: caption.russian
        font.pixelSize: Math.max(8, caption.textSize - 2)
        color: caption.palette.windowText
        opacity: 0.43
        textFormat: Text.PlainText
    }
}
