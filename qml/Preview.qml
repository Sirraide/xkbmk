import QtQuick

Window {
    id: window
    required property var keyboardKeys
    property string layoutStatus: qsTr("Waiting for a Wayland keyboard…")
    visible: true
    title: qsTr("Keyboard Preview")
    color: Theme.background
    width: 1240
    height: 425
    minimumWidth: 790
    minimumHeight: 260

    Text {
        id: status
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 20
        text: window.layoutStatus
        color: Theme.text
        font.family: Theme.family
        font.pixelSize: 18
    }

    Keyboard {
        anchors.top: status.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        keys: window.keyboardKeys
    }
}
