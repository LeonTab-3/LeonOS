# Design von LeonOS

Vom Startmenü bis zum Terminal sieht alles aus wie ein Programm. Diese Regeln halten es zusammen.

## Idee

Dunkles Glas, runde Formen und Seifenblasen. Flächen schweben über einem weichen Hintergrund, Ränder
schillern wie die Haut einer Blase. Das Zeichen ist ein rundes L mit einer Blase darüber. Beim Start
und im Ladebild schwebt sie, in der Zentrale füllen sich Blasen mit den Messwerten.

## Farben

Die Farben stehen einmal in [`assets/farben.py`](../assets/farben.py). Es gibt vier Farbwelten:
Aurora, Blut, Phosphor und Mono. Anmeldung, Startmenü, Startbild und Installer tragen immer Aurora.

| Name (Aurora) | Wert | Wofür |
|---|---|---|
| `BACKGROUND` | `#05070f` | Grund |
| `RAISED` | `#111830` | Felder, Knöpfe, Hinweise |
| `TEXT` | `#eef2ff` | Text |
| `MUTED` | `#9aa6c8` | Nebensachen |
| `ACCENT` | `#5cc8ff` | Fokus und die eine wichtigste Aktion |
| `SELECTION` | `#2d6cae` | gewählte Zeilen |
| `ALERT` | `#ffb454` | nur Warnungen und Fehler |
| `RAMP` | `#5cc8ff` `#a58bff` `#ff7ab8` | schillernder Verlauf auf Rändern und Füllungen |

Text hat in jeder Farbwelt mindestens den Kontrast 4,5 : 1.

## Schrift

Manrope überall, JetBrains Mono im Terminal. Große Zahlen sind leicht, gewählte Einträge halbfett.

## Form und Bewegung

- Knöpfe und Eingabefelder sind Kapseln, Flächen haben weite runde Ecken, Symbole sind runde Glasfliesen.
- Glas ist leicht durchsichtig und hat eine helle Kante. Text steht nie auf dem unruhigen Bild allein.
- Die Leiste schwebt mittig am unteren Rand.
- Der Fokus ist immer sichtbar, Bedienelemente sind mindestens 40 Punkte hoch.
- Rückmeldungen dauern 140 ms, Wechsel 260 ms, größere Übergänge 620 ms.

Mit Secure Boot erlaubt GRUB keine eigenen Schriften. Das Startmenü zeigt dann dasselbe Bild
mit der Standardschrift von GRUB.

## Wo was liegt

| Oberfläche | Ordner oder Datei |
|---|---|
| Startmenü | `pkg/root/boot/grub/themes/leonos` |
| Startbild | `pkg/root/usr/share/plymouth/themes/leonos` |
| Anmeldung | `pkg/root/usr/share/sddm/themes/leonos` |
| Sperrbildschirm | `pkg/root/usr/share/plasma/shells/org.leonos.sperre`, nutzt Uhr, Feld und Farben der Anmeldung |
| Beenden und Ladebild | `pkg/root/usr/share/plasma/look-and-feel/org.leonos.desktop/contents` |
| Fensterrahmen, runde Ecken in QML-Programmen | `rahmen/` |
| Programmstil (Kvantum) | `assets/programme.py` |
| Leiste und Startmenü von Plasma | `assets/leiste.py` |
| Symbole | `assets/symbole.py` |
| Zentrale | `zentrale/src` |
| Installer | `pkg-live/root/etc/calamares/branding/leonos` |

Die erzeugten Dateien entstehen beim Paketbau in `scripts/20-package.sh`. `tests/test_design.py`
schlägt an, sobald eine Oberfläche eine fremde Farbe benutzt.

## Bedienbar für alle

- **Tastatur:** Jede Schaltfläche ist erreichbar und zeigt einen Rahmen.
  Listen folgen den Pfeiltasten. `Strg+Alt+0` führt aus dem Terminal in die Startspalte.
- **Vorleser:** Messwerte, laufende Terminals, die gewählte Farbe und die Schritte des Installers haben Text.
- **Kleine Bildschirme:** Ab 960 × 540 Punkten passt alles. Unter 1200 Punkten Breite weichen die Messwerte
  den Terminals, die Startspalte lässt sich dann rollen.
- **Bewegung:** Sie steht still, wenn das System reduzierte Bewegung verlangt. Die Seiten im Installer haben eine Pause.
- **Kontrast:** Text mindestens 4,5 zu 1, Ränder von Eingabefeldern mindestens 3 zu 1.
