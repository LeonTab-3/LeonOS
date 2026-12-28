import QtQuick

// Runde Glasblase mit dem Anfangsbuchstaben des Kontos
Rectangle {
    id: avatar

    property string name
    height: width
    radius: width / 2
    border { width: 1.5; color: Qt.alpha(tokens.text, 0.5) }
    gradient: Gradient {
        GradientStop { position: 0; color: Qt.alpha(tokens.accent, 0.75) }
        GradientStop { position: 0.55; color: Qt.alpha(tokens.violet, 0.6) }
        GradientStop { position: 1; color: Qt.alpha(tokens.rose, 0.65) }
    }

    Tokens { id: tokens }
    Text {
        anchors.centerIn: parent
        text: avatar.name.charAt(0).toUpperCase()
        textFormat: Text.PlainText
        color: tokens.text
        font { family: tokens.family; pixelSize: avatar.width * 0.42; weight: Font.DemiBold }
    }
    // Glanzlicht oben links
    Rectangle {
        x: avatar.width * 0.16
        y: avatar.width * 0.15
        width: avatar.width * 0.24
        height: avatar.width * 0.11
        radius: height / 2
        rotation: -38
        color: Qt.alpha(tokens.text, 0.6)
    }
}
