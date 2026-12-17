import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: installer
    required property QtObject layoutSource
    property string errorMessage: ""
    property string metadataId: ""
    title: qsTr("Install Keyboard Layout")
    modal: true
    anchors.centerIn: parent
    width: Math.min(490, parent.width - 32)
    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.key
    palette.text: Theme.text

    function showInstaller() {
        const Defaults = layoutSource.InstallDefaults()
        layoutId.text = Defaults.Id || ""
        description.text = Defaults.Description || ""
        abbreviation.text = Defaults.Abbreviation || ""
        metadataId = layoutId.text
        errorMessage = ""
        open()
    }

    function install(ReplaceConfirmed) {
        const Result = layoutSource.InstallLayout(layoutId.text, description.text, abbreviation.text, ReplaceConfirmed)
        errorMessage = Result.Error || ""
        if (Result.NeedsConfirmation) {
            replacePrompt.open()
        } else if (!errorMessage.length) {
            close()
            successPrompt.open()
        }
    }

    onOpened: layoutId.forceActiveFocus()

    contentItem: ColumnLayout {
        spacing: 9

        Label { text: qsTr("Layout ID") }
        TextField {
            id: layoutId
            Layout.fillWidth: true
            Accessible.name: qsTr("Layout ID")
            selectByMouse: true
            onEditingFinished: {
                const Id = text.trim()
                if (Id === installer.metadataId)
                    return
                installer.metadataId = Id
                const Existing = installer.layoutSource.InstalledMetadata(Id)
                if (Existing.Description !== undefined) {
                    description.text = Existing.Description
                    abbreviation.text = Existing.Abbreviation
                }
            }
        }

        Label { text: qsTr("Description") }
        TextField {
            id: description
            Layout.fillWidth: true
            Accessible.name: qsTr("Description")
            selectByMouse: true
        }

        Label { text: qsTr("Short description (optional)") }
        TextField {
            id: abbreviation
            Layout.fillWidth: true
            Accessible.name: qsTr("Short description")
            selectByMouse: true
        }

        Label {
            Layout.fillWidth: true
            visible: text.length > 0
            text: installer.errorMessage
            wrapMode: Text.Wrap
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Cancel")
            onClicked: installer.reject()
        }
        Button {
            text: qsTr("Install")
            enabled: layoutId.text.trim().length > 0 && description.text.trim().length > 0
            onClicked: installer.install(false)
        }
    }

    Dialog {
        id: replacePrompt
        parent: installer.parent
        anchors.centerIn: parent
        width: Math.min(410, parent.width - 32)
        modal: true
        title: qsTr("Replace Installed Layout?")
        palette: installer.palette

        contentItem: Label {
            text: qsTr("Replace the local layout “%1” and update its registry entry?").arg(layoutId.text.trim())
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                text: qsTr("Cancel")
                onClicked: replacePrompt.reject()
            }
            Button {
                text: qsTr("Replace")
                onClicked: {
                    replacePrompt.close()
                    installer.install(true)
                }
            }
        }
    }

    Dialog {
        id: successPrompt
        parent: installer.parent
        anchors.centerIn: parent
        width: Math.min(460, parent.width - 32)
        modal: true
        title: qsTr("Keyboard Layout Installed")
        palette: installer.palette
        standardButtons: Dialog.Ok

        contentItem: Label {
            text: qsTr("Log out and log back in, or restart your computer. Then enable “%1” in System Settings.")
                .arg(description.text.trim())
            wrapMode: Text.Wrap
        }
    }
}
