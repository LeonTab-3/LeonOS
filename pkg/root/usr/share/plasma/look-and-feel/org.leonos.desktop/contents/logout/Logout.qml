import QtQuick
import org.kde.coreaddons as KCoreAddons
import org.kde.plasma.private.sessions

import "countdown.js" as Countdown
import "file:///usr/share/sddm/themes/leonos"

// Beenden: dieselbe Kante und dieselben Teile wie Anmeldung und Sperrbildschirm.
// sdtype, maysd, canLogout, spdMethods, softwareUpdatePending und rebootTo… stellt ksmserver-logout-greeter bereit.
Item {
    id: root

    // Diese Signale sucht ksmserver-logout-greeter.
    signal logoutRequested()
    signal haltRequested()
    signal haltUpdateRequested()
    signal suspendRequested(int spdMethod)
    signal rebootRequested()
    signal rebootRequested2(int opt)
    signal rebootUpdateRequested()
    signal cancelRequested()
    signal lockScreenRequested()
    signal cancelSoftwareUpdateRequested()

    readonly property int suspendToRam: 2
    readonly property int suspendToDisk: 4

    readonly property bool german: Qt.locale().name.startsWith("de")
    readonly property real edge: Math.max(48, width * 0.08)
    readonly property bool everything: sdtype === ShutdownType.ShutdownTypeDefault
    property int remaining: 30
    // Wo die Maus beim Öffnen liegt, sagt nichts. Erst eine Bewegung wählt etwas aus.
    property bool pointerMoved: false

    // Der erste Eintrag ist vorausgewählt und läuft nach dem Countdown von selbst.
    readonly property list<var> actions: {
        const halt = everything || sdtype === ShutdownType.ShutdownTypeHalt;
        const reboot = everything || sdtype === ShutdownType.ShutdownTypeReboot;
        const leave = everything || sdtype === ShutdownType.ShutdownTypeNone;
        return [
            { shown: maysd && halt && softwareUpdatePending, text: say("Aktualisieren und ausschalten", "Update and shut down"), run: haltUpdateRequested },
            { shown: maysd && halt, text: say("Ausschalten", "Shut down"), run: haltRequested },
            { shown: maysd && reboot && softwareUpdatePending, text: say("Aktualisieren und neu starten", "Update and restart"), run: rebootUpdateRequested },
            { shown: maysd && reboot, text: say("Neu starten", "Restart"), run: rebootRequested },
            { shown: canLogout && leave, text: say("Abmelden", "Log out"), run: logoutRequested },
            { shown: everything && spdMethods.SuspendState, text: say("Bereitschaft", "Sleep"), run: () => suspendRequested(suspendToRam) },
            { shown: everything && spdMethods.HibernateState, text: say("Ruhezustand", "Hibernate"), run: () => suspendRequested(suspendToDisk) },
            { shown: true, text: say("Abbrechen", "Cancel"), run: cancelRequested }
        ].filter(action => action.shown);
    }

    function say(de, en) { return german ? de : en; }
    function select(index) {
        list.itemAt((index + actions.length) % actions.length).forceActiveFocus();
    }

    width: screenGeometry.width
    height: screenGeometry.height

    Tokens { id: tokens }
    KCoreAddons.KUser { id: account }
    SessionsModel { id: others; includeUnusedSessions: false; includeOwnSession: false }

    Timer {
        id: countdown
        interval: 1000
        repeat: true
        running: !root.everything
        onTriggered: {
            root.remaining -= 1;
            if (root.remaining <= 0) {
                stop();
                root.actions[0].run();
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: tokens.background }
            GradientStop { position: 0.45; color: Qt.alpha(tokens.background, 0.985) }
            GradientStop { position: 1; color: Qt.alpha(tokens.background, 0.8) }
        }
    }
    MouseArea { anchors.fill: parent; onClicked: root.cancelRequested() }
    HoverHandler {
        property var start: null
        onPointChanged: {
            if (root.pointerMoved || !hovered)
                return;
            const here = point.scenePosition;
            start = start ?? Qt.point(here.x, here.y);
            if (Math.abs(here.x - start.x) + Math.abs(here.y - start.y) < 4)
                return;
            root.pointerMoved = true;
            for (let index = 0; index < list.count; ++index)
                list.itemAt(index).follow();
        }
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
        y: Math.max(root.height >= 480 ? root.height * 0.08 + 64 : 16, Math.min(root.height * 0.24, root.height - height - 24))
        width: Math.min(560, root.width - 2 * root.edge)
        spacing: 18

        Text {
            x: -3
            text: root.say("Beenden", "Leave")
            color: tokens.text
            font { family: tokens.family; pixelSize: Math.min(64, root.height * 0.08); weight: Font.Light }
        }
        Text {
            width: parent.width
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: tokens.muted
            text: countdown.running
                ? (root.remaining === 1 ? root.say("%1 in 1 Sekunde", "%1 in 1 second").arg(root.actions[0].text)
                                        : root.say("%1 in %2 Sekunden", "%1 in %2 seconds").arg(root.actions[0].text).arg(root.remaining))
                : account.fullName || account.loginName
            font { family: tokens.family; pixelSize: 17; features: { "tnum": 1 } }
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        Repeater {
            model: [
                { shown: others.count > 0 && sdtype !== ShutdownType.ShutdownTypeNone, text: root.say("Es ist noch jemand angemeldet. Beim Ausschalten kann ungespeicherte Arbeit verloren gehen.", "Someone else is still logged in. Shutting down may lose their unsaved work.") },
                { shown: rebootToFirmwareSetup, text: root.say("Der nächste Start öffnet das BIOS-Menü.", "The next start opens the firmware setup.") },
                { shown: rebootToBootLoaderMenu, text: root.say("Der nächste Start zeigt das Startmenü.", "The next start shows the boot menu.") },
                { shown: rebootToBootLoaderEntry !== "", text: root.say("Der nächste Start öffnet %1.", "The next start opens %1.").arg(rebootToBootLoaderEntry) }
            ].filter(entry => entry.shown)
            Text {
                required property var modelData
                width: parent.width
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: modelData.text
                color: tokens.alert
                font { family: tokens.family; pixelSize: 15 }
            }
        }

        Column {
            x: -14
            spacing: 2
            Repeater {
                id: list
                model: root.actions
                Choice {
                    required property int index
                    required property var modelData
                    prominent: true
                    text: modelData.text
                    // Alle Flächen gleich breit, damit man nicht genau auf das Wort zielen muss
                    width: Math.min(400, root.width - 2 * root.edge)
                    onClicked: modelData.run()
                    function follow() {
                        if (hovered && root.pointerMoved) {
                            Countdown.stopAll();
                            root.Window.window.requestActivate();
                            root.select(index);
                        }
                    }
                    onHoveredChanged: follow()
                    // Der erste Eintrag bekommt den Fokus schon beim Öffnen.
                    onActiveFocusChanged: if (activeFocus && index > 0) Countdown.stopAll()
                    Keys.onPressed: event => { Countdown.stopAll(); event.accepted = false; }
                    Keys.onDownPressed: root.select(index + 1)
                    Keys.onUpPressed: root.select(index - 1)
                }
            }
        }
    }

    Component.onDestruction: Countdown.forget(root)
    Shortcut { sequence: "Escape"; onActivated: root.cancelRequested() }
    Component.onCompleted: {
        Countdown.register(root, () => countdown.stop());
        list.itemAt(0).forceActiveFocus();
    }
}
