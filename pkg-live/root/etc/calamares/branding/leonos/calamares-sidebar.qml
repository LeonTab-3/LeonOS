import QtQuick
import io.calamares.core 1.0
import io.calamares.ui 1.0

// Schritte der Installation: erledigte gefüllt, der aktuelle hell, kommende leise.
Rectangle {
    id: sidebar

    anchors.fill: parent
    color: Branding.styleString(Branding.SidebarBackground)

    Image {
        id: mark
        x: 24
        y: 28
        width: 40
        height: 40
        source: "file:/" + Branding.imagePath(Branding.ProductLogo)
        smooth: true
        mipmap: true
    }

    Column {
        anchors { top: mark.bottom; topMargin: 32; left: parent.left; right: parent.right }
        Repeater {
            model: ViewManager
            Rectangle {
                id: step
                required property int index
                required property string display
                readonly property bool current: index === ViewManager.currentStepIndex
                readonly property bool done: index < ViewManager.currentStepIndex

                width: parent.width
                height: 42
                color: current ? Branding.styleString(Branding.SidebarBackgroundCurrent) : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: display + (current ? ", " + qsTr("aktuell") : done ? ", " + qsTr("erledigt") : "")

                Rectangle {
                    x: 27
                    anchors.verticalCenter: parent.verticalCenter
                    width: 8
                    height: 8
                    color: step.current || step.done ? "#ff2e3e" : "#2a1f21"
                    opacity: step.done ? 0.45 : 1
                }
                Text {
                    anchors { left: parent.left; leftMargin: 50; right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
                    text: step.display
                    elide: Text.ElideRight
                    color: Branding.styleString(step.current ? Branding.SidebarTextCurrent : Branding.SidebarText)
                    font { family: "IBM Plex Mono"; pixelSize: 14; weight: step.current ? Font.DemiBold : Font.Normal }
                }
            }
        }
    }

    Rectangle { anchors { top: parent.top; bottom: parent.bottom; right: parent.right } width: 1; color: "#2a1f21" }
}
