"""Öffnet Programmdateien aus der Windows-, Linux- und Mac-Welt."""

import os
import re
from pathlib import Path

from leonos.filetypes import Kind, detect

CANCELLED = 130
DEB_HELPER = "/usr/lib/leonos/leonos-install-deb"
MAX_SUGGESTIONS = 8
TRUST_ATTRIBUTE = "user.leonos.vertraut"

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


def _fingerprint(path: Path) -> bytes:
    details = path.stat()
    return f"{details.st_mtime_ns}:{details.st_size}".encode()


def _is_trusted(path: Path) -> bool:
    try:
        return os.getxattr(path, TRUST_ATTRIBUTE) == _fingerprint(path)
    except OSError:
        return False


def _remember_trust(path: Path) -> None:
    try:
        os.setxattr(path, TRUST_ATTRIBUTE, _fingerprint(path))
    except OSError:
        pass  # Etwa auf USB-Sticks mit FAT: Dann wird beim nächsten Mal erneut gefragt.


def _confirm_program(path: Path, system) -> bool:
    """Fragt einmal je Datei, danach erst wieder, wenn sie sich geändert hat."""
    if _is_trusted(path):
        return True
    question = (
        f"„{path.name}“ ist ein Programm und darf auf deine Dateien zugreifen.\n"
        "Starte es nur, wenn du der Quelle vertraust."
    )
    if not system.confirm(question):
        return False
    _remember_trust(path)
    return True


def _run_windows(system, path: Path, arguments) -> int:
    if not system.has("wine"):
        system.error("Wine fehlt. Installiere es mit: sudo apt install wine wine32:i386")
        return 1
    if not _confirm_program(path, system):
        return CANCELLED
    booster = ["gamemoderun"] if system.has("gamemoderun") else []
    # Ubuntus Wine 10 stürzt beim Start ab, wenn TMPDIR gesetzt ist.
    return system.run([*booster, "env", "-u", "TMPDIR", "wine", *arguments], cwd=path.parent)


def open_exe(path: Path, system) -> int:
    return _run_windows(system, path, ["start", "/wait", "/unix", str(path)])


def open_msi(path: Path, system) -> int:
    return _run_windows(system, path, ["msiexec", "/i", str(path)])


def _install(system, path: Path, command) -> int:
    code = system.run(command)
    if code == 0:
        system.info(f"„{path.name}“ ist installiert.")
    else:
        system.error(f"„{path.name}“ konnte nicht installiert werden (Fehler {code}).")
    return code


def open_deb(path: Path, system) -> int:
    question = (
        f"„{path.name}“ wird im ganzen System installiert und bekommt dabei volle Rechte.\n"
        "Installiere nur Pakete aus Quellen, denen du vertraust."
    )
    if not system.confirm(question):
        return CANCELLED
    return _install(system, path, ["pkexec", DEB_HELPER, str(path)])


def open_rpm(path: Path, system) -> int:
    question = (
        f"„{path.name}“ ist ein Fedora-Paket. LeonOS installiert es in einem Fedora-Container.\n"
        "Beim ersten Mal wird dafür etwa 1 GB heruntergeladen."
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
    return _install(system, path, enter)


def open_executable(path: Path, system) -> int:
    if not _confirm_program(path, system):
        return CANCELLED
    path.chmod(path.stat().st_mode | 0o100)
    return system.run([str(path)], cwd=path.parent)


def _open_flatpak(path: Path, system, flag: str) -> int:
    question = (
        f"„{path.name}“ installiert eine App aus einer Quelle, die LeonOS nicht geprüft hat.\n"
        "Installiere sie nur, wenn du der Quelle vertraust."
    )
    if not system.confirm(question):
        return CANCELLED
    return _install(system, path, ["flatpak", "install", "-y", flag, str(path)])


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


def search_flathub(name: str, system) -> dict[str, str]:
    listing = system.output(["flatpak", "search", "--columns=name,application", name])
    rows = [line.split("\t") for line in listing.splitlines() if "\t" in line]
    return {row[1].strip(): row[0].strip() for row in rows[:MAX_SUGGESTIONS]}


def open_mac(path: Path, system) -> int:
    name = mac_app_name(path, system)
    matches = search_flathub(name, system)
    if not matches:
        system.error(
            f"„{name}“ ist eine macOS-App. Solche Apps brauchen Apples Systembibliotheken "
            "und laufen deshalb nur auf einem Mac.\n\n"
            "Im App-Store von LeonOS gibt es keine passende Version. "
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
    return _install(system, path, ["flatpak", "install", "-y", "flathub", choice])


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
        system.error(f"Datei nicht gefunden: {path}")
        return 1
    absolute = path.resolve()
    handler = HANDLERS.get(kind or detect(absolute))
    if handler is None:
        system.error(f"„{path.name}“ ist keine Programmdatei, die LeonOS kennt.")
        return 1
    return handler(absolute, system)
