import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: editor
    required property QtObject layoutSource
    property var rows: []
    property string fontFamily: Theme.family
    modal: true
    title: qsTr("Edit Key")
    anchors.centerIn: parent
    leftPadding: 20
    rightPadding: 16
    topPadding: 10
    bottomPadding: 10
    spacing: 6
    width: Math.min(Math.max(390, rowsLayout.implicitWidth + leftPadding + rightPadding), 620, parent.width - 32)
    height: Math.min(rowsLayout.implicitHeight + topPadding + bottomPadding
                     + implicitHeaderHeight + implicitFooterHeight + 2 * spacing, parent.height - 32)
    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.background
    palette.text: Theme.text

    onOpened: levels.itemAt(0)?.focusField()

    function loadRows(Rows) {
        // Recreate the fields even when the new draft has the same initial values.
        rows = []
        rows = Rows
    }

    function editKey(Index) {
        loadRows(layoutSource.BeginKeyEdit(Index))
        if (rows.length)
            open()
    }

    function applyEdits() {
        const Changes = {}
        for (let Index = 0; Index < levels.count; ++Index) {
            const Row = levels.itemAt(Index)
            if (!Row.valid)
                return
            if (Row.fieldText !== Row.initialText)
                Changes[Index] = Row.fieldText
        }
        if (layoutSource.CommitKeyEdit(Changes))
            accept()
    }

    contentItem: ScrollView {
        id: scroll
        clip: true
        contentWidth: availableWidth
        contentHeight: rowsLayout.implicitHeight

        ColumnLayout {
            id: rowsLayout
            width: scroll.availableWidth
            spacing: 3

            Repeater {
                id: levels
                model: editor.rows
                RowLayout {
                    id: row
                    required property int index
                    required property var modelData
                    readonly property string initialText: (modelData.Codepoints || "").replace(/\n/g, " + ")
                    readonly property string fieldText: field.text
                    readonly property bool unchanged: fieldText === initialText
                    readonly property var description: unchanged ? modelData : editor.layoutSource.DescribeCodepoint(fieldText)
                    readonly property bool valid: unchanged || description.Valid === true

                    function focusField() {
                        field.forceActiveFocus()
                    }

                    Layout.fillWidth: true

                    Label {
                        text: row.index + 1
                        Layout.preferredWidth: 24
                        color: Theme.text
                    }
                    Label {
                        text: row.description.Characters || "—"
                        font.family: editor.fontFamily
                        Layout.preferredWidth: 48
                        color: Theme.text
                    }
                    TextField {
                        id: field
                        Layout.preferredWidth: 140
                        text: row.initialText
                        font.family: editor.fontFamily
                        placeholderText: qsTr("Unassigned")
                        selectByMouse: true
                        rightPadding: clearButton.width + 6
                        onAccepted: editor.applyEdits()
                        onActiveFocusChanged: {
                            if (!activeFocus)
                                return
                            selectAll()
                            if (focusReason === Qt.MouseFocusReason) {
                                Qt.callLater(() => {
                                    if (field?.activeFocus)
                                        field.selectAll()
                                })
                            }
                        }

                        ToolButton {
                            id: clearButton
                            focusPolicy: Qt.NoFocus
                            anchors.right: parent.right
                            anchors.rightMargin: 3
                            anchors.verticalCenter: parent.verticalCenter
                            width: 22
                            height: Math.min(22, field.height - 4)
                            visible: field.text.length > 0
                            hoverEnabled: true
                            text: "×"
                            Accessible.name: qsTr("Clear level %1").arg(row.index + 1)

                            contentItem: Text {
                                text: clearButton.text
                                font.family: Theme.family
                                font.pixelSize: 16
                                color: Theme.secondary
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }

                            background: Rectangle {
                                radius: 4
                                color: clearButton.down ? Theme.border : Theme.key
                                visible: clearButton.hovered || clearButton.visualFocus || clearButton.down
                            }

                            onClicked: {
                                field.clear()
                                field.forceActiveFocus()
                            }
                        }
                    }
                    Label {
                        text: row.description.Error ?? row.description.Names ?? ""
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        wrapMode: Text.Wrap
                        color: row.valid ? Theme.text : Theme.secondary
                    }
                }
            }
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Reset")
            onClicked: editor.loadRows(editor.layoutSource.ResetKeyEdit())
        }
        Button {
            text: qsTr("Cancel")
            onClicked: editor.reject()
        }
        Button {
            text: qsTr("OK")
            onClicked: editor.applyEdits()
            enabled: {
                for (let Index = 0; Index < levels.count; ++Index) {
                    const Row = levels.itemAt(Index)
                    if (!Row || !Row.valid)
                        return false
                }
                return levels.count > 0
            }
        }
    }
}
