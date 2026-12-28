# Die fertige ISO

GitHub erlaubt höchstens 100 MB je Datei, deshalb liegt das ISO hier in Teilen.

1. Oben im Repo auf **Code → Download ZIP** und das ZIP entpacken.
2. Im entpackten Ordner `iso` zusammensetzen:
   - **Windows:** Doppelklick auf `zusammensetzen.bat`
   - **Linux und Mac:** `sh zusammensetzen.sh`
3. Die Datei `leonos-1.0-amd64.iso` mit [balenaEtcher](https://etcher.balena.io) auf einen
   USB-Stick ab 8 GB schreiben. **Der Stick wird dabei gelöscht.**

LeonOS lief bisher nur in einer virtuellen Maschine. Erst live vom Stick ausprobieren und vor dem
Installieren die eigenen Daten sichern.
