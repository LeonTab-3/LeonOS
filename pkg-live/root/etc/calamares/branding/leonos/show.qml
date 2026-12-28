import QtQuick
import calamares.slideshow 1.0

Presentation {
    id: presentation

    readonly property var pages: [
        ["Windows-Programme", "Doppelklick auf eine .exe oder .msi genügt."],
        ["Der App-Store", "Tausende Apps von Flathub, installiert mit einem Klick."],
        ["Claude Code", "Der KI-Assistent ist schon da. Du findest ihn unten in der Leiste."],
        ["Sicherungspunkte", "Vor jedem „leon update“ wird der Systemstand gesichert."],
    ]

    Timer {
        interval: 9000
        running: presentation.activatedInCalamares
        repeat: true
        onTriggered: presentation.goToNextSlide()
    }

    Rectangle {
        anchors.fill: parent
        color: "#17121f"
        z: -1
    }

    Repeater {
        model: presentation.pages
        Slide {
            anchors.fill: parent
            Column {
                anchors.centerIn: parent
                spacing: 18
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: modelData[0]
                    color: "#f2a33a"
                    font.pixelSize: 36
                    font.bold: true
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: modelData[1]
                    color: "#ffe2b0"
                    font.pixelSize: 18
                }
            }
        }
    }
}
