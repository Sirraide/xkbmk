import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: picker
    required property var families
    required property string family
    signal fontSelected(string family)
    text: family
    Accessible.name: qsTr("Keyboard font")
    onClicked: fontPopup.open()

    function selectFamily(Family) {
        if (!Family)
            return
        fontSelected(Family)
        fontPopup.close()
    }

    Popup {
        id: fontPopup
        x: picker.width - width
        y: picker.height + 4
        width: 310
        height: 330
        padding: 8
        focus: true

        onOpened: {
            search.clear()
            const Index = picker.families.indexOf(picker.family)
            fontList.currentIndex = Math.max(0, Index)
            search.forceActiveFocus()
        }

        background: Rectangle {
            color: Theme.background
            border.color: Theme.border
            radius: 5
        }

        contentItem: ColumnLayout {
            spacing: 6

            TextField {
                id: search
                Layout.fillWidth: true
                placeholderText: qsTr("Search fonts")
                selectByMouse: true
                palette.base: Theme.key
                palette.text: Theme.text
                Accessible.name: placeholderText
                onAccepted: picker.selectFamily(fontList.model[fontList.currentIndex])
                Keys.onDownPressed: fontList.incrementCurrentIndex()
                Keys.onUpPressed: fontList.decrementCurrentIndex()
            }

            ListView {
                id: fontList
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                reuseItems: true
                model: {
                    const Query = search.text.trim().toLowerCase()
                    return Query.length
                        ? picker.families.filter(Family => Family.toLowerCase().includes(Query))
                        : picker.families
                }
                onModelChanged: currentIndex = count > 0 ? 0 : -1
                onCurrentIndexChanged: {
                    if (currentIndex >= 0)
                        positionViewAtIndex(currentIndex, ListView.Contain)
                }
                ScrollBar.vertical: ScrollBar {}

                delegate: ItemDelegate {
                    id: entry
                    required property string modelData
                    width: ListView.view.width
                    height: 30
                    text: modelData
                    highlighted: ListView.isCurrentItem

                    contentItem: Text {
                        text: entry.text
                        font.family: Theme.family
                        color: Theme.text
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }

                    background: Rectangle {
                        color: entry.highlighted || entry.hovered ? Theme.key : Theme.background
                        radius: 3
                    }

                    onClicked: picker.selectFamily(modelData)
                }

                Label {
                    anchors.centerIn: parent
                    visible: fontList.count === 0
                    text: qsTr("No matching fonts")
                    color: Theme.secondary
                }
            }
        }
    }
}
