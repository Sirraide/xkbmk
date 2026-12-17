import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: picker
    required property QtObject layoutSource
    property var entries: []
    property string loadError: ""
    modal: true
    title: qsTr("Open System Layout")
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

    function showLayouts() {
        entries = layoutSource.SystemLayouts()
        loadError = ""
        search.clear()
        layouts.currentIndex = layouts.count ? 0 : -1
        open()
    }

    function openSelectedLayout() {
        if (layouts.currentIndex < 0)
            return

        const Entry = layouts.model[layouts.currentIndex]
        loadError = layoutSource.OpenSystemLayout(Entry.Layout, Entry.Variant)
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
            text: picker.loadError || (picker.entries.length === 0
                ? qsTr("The system layout registry is unavailable or empty.")
                : layouts.count === 0 ? qsTr("No matching layouts.") : "")
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        Button {
            text: qsTr("Open")
            enabled: layouts.currentIndex >= 0
            onClicked: picker.openSelectedLayout()
        }
        onRejected: picker.reject()
    }
}
