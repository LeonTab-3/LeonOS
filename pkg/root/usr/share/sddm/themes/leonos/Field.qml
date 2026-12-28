import QtQuick
import QtQuick.Templates as T

// Eingabefeld als Glaskapsel. Verdeckte Zeichen erscheinen als Punkte.
T.TextField {
    id: field

    property string hint

    Tokens { id: tokens }

    implicitHeight: 52
    leftPadding: 22
    rightPadding: echoMode === TextInput.Password ? height + 10 : 22
    color: tokens.text
    selectionColor: tokens.accent
    selectedTextColor: tokens.background
    clip: true
    passwordCharacter: "\u25CF"
    font { family: tokens.family; pixelSize: 17; letterSpacing: echoMode === TextInput.Password && text.length > 0 ? 3 : 0 }
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true
    Accessible.name: hint

    background: Rectangle {
        radius: height / 2
        color: Qt.alpha(tokens.background, 0.55)
        border.color: field.activeFocus ? tokens.accent : tokens.muted
        border.width: field.activeFocus ? 2 : 1
        Behavior on border.color { ColorAnimation { duration: tokens.fast } }
    }
    Text {
        anchors { left: parent.left; leftMargin: field.leftPadding; verticalCenter: parent.verticalCenter }
        visible: field.text.length === 0 && field.preeditText.length === 0
        leftPadding: 4
        text: field.hint
        color: tokens.muted
        font { family: tokens.family; pixelSize: 17 }
    }
    cursorDelegate: Rectangle {
        id: caret
        width: 2
        radius: 1
        color: tokens.accent
        visible: field.activeFocus
        SequentialAnimation on opacity {
            running: field.activeFocus && Qt.styleHints.cursorFlashTime > 0
            loops: Animation.Infinite
            PauseAnimation { duration: 600 }
            PropertyAction { value: 0.15 }
            PauseAnimation { duration: 500 }
            PropertyAction { value: 1 }
        }
    }
}
