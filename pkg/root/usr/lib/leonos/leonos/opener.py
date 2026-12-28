"""Öffnet Programmdateien aus der Windows-, Linux- und Mac-Welt."""

import hashlib
import os
import re
import time
from pathlib import Path

from leonos.filetypes import Kind, detect
from leonos.install import install

CANCELLED = 130
DEB_HELPER = "/usr/lib/leonos/leonos-install-deb"
MAX_SUGGESTIONS = 8
# Endet ein Programm so schnell mit einem Fehler, hat es niemand benutzt.
QUICK_EXIT_SECONDS = 20
# Ab hier dauert das Lesen spürbar lang.
LARGE_FILE_BYTES = 500_000_000
FLATHUB = "/usr/share/flatpak/remotes.d/flathub.flatpakrepo"

FEDORA_BOX = "leon-fedora"
FEDORA_IMAGE = "registry.fedoraproject.org/fedora-toolbox:latest"
RPM_SCRIPT = """
set -e
sudo dnf install -y "$1"
name=$(rpm -qp --queryformat '%{NAME}' "$1")
rpm -ql "$name" | grep '^/usr/share/applications/.*[.]desktop$' | while read -r app; do
  distrobox-export --app "$app"
done
"""


def _shown(name: str) -> str:
    """Dateiname für Dialoge: ohne HTML und ohne Zeichen, die Text umdrehen, umbrechen oder verstecken."""
    visible = "".join(char if char.isprintable() else "\ufffd" for char in name)
    return visible.replace("<", "‹").replace("\\", "⧵")


def _trust_file() -> Path:
    state = os.environ.get("XDG_STATE_HOME") or Path.home() / ".local/state"
    return Path(state) / "leonos/vertraut"


def _fingerprint(path: Path) -> str:
    with path.open("rb") as content:
        return hashlib.file_digest(content, "sha256").hexdigest()


def _is_trusted(fingerprint: str) -> bool:
    try:
        return fingerprint in _trust_file().read_text(encoding="ascii").split()
    except (OSError, UnicodeDecodeError):
        return False


def _remember_trust(fingerprint: str) -> None:
    memory = _trust_file()
    try:
        memory.parent.mkdir(parents=True, exist_ok=True)
        with memory.open("a", encoding="ascii") as lines:
            lines.write(f"{fingerprint}\n")
    except OSError:
        pass  # Etwa bei voller Platte: Dann wird beim nächsten Mal erneut gefragt.


def _confirm_program(path: Path, system) -> bool:
    """Fragt einmal je Inhalt. Eine veränderte Datei fragt also erneut."""
    if path.stat().st_size > LARGE_FILE_BYTES:
        system.info(f"„{_shown(path.name)}“ wird geprüft. Das dauert bei großen Dateien etwas.")
    fingerprint = _fingerprint(path)
    if _is_trusted(fingerprint):
        return True
    question = (
        f"„{_shown(path.name)}“ ist ein Programm und darf auf deine Dateien zugreifen.\n"
        "Starte es nur, wenn du der Quelle vertraust."
    )
    if not system.confirm(question):
        return False
    _remember_trust(fingerprint)
    return True


def _start(system, path: Path, command) -> int:
    """Startet ein Programm und meldet, wenn es gleich wieder abbricht."""
    begin = time.monotonic()
    code = system.run(command, cwd=path.parent)
    if code != 0 and time.monotonic() - begin < QUICK_EXIT_SECONDS:
        system.error(f"„{_shown(path.name)}“ hat sich gleich wieder beendet (Fehler {code}).")
    return code


def _run_windows(system, path: Path, arguments) -> int:
    if not system.has("wine"):
        system.error("Wine fehlt. Installiere es mit: sudo apt install wine wine32:i386")
        return 1
    if not _confirm_program(path, system):
        return CANCELLED
    booster = ["gamemoderun"] if system.has("gamemoderun") else []
    # Ubuntus Wine 10 stürzt beim Start ab, wenn TMPDIR gesetzt ist.
    return _start(system, path, [*booster, "env", "-u", "TMPDIR", "wine", *arguments])


def open_exe(path: Path, system) -> int:
    return _run_windows(system, path, ["start", "/wait", "/unix", str(path)])


def open_msi(path: Path, system) -> int:
    return _run_windows(system, path, ["msiexec", "/i", str(path)])


def open_deb(path: Path, system) -> int:
    question = (
        f"„{_shown(path.name)}“ wird im ganzen System installiert und bekommt dabei volle Rechte.\n"
        "Installiere nur Pakete aus Quellen, denen du vertraust."
    )
    if not system.confirm(question):
        return CANCELLED
    return install(system, _shown(path.name), ["pkexec", DEB_HELPER, str(path)])


