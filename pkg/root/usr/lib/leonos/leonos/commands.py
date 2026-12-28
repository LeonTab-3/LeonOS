"""Die Befehle hinter „leon“, jeweils eine Funktion."""

import platform

from leonos.install import install

CANCELLED = 130

GAME_APPS = {
    "com.valvesoftware.Steam": "Steam (mit Proton für Windows-Spiele)",
    "com.heroicgameslauncher.hgl": "Heroic (Epic, GOG, Amazon)",
    "net.lutris.Lutris": "Lutris (Battle.net, EA und mehr)",
    "com.usebottles.bottles": "Bottles (Windows-Programme getrennt verwalten)",
    "net.davidotek.pupgui2": "ProtonUp-Qt (neue Proton-Versionen)",
}

BOX_IMAGES = {
    "ubuntu": "docker.io/library/ubuntu:26.04",
    "debian": "docker.io/library/debian:stable",
    "fedora": "registry.fedoraproject.org/fedora-toolbox:latest",
    "arch": "docker.io/library/archlinux:latest",
    "kali": "docker.io/kalilinux/kali-rolling:latest",
    "blackarch": "docker.io/blackarchlinux/blackarch:latest",
}


def _create_snapshot(system) -> bool:
    """Sichert den Systemstand. Wahr, wenn das Update weiterlaufen darf."""
    if system.output(["findmnt", "-no", "FSTYPE", "/"]).strip() != "btrfs":
        return True
    command = ["sudo", "timeshift", "--btrfs", "--create", "--scripted", "--comments", "Vor Update"]
    if system.run(command) == 0:
        return True
    return system.confirm("Der Sicherungspunkt konnte nicht erstellt werden.")


def update(system) -> int:
    if not _create_snapshot(system):
        return CANCELLED
    steps = (
        ["sudo", "apt-get", "update"],
        ["sudo", "apt-get", "full-upgrade", "-y"],
        ["flatpak", "update", "-y"],
    )
    for step in steps:
        code = system.run(step)
        if code != 0:
            system.error(f"Update abgebrochen bei: {' '.join(step)} (Fehler {code})")
            return code
    system.info("Alles ist auf dem neuesten Stand.")
    return 0


def games(system) -> int:
    choice = system.choose("Was möchtest du installieren?", GAME_APPS)
    if choice is None:
        return CANCELLED
    name = GAME_APPS[choice].split(" (")[0]
    system.info(f"{name} wird installiert. Das kann einige Minuten dauern.")
    return install(system, name, ["flatpak", "install", "--system", "-y", "flathub", choice])


def boost(system) -> int:
    current = system.output(["powerprofilesctl", "get"]).strip()
    target = "balanced" if current == "performance" else "performance"
    code = system.run(["powerprofilesctl", "set", target])
    if code != 0:
        system.error("Dieser Rechner bietet kein umschaltbares Leistungsprofil an.")
        return code
    system.info("Boost ist an." if target == "performance" else "Boost ist aus.")
    return 0


def box(name: str, system) -> int:
    container = f"leon-{name}"
    create = ["distrobox", "create", "--yes", "--name", container, "--image", BOX_IMAGES[name]]
    code = system.run(create)
    if code != 0:
        system.error(f"Der Container „{container}“ konnte nicht erstellt werden.")
        return code
    return system.run(["distrobox", "enter", container])


def drivers(system) -> int:
    return system.run(["sudo", "ubuntu-drivers", "install"])


def status(system) -> int:
    checks = (
        ("Windows-Apps", ["wine", "--version"]),
        ("Flatpak", ["flatpak", "--version"]),
        ("Container", ["podman", "--version"]),
        ("Claude Code", ["claude", "--version"]),
        ("Leistungsprofil", ["powerprofilesctl", "get"]),
        ("Dateisystem", ["findmnt", "-no", "FSTYPE", "/"]),
        ("Swap im RAM", ["zramctl", "--noheadings", "--output", "NAME,ALGORITHM,DISKSIZE"]),
    )
    results = [(label, system.output(command).strip()) for label, command in checks]
    lines = [f"{'Kernel':<16} {platform.release()}"]
    lines += [f"{label:<16} {result or 'nicht verfügbar'}" for label, result in results]
    system.info("\n".join(lines))
    return 0
