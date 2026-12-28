import QtQuick
import calamares.slideshow 1.0

// Läuft, während LeonOS auf die Festplatte kopiert wird.
Presentation {
    id: presentation

    readonly property var pages: [
        ["Zieh einfach alles rein", "Windows-, Linux- und Mac-Dateien erkennt die Zentrale am Inhalt. Sie startet oder installiert das Programm oder schlägt die passende Linux-Version vor."],
        ["Fünf Terminals, ein Griff", "Linux, Windows CMD, PowerShell, Zsh und Claude Code. Strg+Alt+1 bis 5 wechselt zwischen ihnen."],
        ["Spiele holen", "Steam, Heroic, Lutris und Bottles kommen mit dem Befehl leon games."],
        ["Kali ist einen Befehl entfernt", "leon box kali richtet Kali im Container ein. Das geht genauso mit Arch, Fedora, Debian und Ubuntu."],
        ["Zurück ist immer möglich", "Vor jedem leon update entsteht ein Sicherungspunkt."],
    ]

    Timer {
        interval: 12000
        running: presentation.activatedInCalamares
        repeat: true
        onTriggered: presentation.goToNextSlide()
    }

    Rectangle { anchors.fill: parent; color: "#07090c"; z: -2 }
    // Die Wellen beginnen rechts vom Text und laufen nach links ins Dunkle aus.
    Image {
        x: parent.width * 0.34
        width: parent.width
        height: parent.height
        z: -1
        source: "wellen.png"
        fillMode: Image.PreserveAspectCrop
        horizontalAlignment: Image.AlignRight
        Rectangle {
            width: parent.width * 0.3
            height: parent.height
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0; color: "#07090c" }
                GradientStop { position: 1; color: "#0007090c" }
            }
        }
    }

    Repeater {
        model: presentation.pages
        Slide {
            id: slide
            required property var modelData
            anchors.fill: parent
            Column {
                x: 48
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(400, slide.width - 2 * x)
                spacing: 16
                Text {
                    width: parent.width
                    text: slide.modelData[0]
                    color: "#e6eef2"
                    wrapMode: Text.WordWrap
                    lineHeight: 1.05
                    font { family: "IBM Plex Sans"; pixelSize: 36; weight: Font.Light }
                }
                Text {
                    width: parent.width
                    text: slide.modelData[1]
                    color: "#82929c"
                    wrapMode: Text.WordWrap
                    lineHeight: 1.35
                    font { family: "IBM Plex Sans"; pixelSize: 17 }
                }
            }
        }
    }

    Row {
        x: 48
        anchors { bottom: parent.bottom; bottomMargin: 40 }
        spacing: 6
        Repeater {
            model: presentation.pages.length
            Rectangle {
                required property int index
                width: 8
                height: 8
                color: index === presentation.currentSlide ? "#8fe3ff" : "#232629"
            }
        }
    }
}
