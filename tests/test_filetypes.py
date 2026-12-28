import pytest
from leonos.filetypes import Kind, detect


def write(tmp_path, name, data):
    path = tmp_path / name
    path.write_bytes(data)
    return path


def pe_file():
    header = bytearray(b"MZ" + b"\0" * 126)
    header[0x3C:0x40] = (0x80).to_bytes(4, "little")
    return bytes(header) + b"PE\0\0" + b"\0" * 64


def dmg_file():
    return b"\0" * 1024 + b"koly" + b"\0" * 508


OLE = bytes.fromhex("d0cf11e0a1b11ae1") + b"\0" * 64
ELF = b"\x7fELF\x02\x01\x01\x00"


@pytest.mark.parametrize(
    ("name", "data", "expected"),
    [
        ("setup.exe", pe_file(), Kind.WINDOWS_EXE),
        ("installer.msi", OLE, Kind.WINDOWS_MSI),
        ("tool.deb", b"!<arch>\ndebian-binary   ", Kind.DEB),
        ("tool.rpm", b"\xed\xab\xee\xdb\x03\x00", Kind.RPM),
        ("tool.AppImage", ELF + b"AI\x02" + b"\0" * 32, Kind.APPIMAGE),
        ("app.flatpakref", b"[Flatpak Ref]\nName=org.x.Y\n", Kind.FLATPAKREF),
        ("app.flatpak", b"flatpak\0" + b"\0" * 32, Kind.FLATPAK_BUNDLE),
        ("App.dmg", dmg_file(), Kind.MAC_DMG),
        ("App.pkg", b"xar!\x00\x1c", Kind.MAC_PKG),
        ("programm", ELF + b"\0" * 32, Kind.LINUX_BINARY),
        ("install.sh", b"#!/bin/sh\necho hi\n", Kind.SCRIPT),
        ("notiz.txt", b"hallo", Kind.UNKNOWN),
        ("leer", b"", Kind.UNKNOWN),
    ],
)
def test_detects_kind_from_content(tmp_path, name, data, expected):
    assert detect(write(tmp_path, name, data)) is expected


def test_wrong_extension_does_not_fool_detection(tmp_path):
    assert detect(write(tmp_path, "rechnung.pdf", pe_file())) is Kind.WINDOWS_EXE


def test_dos_stub_without_pe_header_is_not_a_windows_program(tmp_path):
    assert detect(write(tmp_path, "alt.exe", b"MZ" + b"\0" * 10)) is Kind.UNKNOWN


def test_ole_document_is_only_msi_with_matching_extension(tmp_path):
    assert detect(write(tmp_path, "alt.doc", OLE)) is Kind.UNKNOWN
