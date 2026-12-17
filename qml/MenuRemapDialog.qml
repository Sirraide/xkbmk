import QtQuick
import QtQuick.Controls

Dialog {
    id: guide
    title: qsTr("Remap Menu to Right Win")
    anchors.centerIn: parent
    modal: true
    width: Math.min(640, parent.width - 32)
    height: Math.min(550, parent.height - 32)
    standardButtons: Dialog.Close
    palette.window: Theme.background
    palette.windowText: Theme.text
    palette.base: Theme.key
    palette.text: Theme.text

    function escapeHtml(Value) {
        return Value.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    }

    function code(Value) {
        return `<code style="color:${Theme.command}">${escapeHtml(Value)}</code>`
    }

    header: Label {
        text: guide.title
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
        contentWidth: availableWidth
        TextArea {
            readOnly: true
            selectByMouse: true
            wrapMode: TextEdit.Wrap
            textFormat: TextEdit.RichText
            text: {
                let Guide = ""
                const Edit = guide.code("sudoedit /etc/udev/hwdb.d/90-xkbmk-menu-rightwin.hwdb")
                const Entry = guide.code(`# Remap Menu to Right Win on USB keyboards
evdev:input:b0003*
 KEYBOARD_KEY_70065=rightmeta

# Remap Menu to Right Win on AT keyboards
evdev:atkbd:*
 KEYBOARD_KEY_e05d=rightmeta`)
                Guide += "<p>"
                Guide += qsTr("Run %1 and paste the code snippet below. Keep existing entries. Leave a blank line between entries and keep the leading space before KEYBOARD_KEY.").arg(Edit)
                Guide += "</p><pre>"
                Guide += Entry
                Guide += "</pre>"

                Guide += "<p>"
                Guide += qsTr("Run the commands below; there should be no need to reboot. The change applies system-wide to USB and AT keyboards that use these scan codes. If your layout uses Menu as the fifth-level selector, change it to use RWin instead. ")
                Guide += qsTr("To undo this, remove the entries you added, and run the commands below again.")
                Guide += "</p><p>"
                Guide += guide.code("sudo systemd-hwdb update")
                Guide += "<br>"
                Guide += guide.code("sudo udevadm trigger --subsystem-match=input")
                Guide += "</p>"
                return Guide
            }
        }
    }
}
