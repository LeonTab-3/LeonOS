import QtQuick
import org.kde.kirigami as Kirigami

// Ladebild nach der Anmeldung. Es zeigt dasselbe Zeichen an derselben Stelle wie das
// Startbild. Die Kapsel darunter füllt sich mit jedem geladenen Teil der Oberfläche.
Rectangle {
    id: root

    readonly property int steps: 6
    readonly property bool animated: Kirigami.Units.longDuration > 1
    property int stage: 0

    color: "#05070f"

    Mark {
        id: mark
        anchors.centerIn: parent
        width: 160

        SequentialAnimation on lift {
            running: root.animated
            loops: Animation.Infinite
            NumberAnimation { to: 1.2; duration: 1100; easing.type: Easing.InOutSine }
            NumberAnimation { to: 0; duration: 1100; easing.type: Easing.InOutSine }
        }
    }

    Rectangle {
        anchors { horizontalCenter: parent.horizontalCenter; top: mark.bottom; topMargin: 48 }
        width: 180
        height: 6
        radius: 3
        color: "#2a2d35"

        Rectangle {
            width: Math.max(height, parent.width * Math.min(1, root.stage / root.steps))
            height: parent.height
            radius: 3
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "#5cc8ff" }
                GradientStop { position: 1; color: "#a58bff" }
            }
            Behavior on width { enabled: root.animated; NumberAnimation { duration: 260; easing.type: Easing.OutCubic } }
        }
    }
}
