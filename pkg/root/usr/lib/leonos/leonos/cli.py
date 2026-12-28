"""Kommandozeile „leon“."""

import argparse
import sys
from pathlib import Path

from leonos.commands import BOX_IMAGES, CANCELLED, boost, box, drivers, games, status, update
from leonos.opener import open_file
from leonos.system import CannotStart, System

SIMPLE_COMMANDS = {
    "update": (update, "System und Apps aktualisieren, vorher Sicherungspunkt anlegen"),
    "games": (games, "Steam, Heroic, Lutris oder Bottles installieren"),
    "boost": (boost, "Höchstleistung an- oder ausschalten"),
    "drivers": (drivers, "Passende Grafiktreiber installieren (z. B. NVIDIA)"),
    "status": (status, "Zeigt, was auf diesem System bereitsteht"),
}


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="leon", description="Werkzeugkasten von LeonOS")
    parser.add_argument("--gui", action="store_true", help="Fenster statt Terminal-Text nutzen")
    commands = parser.add_subparsers(dest="command", metavar="BEFEHL")

    opening = commands.add_parser("open", help="Programmdatei öffnen: .exe .msi .deb .rpm .AppImage .dmg …")
    opening.add_argument("files", nargs="+", type=Path, metavar="DATEI")

    boxes = commands.add_parser("box", help="Andere Linux-Distribution in einem Container nutzen")
    boxes.add_argument("name", choices=sorted(BOX_IMAGES))

    for name, (_function, help_text) in SIMPLE_COMMANDS.items():
        commands.add_parser(name, help=help_text)
    return parser


def _reporting(action, system) -> int:
    """Macht aus Problemen eine Meldung. Hinter einem Klick sieht niemand einen Traceback."""
    try:
        return action()
    except CannotStart as problem:
        system.error(str(problem))
    except OSError as problem:
        place = f" ({problem.filename})" if problem.filename else ""
        system.error(f"Das hat nicht geklappt: {problem.strerror}{place}")
    return 1


def dispatch(arguments, system) -> int:
    if arguments.command == "open":
        codes = [_reporting(lambda path=path: open_file(path, system), system) for path in arguments.files]
        return next((code for code in codes if code != 0), 0)
    if arguments.command == "box":
        return box(arguments.name, system)
    function, _help_text = SIMPLE_COMMANDS[arguments.command]
    return function(system)


def main(argv=None) -> int:
    parser = build_parser()
    arguments = parser.parse_args(argv)
    if arguments.command is None:
        parser.print_help()
        return 0
    system = System(graphical=arguments.gui)
    try:
        return _reporting(lambda: dispatch(arguments, system), system)
    except (KeyboardInterrupt, EOFError):
        return CANCELLED


if __name__ == "__main__":
    sys.exit(main())
