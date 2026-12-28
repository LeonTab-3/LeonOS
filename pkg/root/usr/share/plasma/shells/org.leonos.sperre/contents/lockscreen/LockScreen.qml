import QtQuick
import org.kde.kscreenlocker as ScreenLocker
import org.kde.plasma.private.keyboardindicator as KeyboardIndicator
import org.kde.plasma.private.sessions
import org.kde.plasma.workspace.components as Workspace

import "file:///usr/share/sddm/themes/leonos"

// Sperrbildschirm: dieselbe Anordnung und dieselben Teile wie die Anmeldung.
// authenticator und kscreenlocker_userName stellt kscreenlocker_greet bereit.
Item {
    id: root

    // Diese Namen sucht kscreenlocker_greet.
    property string notification
    property bool viewVisible: false
    property bool suspendToRamSupported: false
    property bool suspendToDiskSupported: false
    signal clearPassword()
    signal suspendToRam()
    signal suspendToDisk()

    readonly property bool german: Qt.locale().name.startsWith("de")
    readonly property real edge: Math.max(24, height * 0.035)
    // Zwischen Absenden und Antwort
    property bool busy: false
    // PAM hat gefragt und noch keine Antwort bekommen. Jede Frage bekommt genau eine.
    property bool asked: false
    // Abgeschickt, bevor die Frage da war, wird mit ihr beantwortet
    property bool waiting: false
    // Konto ohne Passwort: Ein Knopf genügt, von allein geht die Sperre nicht auf.
    property bool open: false

    function say(de, en) { return german ? de : en; }
    function focusInput() { (open ? unlock : password).forceActiveFocus(); }
    function answer() {
        asked = false;
        waiting = false;
        authenticator.respond(password.text);
    }
    function reject() {
        busy = false;
        asked = false;
        waiting = false;
        // Nennt PAM selbst einen Grund, etwa ein gesperrtes Konto, bleibt der stehen.
        notice.text = notice.text || say("Das Passwort stimmt nicht. Versuch es noch einmal.", "Wrong password. Please try again.");
        password.clear();
        pause.restart();
        focusInput();
    }

    implicitWidth: 1920
    implicitHeight: 1080

    Tokens { id: tokens }
    SessionManagement {
        id: session
        onAboutToSuspend: password.clear()
        onResumingFromSuspend: if (!root.open) authenticator.startAuthenticating()
    }
    KeyboardIndicator.KeyState { id: capsLock; key: Qt.Key_CapsLock }

    Connections {
        target: authenticator
        function onSucceeded() {
            if (authenticator.hadPrompt) {
                Qt.quit();
                return;
            }
            root.busy = false;
            root.open = true;
            root.focusInput();
        }
        function onFailed(kind) {
            // Andere Werte melden Fingerabdruck und Karte, die laufen nebenher.
            if (kind === 0)
                root.reject();
        }
        // Fingerabdruck oder Karte nicht erkannt
        function onNoninteractiveError(kind, source) { notice.text = source.errorMessage; }
        function onInfoMessageChanged() { notice.text = authenticator.infoMessage; }
        function onErrorMessageChanged() { notice.text = authenticator.errorMessage; }
        function onPromptForSecretChanged() {
            root.asked = true;
            if (root.waiting) {
                root.answer();
            } else if (root.busy) {
                // PAM fragt nach etwas Weiterem, zum Beispiel einem Einmalcode.
                root.busy = false;
                password.clear();
                root.focusInput();
            }
        }
    }
    onClearPassword: password.clear()

    // So lange nimmt PAM nach einem falschen Passwort keinen neuen Versuch an.
    Timer {
        id: pause
        interval: 3000
        onTriggered: authenticator.startAuthenticating()
    }
    // Ein später angeschlossener Bildschirm hat die Frage verpasst und antwortet deshalb auch ohne sie.
    Timer {
        interval: 2000
        running: root.waiting && !pause.running
        onTriggered: root.answer()
    }
    // Bleibt eine Antwort aus, darf niemand ausgesperrt sein.
    Timer {
        interval: 20000
        running: root.busy && !pause.running
        onTriggered: {
            root.busy = false;
            root.waiting = false;
            authenticator.startAuthenticating();
            root.focusInput();
        }
    }
    // Ein halb getipptes Passwort bleibt nicht stehen.
    Timer {
        id: forget
        interval: 30000
        onTriggered: if (!root.busy) password.clear()
    }

    // Das Hintergrundbild zeichnet kscreenlocker_greet. Auch auf einem hellen Foto bleibt die Schrift so lesbar.
    // Eigenes Bild statt des eingestellten Hintergrunds: dasselbe wie bei der Anmeldung
    Image {
        anchors.fill: parent
        source: "file:///usr/share/leonos/weich.jpg"
        fillMode: Image.PreserveAspectCrop
    }
    Rectangle { anchors.fill: parent; color: Qt.alpha(tokens.background, 0.35) }
    // Bei mehreren Bildschirmen tippt man dort, wo die Maus ist.
    HoverHandler {
        onHoveredChanged: if (hovered) {
            root.Window.window.requestActivate();
            root.focusInput();
        }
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
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.min(root.height * 0.42, footer.y - height - 12)
        width: Math.min(360, root.width - 2 * root.edge)
        spacing: 14

        Avatar {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: root.height >= 620 && kscreenlocker_userName.length > 0
            width: Math.min(120, root.height * 0.12)
            name: kscreenlocker_userName
        }

        Text {
            width: parent.width
            height: 44
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            textFormat: Text.PlainText
            color: tokens.text
            text: kscreenlocker_userName
            font { family: tokens.family; pixelSize: 20; weight: Font.DemiBold }
        }

        Password {
            id: password
            width: parent.width
            visible: !root.open
            hint: root.say("Passwort", "Password")
            action: root.say("Entsperren", "Unlock")
            busy: root.busy
            focus: true
            onTextChanged: forget.restart()
            Keys.onEscapePressed: clear()
            onAccepted: {
                if (busy)
                    return;
                root.busy = true;
                notice.text = "";
                if (root.asked) {
                    root.answer();
                    return;
                }
                root.waiting = true;
                if (!pause.running)
                    authenticator.startAuthenticating();
            }
        }
        Choice {
            id: unlock
            anchors.horizontalCenter: parent.horizontalCenter
            filled: true
            visible: root.open
            text: root.say("Entsperren", "Unlock")
            onClicked: Qt.quit()
        }

        Text {
            id: notice
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: tokens.alert
            font { family: tokens.family; pixelSize: 15 }
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: capsLock.locked
            color: tokens.muted
            text: root.say("Die Feststelltaste ist an.", "Caps Lock is on.")
            font { family: tokens.family; pixelSize: 15 }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !root.open && (authenticator.authenticatorTypes & ScreenLocker.Authenticator.Fingerprint)
            color: tokens.muted
            text: root.say("Oder leg den Finger auf den Sensor.", "Or touch the fingerprint reader.")
            font { family: tokens.family; pixelSize: 15 }
        }
    }

    Row {
        id: footer
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: root.height * 0.045 }
        spacing: 4

        Choice {
            purpose: root.say("Tastatur", "Keyboard")
            text: layouts.layoutNames.longName
            visible: layouts.hasMultipleKeyboardLayouts
            onClicked: layouts.keyboardLayout.switchToNextLayout()
            Workspace.KeyboardLayoutSwitcher {
                id: layouts
                anchors.fill: parent
                acceptedButtons: Qt.NoButton
            }
        }
        Choice { text: root.say("Konto wechseln", "Switch account"); visible: session.canSwitchUser; onClicked: session.switchUser() }
        Choice { text: root.say("Bereitschaft", "Sleep"); visible: root.suspendToRamSupported; onClicked: root.suspendToRam() }
        Choice { text: root.say("Ruhezustand", "Hibernate"); visible: root.suspendToDiskSupported; onClicked: root.suspendToDisk() }
    }

    Component.onCompleted: {
        authenticator.startAuthenticating();
        focusInput();
    }
}
