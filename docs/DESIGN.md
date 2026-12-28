# Design von LeonOS

Vom Startmenü bis zum Terminal sieht alles aus wie ein Programm. Diese Regeln halten es zusammen.

## Idee

Alles besteht aus kleinen Quadraten im selben Raster: das Zeichen, der Hintergrund, die Messwerte,
die Pfeile und die Punkte im Passwortfeld. Der helle Block im Zeichen ist ein Cursor. Er blinkt beim
Start, im Ladebild und in jedem Eingabefeld.

## Farben

Die Farben stehen einmal in [`assets/farben.py`](../assets/farben.py).

| Name | Wert | Wofür |
|---|---|---|
| `BACKGROUND` | `#07090c` | Grund aller Flächen |
| `RAISED` | `#0f151a` | Felder, Knöpfe, gewählte Zeilen |
| `LINE` | `#232629` | Haarlinien |
| `TEXT` | `#e6eef2` | Text |
| `MUTED` | `#82929c` | Nebensachen |
| `ACCENT` | `#8fe3ff` | Fokus, Auswahl und die eine wichtigste Aktion |
| `ALERT` | `#ff6b3d` | nur Warnungen und Fehler |

Text hat überall mindestens den Kontrast 4,5 : 1.

## Schrift

IBM Plex Sans für die Oberfläche, JetBrains Mono nur im Terminal. Große Zahlen und Überschriften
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
