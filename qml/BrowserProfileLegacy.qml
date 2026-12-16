import QtQuick
import QtWebEngine

WebEngineProfile {
    id: profile
    storageName: "invisibilis"
    Component.onCompleted: offTheRecord = false

    function createProfile() {
        return profile
    }
}
