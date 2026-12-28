"""Alle Oberflächen nutzen dieselben Farben und Schriften."""

import configparser
import json
import re
import sys

import pytest
from conftest import ROOT

sys.path.insert(0, str(ROOT / "assets"))
import farben

SYSTEM = ROOT / "pkg/root"
LIVE = ROOT / "pkg-live/root"
THEMES = {
    "grub": SYSTEM / "boot/grub/themes/leonos",
    "sddm": SYSTEM / "usr/share/sddm/themes/leonos",
    "splash": SYSTEM / "usr/share/plasma/look-and-feel/org.leonos.desktop/contents/splash",
    "calamares": LIVE / "etc/calamares/branding/leonos",
}


def colors_in(entry):
    """Alle Farben eines Werts, auch die aus Farbwelten und Listen."""
    if isinstance(entry, str):
        return [entry] if entry.startswith("#") else []
    if isinstance(entry, farben.World):
        entry = [*vars(entry).values(), entry.surface, entry.line]
    return [color for item in entry for color in colors_in(item)]


TOKENS = {color.lower() for name, entry in vars(farben).items() if name.isupper() for color in colors_in(entry)}
CONTRAST_FOR_TEXT = 4.5


def contrast(first: str, second: str) -> float:
    def luminance(color: str) -> float:
        parts = [part / 255 for part in farben.rgb(color)]
        linear = [part / 12.92 if part <= 0.04045 else ((part + 0.055) / 1.055) ** 2.4 for part in parts]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    light, dark = sorted((luminance(first), luminance(second)), reverse=True)
    return (light + 0.05) / (dark + 0.05)


def scheme(text: str) -> configparser.ConfigParser:
    parser = configparser.ConfigParser(interpolation=None)
    parser.optionxform = str
    parser.read_string(text)
    return parser


@pytest.mark.parametrize("theme", THEMES)
def test_theme_uses_only_token_colors(theme):
    sources = [path for path in THEMES[theme].iterdir() if path.suffix in {".qml", ".txt", ".qss", ".desc"}]
    used = {f"#{color.lower()}" for path in sources for color in re.findall(r"#(?:[0-9a-fA-F]{2})?([0-9a-fA-F]{6})\b", path.read_text())}
    assert used, "keine Farben gefunden"
    assert used <= TOKENS


@pytest.mark.parametrize("background", [farben.BACKGROUND, farben.RAISED])
@pytest.mark.parametrize("text", [farben.TEXT, farben.MUTED, farben.ACCENT, farben.ALERT])
def test_text_is_readable(text, background):
    assert contrast(text, background) >= CONTRAST_FOR_TEXT


def test_text_on_the_accent_is_readable():
    assert contrast(farben.BACKGROUND, farben.ACCENT) >= CONTRAST_FOR_TEXT


@pytest.mark.parametrize("world", farben.WORLDS, ids=lambda world: world.name)
def test_every_world_is_readable(world):
    for background in (world.background, world.raised, world.surface):
        assert contrast(world.text, background) >= CONTRAST_FOR_TEXT
        assert contrast(world.muted, background) >= CONTRAST_FOR_TEXT
    assert contrast(world.text, world.selection) >= CONTRAST_FOR_TEXT


def test_plasma_scheme_has_every_color_group():
    parser = scheme(farben.plasma_scheme())
    for group in ("Window", "View", "Button", "Header", "Complementary", "Tooltip", "Selection"):
        assert parser[f"Colors:{group}"]["BackgroundNormal"]
    assert parser["Colors:Selection"]["ForegroundNormal"] == farben.kde(farben.TEXT)


def test_plasma_defaults_repeat_the_scheme():
    """Ohne die Werte selbst malt Dolphin seine Fläche weiß."""
    colors, defaults = scheme(farben.plasma_scheme()), scheme(farben.plasma_defaults())
    assert "General" not in defaults
    assert defaults["Colors:View"] == colors["Colors:View"]


def test_terminal_scheme_matches_the_command_center():
    source = (ROOT / "zentrale/src/theme.cpp").read_text().lower()
    assert [color for color in farben.TERMINAL if color.replace("#", "0x") not in source] == []


def test_fonts_use_the_current_qt_format():
    """Mit zehn Feldern läse Qt die 400 als alte Skala und zeigte alles fett."""
    fonts = re.findall(r"^\w*[Ff]ont=(.+)$|^fixed=(.+)$", (SYSTEM / "etc/xdg/kdeglobals").read_text(), re.MULTILINE)
    fonts += re.findall(r"^Font=(.+)()$", (SYSTEM / "usr/share/konsole/LeonOS.profile").read_text(), re.MULTILINE)
    assert len(fonts) == 7
    assert {len((first or second).split(",")) for first, second in fonts} == {16}


