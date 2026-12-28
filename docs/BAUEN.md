# LeonOS selbst bauen

## Auf GitHub

Unter **Actions → ISO bauen → Run workflow**. Das fertige ISO liegt danach unter **Releases**.
Bei privaten Repos zählt die Laufzeit gegen das monatliche Freikontingent.

## Auf einem Ubuntu-Rechner

Gebraucht werden Ubuntu ab 24.04, Root-Rechte und 40 GB Platz.

```sh
sudo apt install mmdebstrap squashfs-tools xorriso ubuntu-keyring grub-common mtools dosfstools librsvg2-bin imagemagick
sudo ./build.sh all
```

| Schritt | Was passiert |
|---|---|
| `zentrale` | Übersetzt und testet die Kommandozentrale |
| `package` | Baut die Pakete `leonos-desktop` und `leonos-live` |
| `rootfs` | Lädt Ubuntu und alle Programme aus `config/packages` |
| `image` | Richtet LeonOS ein und packt das System |
| `iso` | Schreibt das startfähige ISO nach `out/` |

`BUILD_DIR` und `OUT_DIR` legen andere Ordner fest. `SQUASH_LEVEL=3` packt schneller, das ISO wird dafür größer.

## Aufbau

```
config/         Kenndaten, Paketlisten, Signaturschlüssel, Startmenü
zentrale/       Kommandozentrale (C++ und Qt 6)
pkg/            Paket leonos-desktop: Befehl „leon“, Design, Systemeinstellungen
pkg-live/       Paket leonos-live: Installer, nur auf dem Stick
scripts/        Die einzelnen Bauschritte
tests/          Tests für Werkzeuge und Konfiguration, Starttest in QEMU
```

## Testen

```sh
pip install pytest pytest-cov ruff
python3 -m pytest --cov
tests/boot.py out/leonos-1.0-amd64.iso     # startet das ISO in QEMU
```
