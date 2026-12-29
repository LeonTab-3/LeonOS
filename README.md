<p align="center"><img src="assets/logo.svg" width="96" alt="Logo von LeonOS: ein L mit Seifenblase"></p>

# LeonOS

Ein Betriebssystem für PCs mit einer Kommandozentrale statt eines gewöhnlichen Schreibtischs,
in rundem Glas mit Seifenblasen.
Windows- und Linux-Programme starten per Doppelklick, Claude Code ist eingebaut.

![Die Kommandozentrale von LeonOS](docs/bilder/zentrale.png)

**[Installieren](docs/INSTALLIEREN.md)** · **[Herunterladen](docs/HERUNTERLADEN.md)** · **[Selbst bauen](docs/BAUEN.md)**

## Die Zentrale

Die Zentrale liegt hinter allen Fenstern. Normale Programme öffnen sich darüber.

- **Fünf Terminals:** Linux (bash), Windows CMD, PowerShell, zsh wie auf dem Mac und Claude Code. Umschalten mit `Strg+Alt+1` bis `5`.
- **Messwerte live:** Prozessor je Kern, Speicher als Blasen, die sich füllen, Netz und Prozesse. Mit der Maus darüber erscheint der genaue Wert.
- **Dateien hineinziehen:** LeonOS erkennt am Inhalt, was es ist, und startet oder installiert es.
- **Vier Farbwelten:** Aurora, Blut, Phosphor und Mono, umschaltbar oben rechts. Fenster und Leiste behalten dabei die Farben von Aurora.
- **Ganz ohne Maus:** `Strg+Alt+0` springt in die Startspalte, Pfeiltasten wählen, `Esc` führt zurück ins Terminal.

## Alles aus einem Guss

Fenster, Programme, Symbole, Leiste, Startmenü, Anmeldung, Sperre und Installation tragen dasselbe Design.

![Dateiverwaltung im Fensterrahmen von LeonOS](docs/bilder/fenster.png)

![Sperrbildschirm](docs/bilder/sperre.png)

## Was läuft

| Datei | Was passiert |
|---|---|
| `.exe`, `.msi` | Startet über Wine, 32 und 64 Bit |
| `.deb` | Wird nach Rückfrage installiert |
| `.rpm` | Wird in einem Fedora-Container installiert und erscheint im Startmenü |
| `.AppImage`, Linux-Programme | Startet nach Rückfrage |
| `.flatpakref`, `.flatpak` | Wird installiert |
| `.dmg`, `.pkg` | LeonOS liest den Namen der App und bietet die passende Linux-Version an |

### Grenzen

- **Mac-Apps laufen nicht direkt.** Sie brauchen Apples Systembibliotheken, die es nur auf Macs gibt.
- **Nicht jedes Windows-Programm läuft.** Probleme machen vor allem Spiele mit Kernel-Anticheat, manche Adobe-Programme und Treiber.
- **Claude Code braucht Internet und ein eigenes Konto.**

## Der Befehl `leon`

```sh
leon open setup.exe    # Datei starten oder installieren
leon update            # Sicherungspunkt anlegen, dann alles aktualisieren
leon games             # Steam, Heroic, Lutris oder Bottles holen
leon box blackarch     # BlackArch, Kali, Arch, Fedora, Debian oder Ubuntu im Container
leon boost             # Höchstleistung an oder aus
leon drivers           # Grafiktreiber installieren
leon status            # Was dieses System kann
```

## Unter der Haube

| Bereich | Technik |
|---|---|
| Basis | Ubuntu 26.04 LTS, Kernel 7.0 |
| Oberfläche | Eigene Zentrale (C++, Qt 6) auf KDE Plasma 6 mit Wayland |
| Tempo | Komprimierter Swap im RAM, `preempt=full`, BBR, passender I/O-Scheduler je Laufwerk, `ntsync` und GameMode für Spiele |
| Sicherheit | Secure Boot, Firewall an, automatische Sicherheitsupdates, Verschlüsselung (LUKS2) im Installer |
| Rettung | Btrfs mit Sicherungspunkten über Timeshift |

## Rechtliches

LeonOS baut auf Ubuntu, KDE, Wine und vielen weiteren freien Projekten auf, deren Lizenzen weiter gelten.
Es ist kein offizielles Produkt von Canonical, Microsoft, Apple oder Anthropic.

## Autor

Von LeonTabasco ([@LeonTab-3](https://github.com/LeonTab-3))
