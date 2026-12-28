import QtQuick
import QtQuick.Templates as T

// Eingabefeld. Verdeckte Zeichen erscheinen als Quadrate.
T.TextField {
    id: field

    property string hint

    Tokens { id: tokens }

    implicitHeight: 52
    leftPadding: 16
    rightPadding: echoMode === TextInput.Password ? height + 12 : 16
    color: tokens.text
    selectionColor: tokens.accent
    selectedTextColor: tokens.background
    passwordCharacter: "\u25A0"
    font { family: tokens.family; pixelSize: 17; letterSpacing: echoMode === TextInput.Password && text.length > 0 ? 3 : 0 }
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true
    Accessible.name: hint

    background: Rectangle {
        color: tokens.raised
        border.color: field.activeFocus ? tokens.accent : tokens.muted
        border.width: field.activeFocus ? 2 : 1
        Behavior on border.color { ColorAnimation { duration: tokens.fast } }
    }
    Text {
        anchors { left: parent.left; leftMargin: field.leftPadding; verticalCenter: parent.verticalCenter }
        visible: field.text.length === 0 && field.preeditText.length === 0
        // Platz für den breiten Cursor lassen
        leftPadding: 14
        text: field.hint
        color: tokens.muted
        font { family: tokens.family; pixelSize: 17 }
    }
    cursorDelegate: Rectangle {
        id: caret
        width: 9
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
