# Design von LeonOS

Vom Startmenü bis zum Terminal sieht alles aus wie ein Programm. Diese Regeln halten es zusammen.

## Idee

Schwarz, Blutrot und Terminalschrift, angelehnt an Systeme wie BlackArch, aber mit eigenem Motiv:
ein Wurfstern, dessen Klingen in Ringen nach außen laufen. Er steht im Hintergrund und schlägt als
Puls in der Zentrale, unter Last schneller.

Alles besteht aus kleinen Quadraten im selben Raster: das Zeichen, der Hintergrund, die Messwerte,
die Pfeile und die Punkte im Passwortfeld. Der rote Block im Zeichen ist ein Cursor. Er blinkt beim
Start, im Ladebild und in jedem Eingabefeld.

## Farben

Die Farben stehen einmal in [`assets/farben.py`](../assets/farben.py).

| Name | Wert | Wofür |
|---|---|---|
| `BACKGROUND` | `#000000` | Grund aller Flächen |
| `RAISED` | `#120b0c` | Felder, Knöpfe, gewählte Zeilen |
| `LINE` | `#2a1f21` | Haarlinien |
| `TEXT` | `#ece7e7` | Text |
| `MUTED` | `#9a8f90` | Nebensachen |
| `ACCENT` | `#ff2e3e` | Fokus, Auswahl und die eine wichtigste Aktion |
| `ALERT` | `#ffb020` | nur Warnungen und Fehler, bernsteinfarben, damit sie sich vom Rot abheben |

Text hat überall mindestens den Kontrast 4,5 : 1.

## Schrift

IBM Plex Mono für alles, was zu LeonOS selbst gehört, JetBrains Mono im Terminal. In Programmen und
in den Formularen des Installers steht IBM Plex Sans, weil sich längere Texte damit besser lesen. Große Zahlen und Überschriften
sind leicht, nur gewählte Einträge sind halbfett.

## Form und Bewegung

- Ecken sind eckig, Flächen trennt eine Haarlinie. Es gibt keine Schatten und keine Karten in Karten.
- Tiefe entsteht nur durch die nächsthellere Fläche.
- Der Fokus ist immer sichtbar, Bedienelemente sind mindestens 40 Punkte hoch.
- Kleine Rückmeldungen dauern 120 ms, Wechsel 180 ms, der Start 520 ms.

## Wo was liegt

| Oberfläche | Ordner |
|---|---|
| Startmenü | `pkg/root/boot/grub/themes/leonos` |
| Startbild | `pkg/root/usr/share/plymouth/themes/leonos` |
| Anmeldung | `pkg/root/usr/share/sddm/themes/leonos` |
| Sperrbildschirm | `pkg/root/usr/share/plasma/shells/org.leonos.sperre`, nutzt Uhr, Feld und Farben der Anmeldung |
| Beenden | `pkg/root/usr/share/plasma/look-and-feel/org.leonos.desktop/contents/logout`, nutzt Knöpfe und Farben der Anmeldung |
| Ladebild und Leiste | `pkg/root/usr/share/plasma/look-and-feel/org.leonos.desktop` |
| Zentrale | `zentrale/src/theme.cpp` |
| Installer | `pkg-live/root/etc/calamares/branding/leonos` |

`tests/test_design.py` schlägt an, sobald eine Oberfläche eine fremde Farbe oder Schrift benutzt.

## Bedienbar für alle

- **Tastatur:** Jede Schaltfläche ist erreichbar und zeigt einen Rahmen, auf hellen Flächen einen dunklen.
  Listen folgen den Pfeiltasten. `Strg+Alt+0` führt aus dem Terminal in die Startspalte.
- **Vorleser:** Messwerte, laufende Terminals, die gewählte Farbe und die Schritte des Installers haben Text.
- **Kleine Bildschirme:** Ab 960 × 540 Punkten passt alles. Unter 1200 Punkten Breite weichen die Messwerte
  den Terminals, die Startspalte lässt sich dann rollen.
- **Bewegung:** Sie steht still, wenn das System reduzierte Bewegung verlangt. Die Seiten im Installer haben eine Pause.
- **Kontrast:** Text mindestens 4,5 zu 1, Ränder von Eingabefeldern mindestens 3 zu 1.
