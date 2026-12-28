# LeonOS installieren

**Vorher: Sichere deine Daten.** Beim Installieren kann eine ganze Festplatte gelöscht werden.

## Voraussetzungen

| | Mindestens | Empfohlen |
|---|---|---|
| Prozessor | 64 Bit (Intel oder AMD) | 4 Kerne |
| Arbeitsspeicher | 4 GB | 16 GB |
| Speicherplatz | 25 GB | 100 GB, SSD |

## Schritte

1. USB-Stick schreiben, siehe [HERUNTERLADEN.md](HERUNTERLADEN.md).
2. PC vom Stick starten. Das Startmenü öffnet je nach Hersteller F12, F11, F8 oder Esc.
3. „LeonOS starten oder installieren“ wählen. LeonOS läuft jetzt vom Stick, auf dem PC ist noch nichts verändert.
4. Alles ausprobieren: WLAN, Ton, Grafik.
5. „LeonOS installieren“ links in der Zentrale anklicken und den Fragen folgen.
   - **Neben Windows:** „Parallel dazu installieren“. Vorher in Windows den Schnellstart und BitLocker ausschalten.
   - **Nur LeonOS:** „Festplatte löschen“.
   - **Laptop:** Verschlüsselung einschalten.

## Nach dem ersten Start

- NVIDIA-Grafik: `leon drivers`, dann neu starten.
- Updates: `leon update`
- Claude Code: Reiter „Claude Code“ öffnen (`Strg+Alt+5`) und mit deinem Konto anmelden.

## Wenn etwas nicht klappt

| Problem | Lösung |
|---|---|
| Schwarzer Bildschirm | Im Startmenü „mit einfacher Grafik“ wählen |
| Nach einem Update kaputt | Im Startmenü einen älteren Kernel wählen, dann mit Timeshift zurücksetzen |
| KDE Connect findet das Handy nicht | Die Firewall blockiert eingehende Verbindungen: Ports 1714 bis 1764 freigeben |
