import QtQuick
import QtQuick.Templates as T

// Beschriftete Glaskapsel, wahlweise mit Auswahlliste
T.AbstractButton {
    id: choice

    // Wofür die Auswahl steht. Ein Vorleser sagt dann "Sitzung: Plasma" statt nur "Plasma".
    property string purpose: ""
    property var options: []
    property int current: -1
    // Der Kontoname steht größer und heller als die Nebensachen am unteren Rand.
    property bool prominent: false
    // Ständig sichtbare Fläche statt erst unter der Maus
    property bool filled: false
    signal chosen(int index)

    Tokens { id: tokens }

    // Lange Namen werden gekürzt, statt den Nachbarn zu überdecken.
    property real widest: 400
    implicitWidth: Math.min(widest, label.implicitWidth + 2)
    implicitHeight: 44
    Accessible.role: Accessible.Button
    Accessible.name: purpose.length > 0 ? purpose + ": " + text : text
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()
    onClicked: if (options.length > 0) list.open()

    background: Rectangle {
        radius: height / 2
        color: choice.down ? Qt.alpha(tokens.accent, 0.35) : choice.hovered || choice.activeFocus ? tokens.glassBright : choice.filled ? tokens.glass : "transparent"
        border.width: choice.activeFocus ? 2 : choice.filled || choice.hovered ? 1 : 0
        border.color: choice.activeFocus ? tokens.accent : tokens.edge
        Behavior on color { ColorAnimation { duration: tokens.fast } }
    }
    contentItem: Text {
        id: label
        leftPadding: 18
        rightPadding: arrow.visible ? 38 : 18
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: choice.text
        color: choice.prominent || choice.filled || choice.hovered || choice.activeFocus ? tokens.text : tokens.muted
        font { family: tokens.family; pixelSize: choice.prominent ? 20 : 15; weight: choice.prominent ? Font.DemiBold : Font.Medium }
        verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: tokens.fast } }
    }

    // Pfeil, nur wenn es etwas auszuwählen gibt
    Item {
        id: arrow
        visible: choice.options.length > 1
        anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        width: 11
        height: 6
        Repeater {
            model: [45, -45]
            Rectangle {
                required property int index
                required property int modelData
                x: index * 4
                y: 2
                width: 7
                height: 1.8
                radius: 1
                rotation: modelData
                antialiasing: true
                color: label.color
            }
        }
    }

    T.Popup {
        id: list
        x: (choice.width - width) / 2
        y: -height - 8
        width: Math.max(220, choice.width)
        height: entries.contentHeight + 12
        padding: 6
        focus: true
        onOpened: entries.currentIndex = choice.current

        background: Rectangle { radius: 18; color: tokens.raised; border.color: tokens.edge }
        contentItem: ListView {
            id: entries
            model: choice.options
            focus: true
            interactive: false
            keyNavigationEnabled: true
            delegate: T.ItemDelegate {
                id: entry
                required property int index
                required property string modelData
                width: ListView.view.width
                height: 44
                text: modelData
                highlighted: ListView.isCurrentItem
                onClicked: pick()
                Keys.onReturnPressed: pick()
                Keys.onEnterPressed: pick()
                function pick() {
                    choice.chosen(index);
                    list.close();
                }
                background: Rectangle {
                    radius: 12
                    color: entry.highlighted || entry.hovered ? tokens.glass : "transparent"
                    border.width: entry.highlighted ? 2 : 0
                    border.color: tokens.accent
                }
                contentItem: Text {
                    leftPadding: 14
                    text: entry.text
                    color: entry.index === choice.current ? tokens.accent : tokens.text
                    elide: Text.ElideRight
                    font { family: tokens.family; pixelSize: 15 }
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
