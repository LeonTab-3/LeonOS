import QtQuick
import org.kde.kirigami as Kirigami

// Ladebild nach der Anmeldung. Es zeigt dasselbe Zeichen an derselben Stelle wie das
// Startbild. Darunter füllen sich die Quadrate mit jedem geladenen Teil der Oberfläche.
Rectangle {
    id: root

    readonly property int steps: 6
    readonly property bool animated: Kirigami.Units.longDuration > 1
    property int stage: 0

    color: "#000000"

    Mark {
        id: mark
        anchors.centerIn: parent
        width: 160
        letter: "#ece7e7"
        cursor: "#ff2e3e"

        SequentialAnimation on cursorOpacity {
            running: root.animated
            loops: Animation.Infinite
            PauseAnimation { duration: 600 }
            NumberAnimation { to: 0.12; duration: 120 }
            PauseAnimation { duration: 380 }
            NumberAnimation { to: 1; duration: 120 }
        }
    }

    Row {
        anchors { horizontalCenter: parent.horizontalCenter; top: mark.bottom; topMargin: 48 }
        spacing: 6
        Repeater {
            model: root.steps
            Rectangle {
                required property int index
                width: 8
                height: 8
                color: index < root.stage ? "#ff2e3e" : "#2a1f21"
                Behavior on color { enabled: root.animated; ColorAnimation { duration: 180 } }
            }
        }
    }
}
