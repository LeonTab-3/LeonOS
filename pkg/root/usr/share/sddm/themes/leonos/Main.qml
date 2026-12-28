import QtQuick

// Anmeldung: oben die Uhr, in der Mitte Konto und Passwort, unten die Nebensachen.
Item {
    id: root

    width: 1920
    height: 1080

    readonly property bool german: Qt.locale().name.startsWith("de")
    readonly property real edge: Math.max(24, height * 0.035)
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
        sourceSize.width: root.width
        asynchronous: true
        opacity: status === Image.Ready ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: tokens.slow; easing.type: Easing.OutCubic } }
    }

    Mark {
        visible: root.height >= 480
        x: root.edge
        y: root.edge
        width: 40
    }

    Clock {
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.min(root.height * 0.11, form.y - height - 16)
        room: root.height
        german: root.german
    }

    Column {
        id: form
        readonly property string title: users.objectAt(root.userIndex)?.title ?? ""
        anchors.horizontalCenter: parent.horizontalCenter
        // Auf niedrigen Bildschirmen rückt das Formular hoch, bevor es auf die untere Zeile stößt.
        y: Math.min(root.height * 0.42, footer.y - height - 12)
        width: Math.min(360, root.width - 2 * root.edge)
        spacing: 14

        Avatar {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.height >= 620 && form.title.length > 0
            width: Math.min(120, root.height * 0.12)
            name: form.title
        }

        Choice {
            anchors.horizontalCenter: parent.horizontalCenter
            prominent: true
            purpose: root.say("Konto", "Account")
            visible: root.userIndex >= 0
            text: form.title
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

        Password {
            id: password
            width: parent.width
            hint: root.say("Passwort", "Password")
            action: root.say("Anmelden", "Log in")
            busy: root.busy
            focus: root.userIndex >= 0
            onAccepted: root.login()
        }

        Text {
            id: notice
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            color: tokens.alert
            font { family: tokens.family; pixelSize: 15 }
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: keyboard.capsLock
            color: tokens.muted
            text: root.say("Die Feststelltaste ist an.", "Caps Lock is on.")
            font { family: tokens.family; pixelSize: 15 }
        }
    }

    Row {
        id: footer
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: root.height * 0.045 }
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

    Component.onCompleted: {
        // Vor der ersten Anmeldung merkt sich SDDM noch niemanden. Dann ist das erste Konto vorgewählt.
        if (userIndex < 0 && users.count > 0)
            user = users.objectAt(0).name;
        (userIndex >= 0 ? password : nameField).forceActiveFocus();
    }
}
