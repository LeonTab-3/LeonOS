import QtQuick

// Farben, Schrift und Dauer, dieselben wie in assets/farben.py und in der Zentrale
QtObject {
    readonly property color background: "#07090c"
    readonly property color raised: "#0f151a"
    readonly property color line: "#232629"
    readonly property color text: "#e6eef2"
    readonly property color muted: "#82929c"
    readonly property color accent: "#8fe3ff"
    readonly property color alert: "#ff6b3d"
    readonly property string family: "IBM Plex Sans"
    readonly property int fast: 120
    readonly property int slow: 520
}
