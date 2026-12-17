import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Window {
    id: window
    required property var keyboardKeys
    property bool editorMode: false
    property bool layoutLoaded: false
    property bool currentLayoutAvailable: false
    property QtObject layoutSource
    readonly property bool showKeyboard: !editorMode || layoutLoaded
    property string layoutStatus: qsTr("Waiting for a Wayland keyboard…")
    visible: true
    title: editorMode ? qsTr("Keyboard Editor") : qsTr("Keyboard Preview")
    color: Theme.background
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

    component StartupButton: Button {
        id: button
        Layout.fillWidth: true
        padding: 12
        contentItem: Text {
            text: button.text
            horizontalAlignment: Text.AlignHCenter
            color: button.enabled ? Theme.text : Theme.secondary
            opacity: button.enabled ? 1 : 0.5
            font.family: Theme.family
            font.pixelSize: 15
        }
        background: Rectangle {
            radius: 5
            color: button.down ? Theme.overlay : Theme.key
            border.color: button.visualFocus ? Theme.secondary : Theme.border
        }
    }

    ColumnLayout {
        visible: !window.showKeyboard
        anchors.centerIn: parent
        spacing: 12

        StartupButton {
            text: qsTr("Open File")
            enabled: false
        }

        StartupButton {
            text: qsTr("Open System Layout")
            onClicked: picker.showLayouts()
        }

        StartupButton {
            text: qsTr("Use Current Layout")
            enabled: window.currentLayoutAvailable
            onClicked: window.layoutSource.UseCurrentLayout()
        }
    }

    SystemLayoutPicker {
        id: picker
        parent: Overlay.overlay
        layoutSource: window.layoutSource
    }

    Keyboard {
        id: keyboard
        visible: window.showKeyboard
        anchors.top: status.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        keys: window.keyboardKeys
    }

    Rectangle {
        id: details
        objectName: "LevelDetails"
        readonly property var rows: keyboard.hoveredData ? keyboard.hoveredData.Details : []
        visible: window.showKeyboard && rows.length > 0
        x: keyboard.hoveredOnLeft ? window.width - width - 16 : 16
        y: 16
        width: Math.min(content.implicitWidth + 20, window.width - 32)
        height: content.implicitHeight + 20
        radius: 6
        color: Theme.overlay
        border.color: Theme.border

        ColumnLayout {
            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 10
            spacing: 3

            Repeater {
                model: details.rows
                RowLayout {
                    id: levelRow
                    required property int index
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10

                    Repeater {
                        model: [
                            { text: String(levelRow.index + 1), width: 22 },
                            { text: levelRow.modelData.Characters || "—", width: 42 },
                            { text: levelRow.modelData.Codepoints || "—", width: 76 },
                            { text: levelRow.modelData.Names || qsTr("Unassigned"), width: 0 }
                        ]
                        Text {
                            required property var modelData
                            Layout.preferredWidth: modelData.width || implicitWidth
                            Layout.fillWidth: modelData.width === 0
                            Layout.alignment: Qt.AlignTop
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 1
                            text: modelData.text
                            color: Theme.text
                            font.family: Theme.family
                            font.pixelSize: 13
                        }
                    }
                }
            }
        }
    }
}
