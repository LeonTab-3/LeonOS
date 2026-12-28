import QtQuick

// Das Zeichen aus assets/generate.py: ein weiches L und darüber die Seifenblase, die für sich schweben kann
Item {
    id: mark

    // Verschiebung der Blase in Einheiten des Rasters von 24
    property real lift: 0

    height: width

    Image {
        anchors.fill: parent
        source: "file:///usr/share/leonos/zeichen/buchstabe.svg"
        sourceSize: Qt.size(mark.width, mark.height)
    }
    Image {
        y: -mark.lift * mark.width / 24
        width: mark.width
        height: mark.height
        source: "file:///usr/share/leonos/zeichen/blase.svg"
        sourceSize: Qt.size(mark.width, mark.height)
    }
}