def open_rpm(path: Path, system) -> int:
    question = (
        f"„{_shown(path.name)}“ ist ein Fedora-Paket. LeonOS installiert es in einem Fedora-Container.\n"
        "Beim ersten Mal wird dafür etwa 1 GB heruntergeladen.\n"
        "Auch von dort kommt es an deine Dateien heran. Installiere es nur, wenn du der Quelle vertraust."
    )
    if not system.confirm(question):
        return CANCELLED
    system.info("Fedora-Container wird vorbereitet. Das kann einige Minuten dauern.")
    create = ["distrobox", "create", "--yes", "--name", FEDORA_BOX, "--image", FEDORA_IMAGE]
    code = system.run(create)
    if code != 0:
        system.error("Der Fedora-Container konnte nicht erstellt werden. Bist du online?")
        return code
    enter = ["distrobox", "enter", FEDORA_BOX, "--", "sh", "-c", RPM_SCRIPT, "sh", str(path)]
    return install(system, _shown(path.name), enter)


def open_executable(path: Path, system) -> int:
    if not _confirm_program(path, system):
        return CANCELLED
    if not os.access(path, os.X_OK):
        try:
            path.chmod(path.stat().st_mode | 0o100)
        except OSError:
            system.error(
                f"„{_shown(path.name)}“ lässt sich von diesem Ort nicht starten. "
                "Kopiere die Datei in deinen Benutzerordner und öffne sie dort."
            )
            return 1
    return _start(system, path, [str(path)])


def _open_flatpak(path: Path, system, flag: str) -> int:
    question = (
        f"„{_shown(path.name)}“ installiert eine App aus einer Quelle, die LeonOS nicht geprüft hat.\n"
        "Installiere sie nur, wenn du der Quelle vertraust."
    )
    if not system.confirm(question):
        return CANCELLED
    # Nur für dieses Konto. Laufzeiten kommen aus Flathub, das dort noch fehlen kann.
    system.run(["flatpak", "remote-add", "--user", "--if-not-exists", "flathub", FLATHUB])
    return install(system, _shown(path.name), ["flatpak", "install", "--user", "-y", flag, str(path)])


def open_flatpakref(path: Path, system) -> int:
    return _open_flatpak(path, system, "--from")


def open_flatpak_bundle(path: Path, system) -> int:
    return _open_flatpak(path, system, "--bundle")


def mac_app_name(path: Path, system) -> str:
    """Name der App im Abbild, ersatzweise der bereinigte Dateiname."""
    listing = system.output(["7z", "l", "-slt", str(path)])
    match = re.search(r"([^/\n=]+)\.app(?:/|$)", listing, re.MULTILINE)
    if match:
        return match.group(1).strip()
    return re.split(r"[-_ ]v?\d|[-_ ](?:mac|osx|darwin|arm64|x64|universal)", path.stem, flags=re.IGNORECASE)[0]


def search_flathub(name: str, system) -> dict[str, str] | None:
    """Treffer als Kennung und Name. None, wenn die Suche selbst gescheitert ist."""
    listing = system.output(["flatpak", "search", "--columns=name,application", name])
    if not listing:
        return None  # Ohne Treffer schreibt flatpak einen Satz, leer bleibt es nur bei Fehlern.
    rows = [line.split("\t") for line in listing.splitlines() if "\t" in line]
    return {row[1].strip(): row[0].strip() for row in rows[:MAX_SUGGESTIONS]}


def open_mac(path: Path, system) -> int:
    name = _shown(mac_app_name(path, system))
    matches = search_flathub(name, system)
    if not matches:
        found = (
            "Die Suche im App-Store ist gescheitert. Bist du online?"
            if matches is None
            else "Im App-Store von LeonOS gibt es keine passende Version."
        )
        system.error(
            f"„{name}“ ist eine macOS-App. Solche Apps brauchen Apples Systembibliotheken "
            f"und laufen deshalb nur auf einem Mac.\n\n{found} "
            "Schau beim Hersteller nach einer Windows- oder Linux-Version, beide laufen hier."
        )
        return 1
    choice = system.choose(
        f"„{name}“ ist für macOS gebaut und läuft nur auf einem Mac. "
        "Diese Linux-Versionen passen dazu. Welche soll installiert werden?",
        matches,
    )
    if choice is None:
        return CANCELLED
    return install(system, _shown(path.name), ["flatpak", "install", "--system", "-y", "flathub", choice])


def open_script(path: Path, system) -> int:
    """Skripte werden angezeigt und nie ungefragt ausgeführt."""
    return system.run(["kate", str(path)])


HANDLERS = {
    Kind.WINDOWS_EXE: open_exe,
    Kind.WINDOWS_MSI: open_msi,
    Kind.DEB: open_deb,
    Kind.RPM: open_rpm,
    Kind.APPIMAGE: open_executable,
    Kind.LINUX_BINARY: open_executable,
    Kind.FLATPAKREF: open_flatpakref,
    Kind.FLATPAK_BUNDLE: open_flatpak_bundle,
    Kind.MAC_DMG: open_mac,
    Kind.MAC_PKG: open_mac,
    Kind.SCRIPT: open_script,
}


def open_file(path: Path, system, kind: Kind | None = None) -> int:
    if not path.is_file():
        system.error(f"Datei nicht gefunden: {_shown(str(path))}")
        return 1
    absolute = path.resolve()
    handler = HANDLERS.get(kind or detect(absolute))
    if handler is None:
        system.error(f"„{_shown(path.name)}“ ist keine Programmdatei, die LeonOS kennt.")
        return 1
    return handler(absolute, system)
