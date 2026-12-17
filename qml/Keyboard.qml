import QtQuick

Item {
    id: board
    required property var keys
    property string fontFamily: Theme.family
    property string nameQuery: ""
    property bool editingEnabled: false
    signal keyClicked(int index)
    property Item hoveredKey: null
    readonly property var hoveredData: hoveredKey ? hoveredKey.modelData : null
    readonly property bool hoveredOnLeft: hoveredKey
        ? hoveredKey.mapToItem(board, hoveredKey.width / 2, 0).x < width / 2
        : false
    readonly property real unit: Math.min(width / 22.5, height / 6.5)

    Item {
        anchors.centerIn: parent
        width: 22.5 * board.unit
        height: 6.5 * board.unit

        Repeater {
            model: board.keys
            Rectangle {
                id: cap
                required property var modelData
                required property int index
                x: modelData.X * board.unit + 2
                y: modelData.Y * board.unit + 2
                width: modelData.Width * board.unit - 4
                height: modelData.Height * board.unit - 4
                radius: 5
                readonly property bool matchesSearch: board.nameQuery.length > 0
                    && modelData.UnicodeNames.some(Name => Name.toLowerCase().includes(board.nameQuery))
                color: matchesSearch ? Theme.searchMatch : Theme.key
                border.color: Theme.border
                Accessible.role: Accessible.StaticText
                Accessible.name: modelData.Legend || modelData.Levels.filter(Symbol => Symbol.length).join(", ")

                TapHandler {
                    enabled: board.editingEnabled && cap.modelData.IsCharacterKey
                    onTapped: board.keyClicked(cap.index)
                }

                HoverHandler {
                    onHoveredChanged: {
                        if (hovered)
                            board.hoveredKey = cap
                        else if (board.hoveredKey === cap)
                            board.hoveredKey = null
                    }
                }

                Text {
                    anchors.centerIn: parent
                    width: parent.width - 4
                    horizontalAlignment: Text.AlignHCenter
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 1
                    text: cap.modelData.Legend
                    color: Theme.text
                    font.family: board.fontFamily
                    font.pixelSize: Math.max(9, board.unit * 0.22)
                }

                Repeater {
                    model: cap.modelData.Levels.length
                    Text {
                        required property int index
                        readonly property int columns: Math.max(1, Math.ceil(cap.modelData.Levels.length / 2))
                        x: 2 + Math.floor(index / 2) * width
                        y: (index % 2 === 0 ? cap.height / 2 : 0)
                        width: (cap.width - 4) / columns
                        height: cap.height / 2
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 1
                        text: cap.modelData.Levels[index]
                        color: index === 0 ? Theme.text : Theme.secondary
                        font.family: board.fontFamily
                        font.pixelSize: Math.max(8, board.unit * (columns > 2 ? 0.21 : 0.27))
                    }
                }
            }
        }
    }
}
