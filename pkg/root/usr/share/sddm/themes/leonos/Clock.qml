import QtQuick

// Große Uhr mit Datum. Auf niedrigen Bildschirmen wird sie kleiner.
Column {
    id: clock

    property real room: 1080
    property bool german: true

    Tokens { id: tokens }

    Text {
        id: time
        x: -5
        color: tokens.text
        font { family: tokens.family; pixelSize: Math.min(128, clock.room * 0.13); weight: Font.Light; features: { "tnum": 1 } }
        lineHeight: 0.95
    }
    Text {
        id: date
        color: tokens.muted
        font { family: tokens.family; pixelSize: 20 }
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
