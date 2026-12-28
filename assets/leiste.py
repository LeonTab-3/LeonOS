"""Leiste, Startmenü und Meldungen aus rundem Glas: erzeugt je Farbwelt ein Desktop-Thema für Plasma.

Aufruf: python3 assets/leiste.py ZIELORDNER
Was hier fehlt, übernimmt Plasma aus seinem Standardthema und färbt es nach dem Farbschema.
"""

import json
import sys
from pathlib import Path

from farben import WORLDS, World, mix
from glas import BLACK, WHITE, Look, Sheet, attributes

SIDES = ("top", "bottom", "left", "right")
CARD_CORNER, CARD_SHADOW = 18, 24
TIP_CORNER, TIP_SHADOW = 12, 16
ITEM_CORNER = 10
FIELD_CORNER = 14

# Plasma wählt je nach Umgebung: mit Weichzeichner, ohne ihn oder ganz ohne Durchsicht.
DENSITY = {"": 0.86, "translucent/": 0.66, "solid/": 0.97, "opaque/": 1.0}


def add_margins(sheet: Sheet, prefix: str, vertical: float, horizontal: float, kind: str = "margin") -> None:
    """Abstand zwischen Rand und Inhalt. Ohne die Angabe nähme Plasma den Eckenradius."""
    for side in SIDES:
        size = (4, vertical) if side in ("top", "bottom") else (horizontal, 4)
        sheet.part(f"{prefix}hint-{side}-{kind}", *size, "")


def new_sheet() -> Sheet:
    sheet = Sheet()
    # Seiten dehnen statt kacheln, sonst zeigen Verläufe Streifen.
    sheet.part("hint-stretch-borders", 4, 4, "")
    return sheet


def with_prefix(looks: dict[str, Look], radius: float, vertical: float, horizontal: float) -> str:
    """Bedienelement mit einem Bild je Zustand."""
    sheet = new_sheet()
    for state, look in looks.items():
        # Plasma verlangt den Namen auch für das Mittelstück.
        sheet.panel(state, look, radius, center=f"{state}-center")
        add_margins(sheet, f"{state}-", vertical, horizontal)
    return sheet.text()


def card(world: World, density: float, radius: float, shadow: float, margin: float) -> str:
    """Schwebende Karte mit Schatten: Leiste, Menü, Meldung."""
    top, bottom = mix(world.raised, WHITE, 0.05), world.surface
    look = Look((top, density), (bottom, density), (WHITE, 0.30), (WHITE, 0.10))
    solid = Look((BLACK, 1), (BLACK, 1), (BLACK, 1), (BLACK, 1))
    sheet = new_sheet()
    sheet.panel("", look, radius)
    # Umriss für den Weichzeichner und Schatten außen herum
    sheet.panel("mask", solid, radius, center="mask-center")
    sheet.frame("shadow", Look(), radius, depth=shadow)
    sheet.part("shadow-center", 8, 8, "")
    add_margins(sheet, "", margin, margin)
    add_margins(sheet, "shadow-", shadow, shadow)
    return sheet.text()


def tasks(world: World) -> str:
    """Programme in der Leiste: eine Glaskachel, darunter ein leuchtender Strich für offene Fenster."""
    glass = Look((WHITE, 0.17), (WHITE, 0.08), (WHITE, 0.30), (WHITE, 0.10))
    faint = Look((WHITE, 0.10), (WHITE, 0.05), (WHITE, 0.16), (WHITE, 0.06))
    call = Look((world.alert, 0.42), (world.alert, 0.24), (world.alert, 0.9), (world.alert, 0.5))
    done = Look((world.ramp[0], 0.42), right=(world.ramp[1], 0.42))
    sheet = new_sheet()
    for state, look, tone, reach in (
        ("normal", Look(), (WHITE, 0.62), 0.07),
        ("minimized", Look(), (WHITE, 0.30), 0.07),
        ("hover", faint, (world.accent, 0.8), 0.12),
        ("focus", glass, (world.accent, 1), 0.22),
        ("attention", call, (world.alert, 1), 0.22),
    ):
        sheet.panel(state, look, ITEM_CORNER, center=f"{state}-center", glow=(tone, reach))
    sheet.panel("progress", done, ITEM_CORNER, center="progress-center")
    add_margins(sheet, "normal-", 5, 5)
    for side in SIDES:
        sheet.part(f"group-expander-{side}", 8, 8, f'<circle cx="4" cy="4" r="1.6" {attributes((world.accent, 1))}/>')
    return sheet.text()


