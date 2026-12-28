import QtQuick

// Große Uhr mit Datum, mittig. Auf niedrigen Bildschirmen wird sie kleiner.
Column {
    id: clock

    property real room: 1080
    property bool german: true

    Tokens { id: tokens }

    Text {
        id: time
        anchors.horizontalCenter: parent.horizontalCenter
        color: tokens.text
        font { family: tokens.family; pixelSize: Math.min(128, clock.room * 0.13); weight: Font.DemiBold; features: { "tnum": 1 } }
        lineHeight: 0.95
    }
    Text {
        id: date
        anchors.horizontalCenter: parent.horizontalCenter
        color: tokens.text
        font { family: tokens.family; pixelSize: 21; weight: Font.Medium }
    }
    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            const now = new Date();
            time.text = Qt.formatTime(now, "HH:mm");
            date.text = now.toLocaleDateString(Qt.locale(), clock.german ? "dddd, d. MMMM" : "dddd, MMMM d");
        }
    }
}
