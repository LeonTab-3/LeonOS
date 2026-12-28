import QtQuick

// Farben, Schrift und Dauer, dieselben wie in assets/farben.py und in der Zentrale
QtObject {
    readonly property color background: "#000000"
    readonly property color raised: "#120b0c"
    readonly property color line: "#2a1f21"
    readonly property color text: "#ece7e7"
    readonly property color muted: "#9a8f90"
    readonly property color accent: "#ff2e3e"
    readonly property color alert: "#ffb020"
    readonly property string family: "IBM Plex Mono"
    readonly property int fast: 120
    readonly property int slow: 520
}
