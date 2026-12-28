"""Prüft, dass die Konfigurationsdateien zueinander passen."""

import configparser
import json
import re
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SYSTEM = ROOT / "pkg/root"
SOURCES = ROOT / "pkg-quellen/root/etc/apt/sources.list.d"
LISTS = sorted((ROOT / "config/packages").glob("*.list"))


def read_desktop(path):
    parser = configparser.ConfigParser(interpolation=None, strict=True)
    parser.optionxform = str
    parser.read(path, encoding="utf-8")
    return parser


def packages():
    lines = [line.strip() for path in LISTS for line in path.read_text().splitlines()]
    return [line for line in lines if line and not line.startswith("#")]


def test_package_lists_have_no_duplicates():
    names = packages()
    assert sorted(names) == sorted(set(names))


def test_package_names_are_valid():
    assert [name for name in packages() if not re.fullmatch(r"[a-z0-9][a-z0-9+.-]+(:i386)?", name)] == []


# Auch das Anmeldethema wird in einer .desktop-Datei beschrieben, ist aber kein Programm.
DESKTOP_FILES = sorted(
    path for path in ROOT.glob("pkg*/root/**/*.desktop") if path.is_file() and path.name != "metadata.desktop"
)


@pytest.mark.parametrize("path", DESKTOP_FILES, ids=lambda path: path.name)
def test_desktop_files_are_complete(path):
    entry = read_desktop(path)["Desktop Entry"]
    assert entry["Type"] == "Application"
    assert entry["Name"]
    assert entry["Exec"]


def test_every_program_type_opens_with_leonos():
    types = read_desktop(SYSTEM / "usr/share/applications/leonos-open.desktop")["Desktop Entry"]["MimeType"]
    defaults = read_desktop(SYSTEM / "etc/xdg/mimeapps.list")["Default Applications"]
    for mime in filter(None, types.split(";")):
        assert defaults[mime] == "leonos-open.desktop;"


def test_every_signed_source_has_its_key():
    script = (ROOT / "scripts/20-package.sh").read_text()
    for source in SOURCES.glob("*.sources"):
        for key in re.findall(r"^Signed-By: .*/(leonos-.*\.gpg)$", source.read_text(), re.MULTILINE):
            assert key.removeprefix("leonos-").removesuffix(".gpg") in script
            assert (ROOT / "config/keys" / key.removeprefix("leonos-")).stat().st_size > 0


def test_every_source_is_signed():
    for source in SOURCES.glob("*.sources"):
        text = source.read_text()
        assert text.count("Types:") == text.count("Signed-By:")


def test_polkit_action_matches_helper():
    from leonos.opener import DEB_HELPER

    policy = (SYSTEM / "usr/share/polkit-1/actions/org.leonos.install-deb.policy").read_text()
    assert DEB_HELPER in policy
    assert "<allow_active>auth_admin</allow_active>" in policy
    assert (SYSTEM / DEB_HELPER.lstrip("/")).stat().st_mode & 0o111


def test_look_and_feel_metadata_is_valid():
    folder = SYSTEM / "usr/share/plasma/look-and-feel/org.leonos.desktop"
    metadata = json.loads((folder / "metadata.json").read_text())
    assert metadata["KPlugin"]["Id"] == folder.name


def test_installer_modules_with_settings_are_used():
    calamares = ROOT / "pkg-live/root/etc/calamares"
    settings = (calamares / "settings.conf").read_text()
    for module in (calamares / "modules").glob("*.conf"):
        assert module.stem.split("-")[0] in settings


def test_installer_uses_subvolumes_required_by_timeshift():
    mount = (ROOT / "pkg-live/root/etc/calamares/modules/mount.conf").read_text()
    assert "subvolume: /@ }" in mount
    assert "subvolume: /@home }" in mount


def test_foreign_packages_cannot_remove_system_programs():
    assert "--no-remove" in (SYSTEM / "usr/lib/leonos/leonos-install-deb").read_text()


def test_sources_survive_removal_of_the_desktop():
    control = (ROOT / "pkg-quellen/DEBIAN/control").read_text()
    assert "Protected: yes" in control
    assert "leonos-desktop" not in control


def test_failed_installation_restores_system_identity():
    assert "abort-install" in (ROOT / "pkg/DEBIAN/postrm").read_text()


@pytest.mark.parametrize(
    ("site", "packages"),
    [
        ("packages.mozilla.org", {"firefox", "firefox-l10n-*"}),
        ("packages.microsoft.com", {"powershell"}),
        ("downloads.claude.ai", {"claude-code"}),
    ],
)
def test_foreign_sources_deliver_only_their_own_program(site, packages):
    """Sonst könnte eine fremde Quelle Systempakete wie sudo ersetzen."""
    text = (ROOT / "pkg-quellen/root/etc/apt/preferences.d/leonos").read_text()
    rules = {}
    for block in re.split(r"\n\s*\n", text):
        fields = dict(line.split(": ", 1) for line in block.splitlines() if ": " in line and not line.startswith("#"))
        if fields.get("Pin") == f"origin {site}":
            rules[fields["Package"]] = int(fields["Pin-Priority"])
    assert rules.pop("*") < 0
    assert {name for names in rules for name in names.split()} == packages
    assert all(priority > 0 for priority in rules.values())


def test_login_screen_runs_on_wayland_because_no_x_server_is_installed():
    config = configparser.ConfigParser()
    config.read(ROOT / "pkg/root/etc/sddm.conf.d/10-leonos.conf", encoding="utf-8")
    control = (ROOT / "pkg/DEBIAN/control").read_text(encoding="utf-8")
    depends = next(line for line in control.splitlines() if line.startswith("Depends:"))
    packages = {name.strip() for name in depends.removeprefix("Depends:").split(",")}

    assert config["General"]["DisplayServer"] == "wayland"
    assert config["Wayland"]["CompositorCommand"].startswith("kwin_wayland --drm ")
    assert {"sddm", "kwin-wayland", "layer-shell-qt"} <= packages
