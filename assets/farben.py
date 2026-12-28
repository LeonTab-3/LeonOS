"""Farben von LeonOS an einer Stelle. Daraus entstehen Bilder, Farbschemata und das Aussehen der Programme.

Themen, die keinen Python-Code lesen können (SDDM, GRUB, Plymouth, Calamares),
nennen dieselben Werte. tests/test_design.py prüft, dass keine fremden dazukommen.
"""

from dataclasses import dataclass


def rgb(color: str) -> tuple[int, int, int]:
    return int(color[1:3], 16), int(color[3:5], 16), int(color[5:7], 16)


def mix(first: str, second: str, share: float) -> str:
    """Farbe zwischen zwei anderen. Bei 0 kommt die erste heraus, bei 1 die zweite."""
    return "#" + "".join(f"{round(a + (b - a) * share):02x}" for a, b in zip(rgb(first), rgb(second), strict=True))


def kde(color: str) -> str:
    return ",".join(str(part) for part in rgb(color))


@dataclass(frozen=True)
class World:
    """Eine Farbwelt. Dieselben Werte stehen in zentrale/src/theme.cpp."""

    name: str
    # Name von Farbschema, Programmstil und Hintergrundbild
    key: str
    background: str
    raised: str
    text: str
    muted: str
    accent: str
    selection: str
    alert: str
    # Schillernder Verlauf auf Rändern und Füllungen, so wie auf der Haut einer Seifenblase
    ramp: tuple[str, str, str]

    @property
    def surface(self) -> str:
        """Fläche eines Fensters: heller als der Hintergrund, dunkler als ein Knopf."""
        return mix(self.background, self.raised, 0.55)

    @property
    def line(self) -> str:
        return mix(self.background, self.text, 0.16)


WORLDS = (
    World("Aurora", "LeonOS", "#05070f", "#111830", "#eef2ff", "#9aa6c8", "#5cc8ff", "#2d6cae", "#ffb454",
          ("#5cc8ff", "#a58bff", "#ff7ab8")),
    World("Blut", "LeonOS-Blut", "#0a0405", "#1f1113", "#f6ecec", "#b09b9d", "#ff5a64", "#b03040", "#ffb020",
          ("#ff5a64", "#ff4f8f", "#ffa24c")),
    World("Phosphor", "LeonOS-Phosphor", "#030a07", "#0f1f18", "#e6f6ed", "#8fac9d", "#5ff0a0", "#1b7450", "#ffb020",
          ("#5ff0a0", "#35c8d0", "#c4f266")),
    World("Mono", "LeonOS-Mono", "#08080a", "#18181c", "#f0f0f2", "#9c9ca6", "#ffffff", "#5e5e68", "#ff6a5f",
          ("#ffffff", "#8f98ad", "#d9d2c6")),
)  # fmt: skip

# Anmeldung, Startmenü, Startbild und Installation tragen immer die erste Farbwelt.
BACKGROUND, RAISED, TEXT, MUTED = WORLDS[0].background, WORLDS[0].raised, WORLDS[0].text, WORLDS[0].muted
ACCENT, SELECTION, ALERT, RAMP = WORLDS[0].accent, WORLDS[0].selection, WORLDS[0].alert, WORLDS[0].ramp
SURFACE, LINE = WORLDS[0].surface, WORLDS[0].line
GOOD = "#6fe3b4"
VISITED = "#b9a2ff"

# Die acht Grundfarben im Terminal, dieselben wie in zentrale/src/theme.cpp.
# Helles Cyan (Farbe 14) trägt die Akzentfarbe: Eingabezeile und Begrüßung nutzen sie.
TERMINAL = ("#1e2740", "#ff7d8a", GOOD, "#ffd27a", "#7fb0ff", VISITED, "#62d9f0", "#d5dcf2")


def _group(world: World, name: str, background: str, alternate: str, selected: bool = False) -> list[str]:
    def tone(color: str) -> str:
        return world.text if selected else color

    colors = {
        "BackgroundNormal": background,
        "BackgroundAlternate": alternate,
        "DecorationFocus": world.accent,
        "DecorationHover": world.accent,
        "ForegroundNormal": world.text,
        "ForegroundInactive": tone(world.muted),
        "ForegroundActive": tone(world.accent),
        "ForegroundLink": tone(world.accent),
        "ForegroundVisited": tone(VISITED),
        "ForegroundNegative": tone(TERMINAL[1]),
        "ForegroundNeutral": tone(world.alert),
        "ForegroundPositive": tone(GOOD),
    }
    return [f"[Colors:{name}]", *(f"{key}={kde(value)}" for key, value in colors.items()), ""]


def plasma_scheme(world: World = WORLDS[0]) -> str:
    """Farbschema für Plasma und alle KDE-Programme."""
    muted, surface = kde(world.muted), world.surface
    lines = [
        *("[General]", f"ColorScheme={world.key}", f"Name=LeonOS {world.name}", "shadeSortColumn=true", ""),
        *("[KDE]", "contrast=4", "frameContrast=0.14", ""),
        *("[ColorEffects:Disabled]", f"Color={muted}", "ColorAmount=0", "ColorEffect=0"),
        *("ContrastAmount=0.65", "ContrastEffect=1", "IntensityAmount=0.1", "IntensityEffect=2", ""),
        *("[ColorEffects:Inactive]", "ChangeSelectionColor=true", f"Color={muted}", "ColorAmount=0.025"),
        *("ColorEffect=2", "ContrastAmount=0.1", "ContrastEffect=2", "Enable=false", ""),
        *_group(world, "Window", surface, world.raised),
        *_group(world, "View", world.background, surface),
        *_group(world, "Button", world.raised, world.line),
        *_group(world, "Header", surface, surface),
        *_group(world, "Complementary", world.background, surface),
        *_group(world, "Tooltip", world.raised, surface),
        *_group(world, "Selection", world.selection, world.selection, selected=True),
        "[WM]",
        *(f"{key}={kde(value)}" for key, value in (
            ("activeBackground", surface), ("activeForeground", world.text), ("activeBlend", world.text),
            ("inactiveBackground", surface), ("inactiveForeground", world.muted), ("inactiveBlend", world.muted),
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
    intense = {0: MUTED, 6: ACCENT, 7: TEXT}
    for index, color in enumerate(TERMINAL):
        colors[f"Color{index}"] = color
        colors[f"Color{index}Intense"] = intense.get(index, color)
    # Leicht durchsichtig: Dahinter liegt das weichgezeichnete Fenster, der Text bleibt gut lesbar.
    lines = ["[General]", "Description=LeonOS", "Opacity=0.82", "Blur=true", ""]
    for name, color in colors.items():
        lines += [f"[{name}]", f"Color={kde(color)}", ""]
    return "\n".join(lines)
