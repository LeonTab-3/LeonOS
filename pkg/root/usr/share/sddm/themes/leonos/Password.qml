import QtQuick
import QtQuick.Templates as T

// Passwortfeld mit runder Pfeilblase. Während der Prüfung ist es gesperrt.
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
        anchors { right: parent.right; top: parent.top; bottom: parent.bottom; margins: 6 }
        width: height
        activeFocusOnTab: true
        Accessible.name: field.action
        onClicked: field.accepted()
        Keys.onReturnPressed: field.accepted()
        Keys.onEnterPressed: field.accepted()
        background: Rectangle {
            radius: height / 2
            color: enter.down || enter.hovered || enter.activeFocus ? tokens.text : tokens.accent
            Behavior on color { ColorAnimation { duration: tokens.fast } }
            // Fokus: dunkler Ring im hellen Knopf
            Rectangle {
                anchors { fill: parent; margins: 3 }
                visible: enter.activeFocus
                radius: height / 2
                color: "transparent"
                border { width: 2; color: tokens.background }
            }
        }
        // Pfeil aus drei runden Strichen, beim Prüfen atmet er
        contentItem: Item {
            Repeater {
                model: [[-7, 0, 14, 0], [0, -3.2, 9, 45], [0, 3.2, 9, -45]]
                Rectangle {
                    required property var modelData
                    x: enter.width / 2 + modelData[0]
                    y: enter.height / 2 + modelData[1] - height / 2
                    width: modelData[2]
                    height: 2.4
                    radius: height / 2
                    rotation: modelData[3]
                    antialiasing: true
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
