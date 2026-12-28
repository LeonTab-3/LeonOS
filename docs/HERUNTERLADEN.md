# ISO holen und zusammensetzen

Fertige ISOs stehen unter **Releases**. Gebaut werden sie mit dem Ablauf **ISO bauen** unter
**Actions** („Run workflow"). Steht dort noch kein Release, hat dieser Ablauf noch nicht
erfolgreich gebaut. Dann baust du das ISO [selbst](BAUEN.md), und das Zusammensetzen entfällt.

GitHub erlaubt höchstens 2 GB pro Datei, deshalb ist das ISO aufgeteilt.
Lade alle Dateien `leonos-amd64.iso.teil…` in denselben Ordner.

**Windows** (Eingabeaufforderung im Download-Ordner, je nach Anzahl der Teile):

```bat
copy /b leonos-amd64.iso.teil0+leonos-amd64.iso.teil1+leonos-amd64.iso.teil2 leonos-1.0-amd64.iso
```

**Linux und Mac:**

```sh
cat leonos-amd64.iso.teil* > leonos-1.0-amd64.iso
sha256sum -c leonos-1.0-amd64.iso.sha256   # auf dem Mac: shasum -a 256 -c
```

Danach mit [balenaEtcher](https://etcher.balena.io) oder [Ventoy](https://www.ventoy.net)
auf einen USB-Stick ab 8 GB schreiben. Der Stick wird dabei gelöscht.