def test_grub_menu_names_only_generated_fonts():
    theme = (THEMES["grub"] / "theme.txt").read_text()
    assert set(re.findall(r'font[:=]? ?=? ?"([^"]+)"', theme)) == {
        "JetBrains Mono Regular 16",
        "LeonOS Text Regular 16",
        "LeonOS Text Regular 20",
        "LeonOS Auswahl Regular 20",
    }
    assert "terminal-box" not in theme, "ein leerer Wert verwirft das ganze Menü"


def test_live_menu_loads_the_generated_fonts():
    package = (ROOT / "scripts/20-package.sh").read_text()
    built = set(re.findall(r"^grub_font (\S+)", package, re.MULTILINE))
    loaded = re.search(r"for font in ([^;]+);", (ROOT / "config/grub-live.cfg").read_text())
    assert loaded and set(loaded[1].split()) == built


def test_mark_is_the_same_everywhere():
    assert (THEMES["sddm"] / "Mark.qml").read_text() == (THEMES["splash"] / "Mark.qml").read_text()


def test_kwin_starts_the_shipped_lock_screen():
    package = "org.leonos.sperre"
    shell = SYSTEM / "usr/share/plasma/shells" / package
    unit = SYSTEM / "usr/lib/systemd/user/plasma-kwin_wayland.service.d/50-leonos-sperre.conf"
    assert f"Environment=PLASMA_DEFAULT_SHELL={package}\n" in unit.read_text()
    assert json.loads((shell / "metadata.json").read_text())["KPlugin"]["Id"] == package


@pytest.mark.parametrize("screen", [
    "shells/org.leonos.sperre/contents/lockscreen/LockScreen.qml",
    "look-and-feel/org.leonos.desktop/contents/logout/Logout.qml",
])
def test_screen_shares_its_parts_with_the_login(screen):
    source = (SYSTEM / "usr/share/plasma" / screen).read_text()
    shared = re.search(r'^import "file://(/[^"]+)"$', source, re.MULTILINE)
    assert shared and (SYSTEM / shared[1].lstrip("/")).samefile(THEMES["sddm"])
    assert not re.search(r"#[0-9a-fA-F]{6}\b", source), "Farben gehören in Tokens.qml"


def test_session_defaults_name_things_the_package_ships(tmp_path):
    """Ein Name ohne Gegenstück fiele erst auf dem fertigen System auf, als graues Symbol oder Breeze."""
    import leiste
    import programme
    import symbole

    leiste.write(tmp_path / "desktoptheme")
    programme.write(tmp_path / "Kvantum")
    symbole.write(tmp_path / "icons")
    defaults = (SYSTEM / "usr/share/plasma/look-and-feel/org.leonos.desktop/contents/defaults").read_text()
    assert "widgetStyle=kvantum" in defaults and "library=org.leonos.rahmen" in defaults
    assert (SYSTEM / "etc/xdg/Kvantum/kvantum.kvconfig").read_text() == "[General]\ntheme=LeonOS\n"
    assert (tmp_path / "Kvantum/LeonOS/LeonOS.kvconfig").is_file()
    assert (tmp_path / "desktoptheme/LeonOS/metadata.json").is_file()
    for entry in (SYSTEM / "usr/share/applications").glob("leonos-*.desktop"):
        icon = re.search(r"^Icon=(leonos\S*)$", entry.read_text(), re.MULTILINE)
        assert not icon or (tmp_path / "icons/apps/scalable" / f"{icon[1]}.svg").exists()


def test_package_installs_what_the_screens_load():
    package = (ROOT / "scripts/20-package.sh").read_text()
    for path in ("leonos/zeichen/buchstabe.svg", "leonos/zeichen/blase.svg", "leonos/weich.jpg", "org.leonos.rahmen.so",
                 "org.kde.desktop.so", "wallpapers/"):
        assert path in package, path


def test_tool_buttons_fit_into_the_flat_status_bar_of_the_file_manager():
    """Mit mehr als 1 Pixel Rand oben und unten ist „… GiB frei“ in Dolphin abgeschnitten."""
    import programme

    for world in programme.WORLDS:
        tool = programme.widgets(world)["PanelButtonTool"]
        for side in ("top", "bottom"):
            assert tool[f"frame.{side}"] + tool[f"text.margin.{side}"] <= 1
