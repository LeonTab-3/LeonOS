import QtQuick

// Farben, Schrift und Dauer, dieselben wie in assets/farben.py und in der Zentrale
QtObject {
    readonly property color background: "#05070f"
    readonly property color raised: "#111830"
    readonly property color line: "#2a2d35"
    readonly property color text: "#eef2ff"
    readonly property color muted: "#9aa6c8"
    readonly property color accent: "#5cc8ff"
    readonly property color violet: "#a58bff"
    readonly property color rose: "#ff7ab8"
    readonly property color alert: "#ffb454"
    // Glas: helle Flächen, durch die der Hintergrund scheint
    readonly property color glass: Qt.alpha(text, 0.10)
    readonly property color glassBright: Qt.alpha(text, 0.20)
    readonly property color edge: Qt.alpha(text, 0.24)
    readonly property string family: "Manrope"
    readonly property int fast: 140
    readonly property int slow: 520
}
