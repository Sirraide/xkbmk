import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: picker
    required property QtObject layoutSource
    property var entries: []
    property string loadError: ""
    property string registryError: ""
    property bool localOnly: false
    property var requestedLayout: null
    property var deleteTarget: null
    signal localLayoutRequested()
    modal: true
    title: localOnly ? qsTr("View Custom Layouts") : qsTr("Open System Layout")
    anchors.centerIn: parent
    width: Math.min(630, parent.width - 32)
    height: Math.min(510, parent.height - 32)
    palette.window: Theme.background
    palette.base: Theme.background
    palette.text: Theme.text
    palette.windowText: Theme.text
    palette.button: Theme.key
    palette.buttonText: Theme.text
    palette.highlight: Theme.border
    palette.highlightedText: Theme.text

    function reloadLayouts() {
        const Registry = localOnly ? layoutSource.LocalLayouts() : { Entries: layoutSource.SystemLayouts() }
        entries = Registry.Entries || []
        registryError = Registry.Error || ""
        loadError = ""
        layouts.currentIndex = layouts.count ? 0 : -1
    }

    function showLayouts(LocalOnly) {
        localOnly = LocalOnly
        requestedLayout = null
        search.clear()
        reloadLayouts()
        open()
    }

    function openSelectedLayout() {
        if (layouts.currentIndex < 0)
            return

        requestedLayout = layouts.model[layouts.currentIndex]
        if (localOnly)
            localLayoutRequested()
        else
            loadRequestedLayout()
    }

    function loadRequestedLayout() {
        if (!requestedLayout)
            return

        loadError = layoutSource.OpenSystemLayout(requestedLayout.Layout, requestedLayout.Variant)
        if (loadError.length === 0)
            accept()
    }

    onOpened: search.forceActiveFocus()

    contentItem: ColumnLayout {
        TextField {
            id: search
            Layout.fillWidth: true
            placeholderText: qsTr("Search layouts and variants")
            selectByMouse: true
            onAccepted: picker.openSelectedLayout()
            Keys.onDownPressed: layouts.forceActiveFocus()
        }

        ListView {
            id: layouts
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: {
                const Query = search.text.trim().toLowerCase()
                return picker.entries.filter(Entry =>
                    Entry.Name.toLowerCase().includes(Query) ||
                    Entry.Identifier.toLowerCase().includes(Query))
            }
            onModelChanged: {
                currentIndex = count ? 0 : -1
                picker.loadError = ""
            }
            Keys.onReturnPressed: picker.openSelectedLayout()
            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                required property int index
                required property var modelData
                width: ListView.view.width
                highlighted: ListView.isCurrentItem
                text: modelData.Pinned
                    ? qsTr("%1 · %2 · Enabled").arg(modelData.Name).arg(modelData.Identifier)
                    : qsTr("%1 · %2").arg(modelData.Name).arg(modelData.Identifier)
                onClicked: layouts.currentIndex = index
                onDoubleClicked: picker.openSelectedLayout()
            }
        }

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            wrapMode: Text.Wrap
            text: picker.loadError || picker.registryError || (picker.entries.length === 0
                ? (picker.localOnly ? qsTr("No layouts are registered in the local evdev.xml.")
                                    : qsTr("The system layout registry is unavailable or empty."))
                : layouts.count === 0 ? qsTr("No matching layouts.") : "")
        }
    }

    Dialog {
        id: deletePrompt
        parent: picker.parent
        anchors.centerIn: parent
        modal: true
        width: Math.min(455, parent.width - 32)
        title: qsTr("Delete Custom Layout?")
        standardButtons: Dialog.Yes | Dialog.Cancel
        palette: picker.palette

        contentItem: Label {
            text: picker.deleteTarget
                ? qsTr("Delete the local layout “%1”? This cannot be undone.")
                    .arg(picker.deleteTarget.Layout)
                : ""
            wrapMode: Text.Wrap
        }

        onAccepted: {
            const Error = picker.layoutSource.DeleteLocalLayout(picker.deleteTarget.Layout)
            if (Error.length)
                picker.loadError = Error
            else
                picker.reloadLayouts()
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Open")
            enabled: layouts.currentIndex >= 0
            onClicked: picker.openSelectedLayout()
        }
        Button {
            text: qsTr("Close")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        Button {
            text: qsTr("Delete Layout…")
            visible: picker.localOnly
            enabled: layouts.currentIndex >= 0
            onClicked: {
                picker.deleteTarget = layouts.model[layouts.currentIndex]
                deletePrompt.open()
            }
        }
        onRejected: picker.reject()
    }
}
