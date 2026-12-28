import QtQuick
import QtQuick.Templates as T

// Passwortfeld mit Pfeilknopf. Während der Prüfung ist es gesperrt.
Field {
    id: field

    // Was der Knopf tut, für Vorleser
    property string action
    property bool busy: false

    echoMode: TextInput.Password
    enabled: !busy

    Tokens { id: tokens }

    T.AbstractButton {
        id: enter
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
        width: height
        activeFocusOnTab: true
        Accessible.name: field.action
        onClicked: field.accepted()
        Keys.onReturnPressed: field.accepted()
        Keys.onEnterPressed: field.accepted()
        background: Rectangle {
            color: enter.down || enter.hovered || enter.activeFocus ? tokens.text : tokens.accent
            Behavior on color { ColorAnimation { duration: tokens.fast } }
            // Fokus: dunkle Linie im hellen Feld
            Rectangle {
                anchors { fill: parent; margins: 4 }
                visible: enter.activeFocus
                color: "transparent"
                border { width: 2; color: tokens.background }
            }
        }
        // Pfeil aus Quadraten, beim Prüfen blinkt er wie ein Cursor
        contentItem: Item {
            Repeater {
                model: [[0, 3], [1, 3], [2, 3], [3, 3], [4, 3], [5, 3], [6, 3], [4, 1], [5, 2], [4, 5], [5, 4]]
                Rectangle {
                    required property var modelData
                    x: enter.width / 2 + (modelData[0] - 3.5) * 3
                    y: enter.height / 2 + (modelData[1] - 3.5) * 3
                    width: 3
                    height: 3
                    color: tokens.background
                }
            }
            SequentialAnimation on opacity {
                running: field.busy
                loops: Animation.Infinite
                alwaysRunToEnd: true
                NumberAnimation { to: 0.15; duration: tokens.slow }
                NumberAnimation { to: 1; duration: tokens.slow }
            }
        }
    }
}
