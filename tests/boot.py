#!/usr/bin/env python3
"""Startet ein LeonOS-ISO in QEMU und legt regelmäßig Bildschirmfotos ab.

Aufruf: tests/boot.py ISO [--bios] [--minuten 10] [--ordner out/test]
"""

import argparse
import time
from pathlib import Path

from vm import Machine

INTERVAL = 30


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("--bios", action="store_true", help="klassisches BIOS statt UEFI mit Secure Boot")
    parser.add_argument("--minuten", type=float, default=10)
    parser.add_argument("--ordner", type=Path, default=Path("out/test"))
    options = parser.parse_args()

    machine = Machine(options.ordner, iso=options.iso, uefi=not options.bios)
    try:
        end = time.monotonic() + options.minuten * 60
        while time.monotonic() < end and machine.process.poll() is None:
            time.sleep(INTERVAL)
            machine.screenshot(options.ordner / "bildschirm.png")
    finally:
        machine.stop()
    print(f"Letztes Bild: {options.ordner / 'bildschirm.png'}")


if __name__ == "__main__":
    main()
