"""Farben von LeonOS an einer Stelle. Daraus entstehen Bilder und Farbschemata.

Themen, die keinen Python-Code lesen können (SDDM, GRUB, Plymouth, Calamares),
nennen dieselben Werte. tests/test_design.py prüft, dass keine fremden dazukommen.
"""

BACKGROUND = "#07090c"
RAISED = "#0f151a"
LINE = "#232629"
TEXT = "#e6eef2"
MUTED = "#82929c"
ACCENT = "#8fe3ff"
ALERT = "#ff6b3d"
GOOD = "#7fd99a"
VISITED = "#c49bf2"

# Farbverlauf für Messwerte und Wellen, von ruhig bis voll ausgelastet
RAMP = ("#0e1b26", "#123f5c", "#1f86b0", "#8fe3ff", "#ffffff")

# Die acht Grundfarben im Terminal, dieselben wie in zentrale/src/theme.cpp
TERMINAL = ("#1c242b", "#f2706b", GOOD, "#e9c46a", "#74a9f7", VISITED, ACCENT, "#c9d4da")


def rgb(color: str) -> tuple[int, int, int]:
    return int(color[1:3], 16), int(color[3:5], 16), int(color[5:7], 16)


def kde(color: str) -> str:
    return ",".join(str(part) for part in rgb(color))


def _group(name: str, background: str, alternate: str, text: str = TEXT, active: str = ACCENT) -> list[str]:
    quiet = MUTED if text == TEXT else text
    colors = {
        "BackgroundNormal": background,
        "BackgroundAlternate": alternate,
        "DecorationFocus": ACCENT,
        "DecorationHover": ACCENT,
        "ForegroundNormal": text,
        "ForegroundInactive": quiet,
        "ForegroundActive": active,
        "ForegroundLink": active,
        "ForegroundVisited": VISITED if text == TEXT else text,
        "ForegroundNegative": ALERT if text == TEXT else text,
        "ForegroundNeutral": TERMINAL[3] if text == TEXT else text,
        "ForegroundPositive": GOOD if text == TEXT else text,
    }
    return [f"[Colors:{name}]", *(f"{key}={kde(value)}" for key, value in colors.items()), ""]


def plasma_scheme() -> str:
    """Farbschema für Plasma und alle KDE-Programme."""
    lines = [
        *("[General]", "ColorScheme=LeonOS", "Name=LeonOS", "shadeSortColumn=true", ""),
        *("[KDE]", "contrast=4", ""),
        *("[ColorEffects:Disabled]", f"Color={kde(MUTED)}", "ColorAmount=0", "ColorEffect=0"),
        *("ContrastAmount=0.65", "ContrastEffect=1", "IntensityAmount=0.1", "IntensityEffect=2", ""),
        *("[ColorEffects:Inactive]", "ChangeSelectionColor=true", f"Color={kde(MUTED)}", "ColorAmount=0.025"),
        *("ColorEffect=2", "ContrastAmount=0.1", "ContrastEffect=2", "Enable=false", ""),
        *_group("Window", BACKGROUND, RAISED),
        *_group("View", BACKGROUND, RAISED),
        *_group("Button", RAISED, LINE),
        *_group("Header", BACKGROUND, RAISED),
        *_group("Complementary", BACKGROUND, RAISED),
        *_group("Tooltip", RAISED, BACKGROUND),
        *_group("Selection", ACCENT, ACCENT, text=BACKGROUND, active=BACKGROUND),
        "[WM]",
        *(f"{key}={kde(value)}" for key, value in (
            ("activeBackground", BACKGROUND), ("activeForeground", TEXT), ("activeBlend", TEXT),
            ("inactiveBackground", BACKGROUND), ("inactiveForeground", MUTED), ("inactiveBlend", MUTED),
        )),
    ]  # fmt: skip
    return "\n".join(lines) + "\n"


def plasma_defaults() -> str:
    """Dieselben Farben für kdeglobals: Programme lesen sie dort, nicht nur den Namen des Schemas."""
    scheme = plasma_scheme()
    return scheme[scheme.index("[ColorEffects:Disabled]") : scheme.index("[WM]")].rstrip() + "\n"


def terminal_scheme() -> str:
    """Farbschema für Konsole."""
    colors = {"Background": BACKGROUND, "BackgroundIntense": RAISED, "Foreground": TEXT, "ForegroundIntense": TEXT}
    for index, color in enumerate(TERMINAL):
        colors[f"Color{index}"] = color
        colors[f"Color{index}Intense"] = MUTED if index == 0 else TEXT if index == 7 else color
    lines = ["[General]", "Description=LeonOS", "Opacity=1", ""]
    for name, color in colors.items():
        lines += [f"[{name}]", f"Color={kde(color)}", ""]
    return "\n".join(lines)
