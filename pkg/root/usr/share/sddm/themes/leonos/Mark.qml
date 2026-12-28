import QtQuick

// Das Zeichen im Raster von 24 Einheiten, dieselben Maße wie in assets/generate.py
Item {
    id: mark

    property color letter
    property color cursor
    property real cursorOpacity: 1
    readonly property real unit: width / 24

    height: width

    Rectangle { x: 3 * mark.unit; y: 2 * mark.unit; width: 5 * mark.unit; height: 20 * mark.unit; color: mark.letter }
    Rectangle { x: 3 * mark.unit; y: 17 * mark.unit; width: 18 * mark.unit; height: 5 * mark.unit; color: mark.letter }
    Rectangle { x: 12 * mark.unit; y: 2 * mark.unit; width: 9 * mark.unit; height: 11 * mark.unit; color: mark.cursor; opacity: mark.cursorOpacity }
}
