"""Erkennt Programmdateien an ihrem Inhalt, nicht an der Dateiendung."""

from enum import Enum, auto
from pathlib import Path

HEADER_SIZE = 4096
PE_OFFSET_POSITION = 0x3C
DMG_TRAILER_SIZE = 512
OLE_MAGIC = bytes.fromhex("d0cf11e0a1b11ae1")


class Kind(Enum):
    WINDOWS_EXE = auto()
    WINDOWS_MSI = auto()
    DEB = auto()
    RPM = auto()
    APPIMAGE = auto()
    FLATPAKREF = auto()
    FLATPAK_BUNDLE = auto()
    MAC_DMG = auto()
    MAC_PKG = auto()
    LINUX_BINARY = auto()
    SCRIPT = auto()
    UNKNOWN = auto()


def _is_windows_program(path: Path, header: bytes) -> bool:
    if not header.startswith(b"MZ") or len(header) < PE_OFFSET_POSITION + 4:
        return False
    offset = int.from_bytes(header[PE_OFFSET_POSITION : PE_OFFSET_POSITION + 4], "little")
    with path.open("rb") as stream:
        stream.seek(offset)
        return stream.read(4) == b"PE\0\0"


def _is_dmg(path: Path) -> bool:
    size = path.stat().st_size
    if size < DMG_TRAILER_SIZE:
        return False
    with path.open("rb") as stream:
        stream.seek(size - DMG_TRAILER_SIZE)
        return stream.read(4) == b"koly"


def detect(path: Path) -> Kind:
    """Bestimmt, um welche Art von Programmdatei es sich handelt."""
    with path.open("rb") as stream:
        header = stream.read(HEADER_SIZE)

    if _is_windows_program(path, header):
        return Kind.WINDOWS_EXE
    if header.startswith(OLE_MAGIC) and path.suffix.lower() == ".msi":
        return Kind.WINDOWS_MSI
    if header.startswith(b"\x7fELF"):
        return Kind.APPIMAGE if header[8:10] == b"AI" else Kind.LINUX_BINARY

    signatures = (
        (b"!<arch>\ndebian-binary", Kind.DEB),
        (b"\xed\xab\xee\xdb", Kind.RPM),
        (b"[Flatpak Ref]", Kind.FLATPAKREF),
        (b"flatpak\0", Kind.FLATPAK_BUNDLE),
        (b"xar!", Kind.MAC_PKG),
        (b"#!", Kind.SCRIPT),
    )
    for magic, kind in signatures:
        if header.startswith(magic):
            return kind
    return Kind.MAC_DMG if _is_dmg(path) else Kind.UNKNOWN
