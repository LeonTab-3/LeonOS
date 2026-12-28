import QtQuick
import QtQuick.Templates as T

// Beschriftete Schaltfläche, wahlweise mit Auswahlliste
T.AbstractButton {
    id: choice

    // Wofür die Auswahl steht. Ein Vorleser sagt dann "Sitzung: Plasma" statt nur "Plasma".
    property string purpose: ""
    property var options: []
    property int current: -1
    // Der Kontoname steht größer und heller als die Nebensachen am unteren Rand.
    property bool prominent: false
    signal chosen(int index)

    Tokens { id: tokens }

    // Lange Namen werden gekürzt, statt den Nachbarn zu überdecken.
    property real widest: 400
    implicitWidth: Math.min(widest, label.implicitWidth + (arrow.visible ? 18 : 14))
    implicitHeight: 44
    Accessible.role: Accessible.Button
    Accessible.name: purpose.length > 0 ? purpose + ": " + text : text
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()
    onClicked: if (options.length > 0) list.open()

    background: Rectangle {
        color: choice.down ? tokens.line : choice.hovered || choice.activeFocus ? tokens.raised : "transparent"
        border.width: choice.activeFocus ? 2 : 0
        border.color: tokens.text
        Behavior on color { ColorAnimation { duration: tokens.fast } }
    }
    contentItem: Text {
        id: label
        leftPadding: 14
        rightPadding: arrow.visible ? 32 : 0
        elide: Text.ElideRight
        text: choice.text
        color: choice.prominent || choice.hovered || choice.activeFocus ? tokens.text : tokens.muted
        font { family: tokens.family; pixelSize: choice.prominent ? 22 : 15 }
        verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: tokens.fast } }
    }

    // Pfeil aus Quadraten, nur wenn es etwas auszuwählen gibt
    Item {
        id: arrow
        visible: choice.options.length > 1
        anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter; verticalCenterOffset: 1 }
        width: 10
        height: 6
        Repeater {
            model: [[0, 0], [1, 1], [2, 2], [3, 1], [4, 0]]
            Rectangle {
                required property var modelData
                x: modelData[0] * 2
                y: modelData[1] * 2
                width: 2
                height: 2
                color: label.color
            }
        }
    }

    T.Popup {
        id: list
        y: -height - 4
        width: Math.max(220, choice.width)
        height: entries.contentHeight + 2
        padding: 1
        focus: true
        onOpened: entries.currentIndex = choice.current

        background: Rectangle { color: tokens.raised; border.color: tokens.line }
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
                    color: entry.highlighted || entry.hovered ? tokens.line : "transparent"
                    border.width: entry.highlighted ? 2 : 0
                    border.color: tokens.text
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
