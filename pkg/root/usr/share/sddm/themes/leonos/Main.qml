import QtQuick
import QtQuick.Templates as T

// Anmeldung: links in der dunklen Hälfte des Hintergrunds, an derselben Kante wie das Startmenü.
Item {
    id: root

    width: 1920
    height: 1080

    readonly property bool german: Qt.locale().name.startsWith("de")
    readonly property real edge: Math.max(48, width * 0.08)
    property int session: sessionModel.lastIndex
    property string user: userModel.lastUser
    property bool busy: false

    function say(de, en) { return german ? de : en; }
    function titles(source) {
        const names = [];
        for (let row = 0; row < source.count; ++row)
            names.push(source.objectAt(row)?.title ?? "");
        return names;
    }
    function login() {
        if (busy || name.length === 0)
            return;
        busy = true;
        notice.text = "";
        sddm.login(name, password.text, session);
    }
    // Ohne Vorauswahl oder bei unbekanntem Namen tippt man ihn selbst.
    readonly property string name: nameField.visible ? nameField.text : user

    Tokens { id: tokens }

    // Namen der Konten und Sitzungen als gewöhnliche Listen
    Instantiator {
        id: users
        model: userModel
        delegate: QtObject {
            required property string name
            required property string realName
            readonly property string title: realName.length > 0 ? realName : name
        }
    }
    Instantiator {
        id: sessions
        model: sessionModel
        delegate: QtObject {
            required property string name
            // "Plasma (Wayland)" genügt als "Plasma"
            readonly property string title: name.replace(/ \(Wayland\)$/, "")
        }
    }
    readonly property int userIndex: {
        for (let row = 0; row < users.count; ++row)
            if (users.objectAt(row)?.name === user)
                return row;
        return -1;
    }

    Connections {
        target: sddm
        function onLoginFailed() {
            root.busy = false;
            notice.text = root.say("Das Passwort stimmt nicht. Versuch es noch einmal.", "Wrong password. Please try again.");
            password.text = "";
            password.forceActiveFocus();
        }
        function onInformationMessage(message) {
            root.busy = false;
            notice.text = message;
            password.forceActiveFocus();
        }
    }

    Rectangle { anchors.fill: parent; color: tokens.background }
    Image {
        anchors.fill: parent
        source: config.background
        fillMode: Image.PreserveAspectCrop
        horizontalAlignment: Image.AlignRight
        sourceSize.width: root.width
        asynchronous: true
        opacity: status === Image.Ready ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: tokens.slow; easing.type: Easing.OutCubic } }
    }

    Mark {
        visible: root.height >= 480
        x: root.edge - 3 * unit
        y: root.height * 0.08
        width: 48
        letter: tokens.text
        cursor: tokens.accent
    }

    Column {
        x: root.edge
        y: Math.min(root.height * 0.24, form.y - height - 16)
        Text {
            id: clock
            x: -5
            color: tokens.text
            font { family: tokens.family; pixelSize: Math.min(128, root.height * 0.13); weight: Font.Light; features: { "tnum": 1 } }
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
                clock.text = Qt.formatTime(now, "HH:mm");
                date.text = now.toLocaleDateString(Qt.locale(), root.say("dddd, d. MMMM", "dddd, MMMM d"));
            }
        }
    }

    Column {
        id: form
        x: root.edge
        // Auf niedrigen Bildschirmen rückt das Formular hoch, bevor es auf die untere Zeile stößt.
        y: Math.min(root.height * 0.53, footer.y - height - 12)
        width: Math.min(400, root.width - 2 * root.edge)
        spacing: 14

        Choice {
            x: -14
            prominent: true
            purpose: root.say("Konto", "Account")
            visible: root.userIndex >= 0
            text: users.objectAt(root.userIndex)?.title ?? ""
            options: users.count > 1 ? root.titles(users) : []
            current: root.userIndex
            onChosen: index => {
                root.user = users.objectAt(index).name;
                password.forceActiveFocus();
            }
        }

        Field {
            id: nameField
            width: parent.width
            visible: root.userIndex < 0
            hint: root.say("Benutzername", "User name")
            onAccepted: password.forceActiveFocus()
        }

        Field {
            id: password
            width: parent.width
            hint: root.say("Passwort", "Password")
            echoMode: TextInput.Password
            enabled: !root.busy
            focus: root.userIndex >= 0
            onAccepted: root.login()

            T.AbstractButton {
                id: enter
                anchors { right: parent.right; top: parent.top; bottom: parent.bottom }
                width: height
                activeFocusOnTab: true
                Accessible.name: root.say("Anmelden", "Log in")
                onClicked: root.login()
                Keys.onReturnPressed: root.login()
                Keys.onEnterPressed: root.login()
                background: Rectangle {
                    color: enter.down || enter.hovered || enter.activeFocus ? tokens.text : tokens.accent
                    Behavior on color { ColorAnimation { duration: tokens.fast } }
                    // Fokus: dunkle Linie im hellen Feld
                    Rectangle {
                        anchors { fill: parent; margins: 4 }
                        visible: enter.activeFocus
                        color: "transparent"
                        border { width: 2; color: tokens.background }
                    }
                }
                // Pfeil aus Quadraten, beim Prüfen blinkt er wie ein Cursor
                contentItem: Item {
                    Repeater {
                        model: [[0, 3], [1, 3], [2, 3], [3, 3], [4, 3], [5, 3], [6, 3], [4, 1], [5, 2], [4, 5], [5, 4]]
                        Rectangle {
                            required property var modelData
                            x: enter.width / 2 + (modelData[0] - 3.5) * 3
                            y: enter.height / 2 + (modelData[1] - 3.5) * 3
                            width: 3
                            height: 3
                            color: tokens.background
                        }
                    }
                    SequentialAnimation on opacity {
                        running: root.busy
                        loops: Animation.Infinite
                        alwaysRunToEnd: true
                        NumberAnimation { to: 0.15; duration: tokens.slow }
                        NumberAnimation { to: 1; duration: tokens.slow }
                    }
                }
            }
        }

        Text {
            id: notice
            width: parent.width
            wrapMode: Text.WordWrap
            color: tokens.alert
            font { family: tokens.family; pixelSize: 15 }
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }
        Text {
            visible: keyboard.capsLock
            color: tokens.muted
            text: root.say("Die Feststelltaste ist an.", "Caps Lock is on.")
            font { family: tokens.family; pixelSize: 15 }
        }
    }

    Row {
        id: footer
        x: root.edge - 14
        anchors { bottom: parent.bottom; bottomMargin: root.height * 0.06 }
        spacing: 4

        Choice {
            purpose: root.say("Sitzung", "Session")
            text: sessions.objectAt(root.session)?.title ?? root.say("Sitzung", "Session")
            options: sessions.count > 1 ? root.titles(sessions) : []
            current: root.session
            visible: sessions.count > 1
            onChosen: index => root.session = index
        }
        Choice {
            purpose: root.say("Tastatur", "Keyboard")
            text: keyboard.layouts[keyboard.currentLayout] ? keyboard.layouts[keyboard.currentLayout].longName : ""
            options: keyboard.layouts.length > 1 ? keyboard.layouts.map(layout => layout.longName) : []
            current: keyboard.currentLayout
            visible: keyboard.layouts.length > 1
            onChosen: index => keyboard.currentLayout = index
        }
        Choice { text: root.say("Bereitschaft", "Sleep"); visible: sddm.canSuspend; onClicked: sddm.suspend() }
        Choice { text: root.say("Neu starten", "Restart"); visible: sddm.canReboot; onClicked: sddm.reboot() }
        Choice { text: root.say("Ausschalten", "Shut down"); visible: sddm.canPowerOff; onClicked: sddm.powerOff() }
    }

    Component.onCompleted: (userIndex >= 0 ? password : nameField).forceActiveFocus()
}