def controls(world: World) -> dict[str, str]:
    glass = Look((WHITE, 0.13), (WHITE, 0.06), (WHITE, 0.26), (WHITE, 0.09))
    hover = Look((WHITE, 0.21), (WHITE, 0.11), (WHITE, 0.38), (WHITE, 0.15))
    faint = Look((WHITE, 0.10), (WHITE, 0.07), (WHITE, 0.18), (WHITE, 0.08))
    chosen = Look((world.selection, 0.92), (world.selection, 0.80), (world.accent, 0.45), (world.accent, 0.25))
    well = Look((BLACK, 0.34), (BLACK, 0.24), (WHITE, 0.10), (WHITE, 0.20))
    ring = Look(edge_top=(world.accent, 1), edge_bottom=(world.accent, 1), width=2)
    line = Look(edge_top=(world.accent, 0.6), edge_bottom=(world.accent, 0.6), width=1.5)
    clear = Look()
    button = {
        "normal": glass, "hover": line, "pressed": chosen, "focus": ring, "shadow": clear,
        "toolbutton-hover": faint, "toolbutton-pressed": chosen, "toolbutton-focus": ring,
    }  # fmt: skip
    tabs = {f"{side}-active-tab": hover for side in ("north", "south", "east", "west")}
    return {
        "widgets/button": with_prefix(button, FIELD_CORNER, 5, 9),
        "widgets/lineedit": with_prefix({"base": well, "hover": line, "focus": ring, "focusframe": ring}, FIELD_CORNER, 5, 10),
        "widgets/viewitem": with_prefix({"normal": clear, "hover": faint, "selected": chosen, "selected+hover": chosen}, ITEM_CORNER, 4, 4),
        "widgets/listitem": with_prefix({"normal": clear, "hover": faint, "pressed": chosen, "section": clear}, ITEM_CORNER, 6, 6),
        "widgets/menubaritem": with_prefix({"normal": clear, "hover": faint, "pressed": chosen}, ITEM_CORNER, 4, 8),
        "widgets/tabbar": with_prefix(tabs, ITEM_CORNER, 7, 7),
        "widgets/pager": with_prefix({"normal": faint, "hover": hover, "active": chosen}, 6, 1, 1),
        "widgets/tasks": tasks(world),
        "widgets/plasmoidheading": heading(),
        "widgets/background": card(world, DENSITY["translucent/"], CARD_CORNER, CARD_SHADOW, 12),
        "widgets/translucentbackground": card(world, 0.4, CARD_CORNER, CARD_SHADOW, 12),
    }


def heading() -> str:
    """Kopf und Fuß in Menüs: nur eine feine Linie zum Inhalt, die Fläche bleibt aus einem Guss."""
    sheet = new_sheet()
    hair = f'<rect width="8" height="1" {attributes((WHITE, 0.11))}/>'
    for name, edge in (("header", "bottom"), ("footer", "top")):
        sheet.panel(name, Look(), 4, center=f"{name}-center")
        sheet.replace(f"{name}-{edge}", 8, 1, hair)
    add_margins(sheet, "", 6, 6)
    return sheet.text()


def theme(world: World) -> dict[str, str]:
    """Alle Dateien eines Themas mit ihrem Pfad."""
    about = {
        "KPackageStructure": "Plasma/Theme",
        "KPlugin": {
            "Authors": [{"Name": "Leon Tabasco"}],
            "Description": "Schwebende Leiste und Menüs aus rundem Glas",
            "Id": world.key,
            "License": "MIT",
            "Name": f"LeonOS {world.name}",
            "Version": "1.0",
        },
        "X-Plasma-API": "5.0",
    }
    effects = "[ContrastEffect]\nenabled=true\ncontrast=1.0\nsaturation=1.7\n\n[AdaptiveTransparency]\nenabled=true\n"
    files = {"metadata.json": json.dumps(about, ensure_ascii=False, indent=4) + "\n", "plasmarc": effects}
    for folder, density in DENSITY.items():
        files[f"{folder}widgets/panel-background.svg"] = card(world, density, CARD_CORNER, CARD_SHADOW, 5)
        files[f"{folder}dialogs/background.svg"] = card(world, density, CARD_CORNER, CARD_SHADOW, 6)
        # Hinweise stehen oft über hellen Bildern, darum bleiben sie dichter.
        files[f"{folder}widgets/tooltip.svg"] = card(world, max(density, 0.9), TIP_CORNER, TIP_SHADOW, 6)
    files.update({f"{name}.svg": text for name, text in controls(world).items()})
    return files


def write(target: Path) -> None:
    for world in WORLDS:
        for name, text in theme(world).items():
            path = target / world.key / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")


if __name__ == "__main__":
    write(Path(sys.argv[1]))
