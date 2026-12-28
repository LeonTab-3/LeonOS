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

    property bool paused: false
    // Die Leertaste blättert sonst auch dann, wenn die Pause-Taste den Fokus hat.
    keyShortcutsEnabled: !pause.activeFocus

    Timer {
        interval: 12000
        running: presentation.activatedInCalamares && !presentation.paused
        repeat: true
        onTriggered: presentation.goToNextSlide()
    }

    Rectangle { anchors.fill: parent; color: "#05070f"; z: -2 }
    // Die Blasen beginnen rechts vom Text und laufen nach links ins Dunkle aus.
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
                GradientStop { position: 0; color: "#05070f" }
                GradientStop { position: 1; color: "#0005070f" }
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
                    color: "#eef2ff"
                    wrapMode: Text.WordWrap
                    lineHeight: 1.05
                    font { family: "Manrope"; pixelSize: 36; weight: Font.DemiBold }
                }
                Text {
                    width: parent.width
                    text: slide.modelData[1]
                    color: "#9aa6c8"
                    wrapMode: Text.WordWrap
                    lineHeight: 1.35
                    font { family: "Manrope"; pixelSize: 17 }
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
                radius: 4
                color: index === presentation.currentSlide ? "#5cc8ff" : "#2a2d35"
            }
        }
    }

    // Wer länger liest, hält die Seiten an.
    Item {
        id: pause
        x: 48 + presentation.pages.length * 14 + 6
        anchors { bottom: parent.bottom; bottomMargin: 28 }
        width: 32
        height: 32
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: presentation.paused ? "Seiten weiterlaufen lassen" : "Seiten anhalten"
        Accessible.onPressAction: toggle()
        Keys.onSpacePressed: toggle()
        Keys.onReturnPressed: toggle()
        function toggle() { presentation.paused = !presentation.paused; }

        Rectangle { anchors.fill: parent; radius: height / 2; color: "transparent"; border.width: pause.activeFocus ? 2 : 0; border.color: "#eef2ff" }
        // Zwei Balken zum Anhalten, ein Dreieck zum Weiterlaufen
        Repeater {
            model: presentation.paused ? [[0, 0, 5], [1, 1, 3], [2, 2, 1]] : [[0, 0, 5], [2, 0, 5]]
            Rectangle {
                required property var modelData
                x: 11 + modelData[0] * 3
                y: 9 + modelData[1] * 3
                width: 3
                height: modelData[2] * 3
                color: area.containsMouse || pause.activeFocus ? "#eef2ff" : "#9aa6c8"
            }
        }
        MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; onClicked: pause.toggle() }
    }
}
