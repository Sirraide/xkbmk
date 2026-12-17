import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Window {
    id: window
    required property var keyboardKeys
    property bool editorMode: false
    property bool layoutLoaded: false
    property string layoutId
    property string layoutName
    property string keyboardFont
    property var fontFamilies: []
    readonly property string displayFont: keyboardFont || Theme.family
    property bool currentLayoutAvailable: false
    property QtObject layoutSource
    property bool fileBusy: false
    property bool documentDirty: false
    property bool closeApproved: false
    property string pendingAction: ""

    function runFileAction(Action) {
        switch (Action) {
        case "new": layoutSource.NewBlankLayout(); break
        case "file": layoutSource.OpenFile(); break
        case "system": picker.showLayouts(false); break
        case "loadLocal": picker.loadRequestedLayout(); break
        case "current": layoutSource.UseCurrentLayout(); break
        case "close":
            closeApproved = true
            close()
            break
        }
    }

    function requestFileAction(Action) {
        if (!documentDirty) {
            runFileAction(Action)
            return
        }
        pendingAction = Action
        unsavedPrompt.open()
    }

    onClosing: Close => {
        if (fileBusy) {
            Close.accepted = false
            return
        }
        if (documentDirty && !closeApproved) {
            Close.accepted = false
            requestFileAction("close")
        }
    }

    function finishSave(Success) {
        const Action = pendingAction
        pendingAction = ""
        if (Success && Action.length)
            runFileAction(Action)
    }

    property string confirmationPath
    property bool confirmExport: false
    property var importGroups: []

    function showGroupPicker() { groupPicker.open() }
    function showOverwritePrompt() { overwritePrompt.open() }
    readonly property bool showKeyboard: !editorMode || layoutLoaded
    property string layoutStatus: qsTr("Waiting for a Wayland keyboard…")
    visible: true
    title: editorMode ? qsTr("Keyboard Editor") : qsTr("Keyboard Preview")
    color: Theme.background
    minimumWidth: 790
    minimumHeight: 260

    MenuBar {
        id: menuBar
        visible: window.editorMode
        width: parent.width
        palette.window: Theme.background
        palette.windowText: Theme.text
        background: Rectangle { color: Theme.background }

        Menu {
            title: qsTr("&File")
            width: Math.max(implicitWidth, 280)
            enabled: !window.fileBusy
            Action {
                text: qsTr("New Blank Layout")
                shortcut: StandardKey.New
                enabled: window.editorMode && !window.fileBusy
                onTriggered: window.requestFileAction("new")
            }
            Action {
                text: qsTr("Open File…")
                shortcut: StandardKey.Open
                enabled: window.editorMode && !window.fileBusy
                onTriggered: window.requestFileAction("file")
            }
            Action { text: qsTr("Open System Layout…"); onTriggered: window.requestFileAction("system") }
            Action {
                text: qsTr("Use Current Layout")
                enabled: window.currentLayoutAvailable
                onTriggered: window.requestFileAction("current")
            }
            MenuSeparator {}
            Action {
                text: qsTr("Save")
                shortcut: StandardKey.Save
                enabled: window.editorMode && window.layoutLoaded && !window.fileBusy
                onTriggered: window.layoutSource.Save(false)
            }
            Action {
                text: qsTr("Save As…")
                shortcut: StandardKey.SaveAs
                enabled: window.editorMode && window.layoutLoaded && !window.fileBusy
                onTriggered: window.layoutSource.Save(true)
            }
            Action {
                text: qsTr("Export…")
                enabled: window.layoutLoaded
                onTriggered: window.layoutSource.Export()
            }
        }

        Menu {
            title: qsTr("&System")
            width: Math.max(implicitWidth, 280)
            enabled: !window.fileBusy

            Action {
                text: qsTr("View Custom Layouts…")
                enabled: window.editorMode
                onTriggered: picker.showLayouts(true)
            }
            Action {
                text: qsTr("Install…")
                enabled: window.editorMode && window.layoutLoaded && !window.fileBusy
                onTriggered: installDialog.showInstaller()
            }
            Action {
                text: qsTr("Remap Menu to Right Win…")
                enabled: window.editorMode
                onTriggered: menuRemap.open()
            }
        }
    }

    ColumnLayout {
        id: toolbar
        anchors.top: menuBar.visible ? menuBar.bottom : parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        spacing: 4

        TextField {
            id: characterSearch
            visible: !window.editorMode
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 320
            placeholderText: qsTr("Search Unicode names")
            Accessible.name: placeholderText
            selectByMouse: true
        }

        RowLayout {
            Layout.fillWidth: true
            visible: window.showKeyboard
            spacing: 10

            Label {
                visible: window.editorMode
                text: qsTr("Layout Name")
                color: Theme.text
            }

            TextField {
                visible: window.editorMode
                enabled: !window.fileBusy
                Layout.fillWidth: true
                Layout.minimumWidth: 100
                Layout.preferredWidth: 220
                Layout.maximumWidth: 220
                text: window.layoutName
                Accessible.name: qsTr("Layout Name")
                selectByMouse: true
                onTextEdited: window.layoutSource.SetLayoutName(text)
                onEditingFinished: {
                    if (text !== window.layoutName)
                        text = Qt.binding(() => window.layoutName)
                }
            }

            Label {
                visible: window.editorMode
                text: qsTr("Layout ID")
                color: Theme.text
            }

            TextField {
                visible: window.editorMode
                enabled: !window.fileBusy
                Layout.fillWidth: true
                Layout.minimumWidth: 80
                Layout.preferredWidth: 150
                Layout.maximumWidth: 150
                text: window.layoutId
                Accessible.name: qsTr("Layout ID")
                selectByMouse: true
                validator: RegularExpressionValidator { regularExpression: /([A-Za-z][A-Za-z0-9_-]*)?/ }
                onTextEdited: window.layoutSource.SetLayoutId(text)
            }

            Label {
                visible: !window.editorMode
                Layout.fillWidth: true
                text: window.layoutStatus
                elide: Text.ElideRight
                color: Theme.text
                font.family: Theme.family
                font.pixelSize: 18
            }

            Label {
                text: qsTr("Preview Font")
                color: Theme.text
            }

            FontPicker {
                Layout.fillWidth: window.editorMode
                Layout.minimumWidth: 120
                Layout.preferredWidth: 240
                Layout.maximumWidth: 240
                families: window.fontFamilies
                family: window.displayFont
                onFontSelected: Family => window.layoutSource.SetKeyboardFont(Family)
            }

            Item {
                visible: window.editorMode
                Layout.fillWidth: true
            }

            Button {
                text: qsTr("Test")
                visible: window.editorMode && window.layoutLoaded
                enabled: !window.fileBusy
                onClicked: {
                    const Error = window.layoutSource.StartLayoutTest(testInput)
                    if (Error.length)
                        window.layoutStatus = Error
                    else
                        testDialog.open()
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: window.editorMode && text.length > 0
            text: window.layoutStatus
            wrapMode: Text.Wrap
            color: Theme.text
            font.family: Theme.family
        }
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
            text: qsTr("New Blank Layout")
            enabled: !window.fileBusy
            onClicked: window.requestFileAction("new")
        }

        StartupButton {
            text: qsTr("Open File")
            enabled: !window.fileBusy
            onClicked: window.requestFileAction("file")
        }

        StartupButton {
            text: qsTr("Open System Layout")
            enabled: !window.fileBusy
            onClicked: window.requestFileAction("system")
        }

        StartupButton {
            text: qsTr("View Custom Layouts")
            enabled: !window.fileBusy
            onClicked: picker.showLayouts(true)
        }

        StartupButton {
            text: qsTr("Use Current Layout")
            enabled: window.currentLayoutAvailable && !window.fileBusy
            onClicked: window.requestFileAction("current")
        }
    }

    SystemLayoutPicker {
        id: picker
        parent: Overlay.overlay
        layoutSource: window.layoutSource
        onLocalLayoutRequested: window.requestFileAction("loadLocal")
    }

    Dialog {
        id: overwritePrompt
        onRejected: window.pendingAction = ""
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(510, parent.width - 32)
        modal: true
        title: window.confirmExport ? qsTr("Overwrite XKB Symbols?") : qsTr("Save to This File?")
        palette.window: Theme.background
        palette.windowText: Theme.text
        contentItem: Label {
            text: window.confirmationPath
            wrapMode: Text.WrapAnywhere
            color: Theme.text
        }
        footer: DialogButtonBox {
            Button {
                text: qsTr("Cancel")
                onClicked: overwritePrompt.reject()
            }
            Button {
                text: window.confirmExport ? qsTr("Choose Another Path…") : qsTr("Save As…")
                onClicked: {
                    overwritePrompt.close()
                    window.layoutSource.ConfirmFile(true)
                }
            }
            Button {
                text: window.confirmExport ? qsTr("Overwrite") : qsTr("Save")
                onClicked: {
                    overwritePrompt.close()
                    window.layoutSource.ConfirmFile(false)
                }
            }
        }
    }

    Dialog {
        id: groupPicker
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(450, parent.width - 32)
        modal: true
        title: qsTr("Choose an XKB Layout")
        palette.window: Theme.background
        palette.windowText: Theme.text
        standardButtons: Dialog.Open | Dialog.Cancel
        contentItem: ComboBox {
            id: selectedGroup
            model: window.importGroups
        }
        onAccepted: window.layoutSource.OpenGroup(selectedGroup.currentIndex)
        onRejected: window.layoutSource.OpenGroup(-1)
    }

    Dialog {
        id: unsavedPrompt
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Save Changes?")
        onRejected: window.pendingAction = ""
        contentItem: Label { text: qsTr("This layout has unsaved edits.") }
        footer: DialogButtonBox {
            Button {
                text: qsTr("Cancel")
                onClicked: unsavedPrompt.reject()
            }
            Button {
                text: qsTr("Discard")
                onClicked: {
                    const Action = window.pendingAction
                    window.pendingAction = ""
                    unsavedPrompt.close()
                    window.runFileAction(Action)
                }
            }
            Button {
                text: qsTr("Save")
                onClicked: {
                    unsavedPrompt.close()
                    window.layoutSource.Save(false)
                }
            }
        }
    }

    MenuRemapDialog {
        id: menuRemap
        parent: Overlay.overlay
    }

    InstallDialog {
        id: installDialog
        parent: Overlay.overlay
        layoutSource: window.layoutSource
    }

    KeyEditDialog {
        id: keyEditor
        parent: Overlay.overlay
        layoutSource: window.layoutSource
        fontFamily: window.displayFont
    }

    Dialog {
        id: testDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Test Layout")
        width: Math.min(620, parent.width - 32)
        height: Math.min(350, parent.height - 32)
        standardButtons: Dialog.Close
        palette.window: Theme.background
        palette.windowText: Theme.text

        onOpened: testInput.forceActiveFocus()
        onClosed: {
            window.layoutSource.StopLayoutTest()
            testInput.clear()
        }

        header: Label {
            text: testDialog.title
            leftPadding: 16
            rightPadding: 16
            topPadding: 12
            bottomPadding: 12
            verticalAlignment: Text.AlignVCenter
            font.family: Theme.family
            font.pixelSize: 18
            color: Theme.text
        }

        contentItem: ScrollView {
            TextArea {
                id: testInput
                placeholderText: qsTr("Type here to test the layout")
                Keys.onEscapePressed: testDialog.close()
                Accessible.name: placeholderText
                font.family: window.displayFont
                font.pixelSize: 20
                palette.base: Theme.key
                palette.text: Theme.text
                selectByMouse: true
                wrapMode: TextEdit.Wrap
            }
        }
    }

    Keyboard {
        id: keyboard
        visible: window.showKeyboard
        anchors.top: toolbar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        keys: window.keyboardKeys
        nameQuery: window.editorMode ? "" : characterSearch.text.toLowerCase()
        fontFamily: window.displayFont
        editingEnabled: window.editorMode && window.layoutLoaded && !window.fileBusy
        onKeyClicked: Index => keyEditor.editKey(Index)
    }

    Rectangle {
        id: details
        objectName: "LevelDetails"
        readonly property var rows: keyboard.hoveredData ? keyboard.hoveredData.Details : []
        visible: window.showKeyboard && rows.length > 0 && !keyEditor.visible && !testDialog.visible
        x: keyboard.hoveredOnLeft ? window.width - width - 16 : 16
        y: toolbar.y + toolbar.height + 4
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
                            { text: levelRow.modelData.Characters || "—", width: 42, glyph: true },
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
                            font.family: modelData.glyph ? window.displayFont : Theme.family
                            font.pixelSize: 13
                        }
                    }
                }
            }
        }
    }
}
