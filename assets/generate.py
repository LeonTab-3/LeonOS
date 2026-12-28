"""Erzeugt Zeichen, Startbilder und Farbschemata von LeonOS.

Aufruf: python3 assets/generate.py ZIELORDNER
Das Zeichen ist ein weiches L, in dessen Ecke eine Seifenblase schwebt.
"""

import sys
from pathlib import Path

from farben import (
    ACCENT,
    BACKGROUND,
    RAISED,
    RAMP,
    TEXT,
    WORLDS,
    mix,
    plasma_defaults,
    plasma_scheme,
    terminal_scheme,
)

WHITE = "#ffffff"
# Das Zeichen im Raster von 24 Einheiten, dieselben Maße wie in zentrale/src/icons.cpp
LETTER = "M5.5 4.5 V14.5 Q5.5 19.5 10.5 19.5 H19"
LETTER_WIDTH = 5
BUBBLE = (16.5, 8, 5)


def svg(width: float, height: float, body: str) -> str:
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width:g} {height:g}">{body}</svg>\n'


def letter(color: str = TEXT) -> str:
    return f'<path d="{LETTER}" fill="none" stroke="{color}" stroke-width="{LETTER_WIDTH}" stroke-linecap="round" stroke-linejoin="round"/>'


def bubble() -> str:
    """Seifenblase: innen klar, zum Rand hin farbig, oben links ein Glanzlicht."""
    x, y, radius = BUBBLE
    skin = "".join(f'<stop offset="{at}" stop-color="{color}"/>' for at, color in zip((0, 0.55, 1), RAMP, strict=True))
    body = ((0, WHITE, 0.55), (0.45, RAMP[0], 0.35), (0.8, RAMP[1], 0.55), (1, RAMP[2], 0.85))
    glow = "".join(f'<stop offset="{at}" stop-color="{color}" stop-opacity="{opacity}"/>' for at, color, opacity in body)
    return (
        f'<defs><linearGradient id="haut" x1="0" y1="0" x2="1" y2="1">{skin}</linearGradient>'
        f'<radialGradient id="innen" cx="0.36" cy="0.3" r="0.75">{glow}</radialGradient></defs>'
        f'<circle cx="{x}" cy="{y}" r="{radius - 0.35:g}" fill="url(#innen)" stroke="url(#haut)" stroke-width="0.7"/>'
        f'<ellipse cx="{x - 1.7:g}" cy="{y - 2.2:g}" rx="1.35" ry="0.75" transform="rotate(-38 {x - 1.7:g} {y - 2.2:g})" fill="{WHITE}" fill-opacity="0.9"/>'
        f'<circle cx="{x + 1.9:g}" cy="{y + 2.2:g}" r="0.45" fill="{WHITE}" fill-opacity="0.6"/>'
    )


def mark() -> str:
    return svg(24, 24, letter() + bubble())


def selection(size: int, body: str = "") -> str:
    """Teil der Auswahl im Startmenü: eine Kapsel aus zwei runden Enden und einem Mittelstück."""
    return svg(size, 48, f'<defs><linearGradient id="glas" x1="0" y1="0" x2="0" y2="1">'
               f'<stop offset="0" stop-color="{mix(RAISED, WHITE, 0.16)}"/><stop offset="1" stop-color="{mix(RAISED, WHITE, 0.05)}"/>'
               f'</linearGradient></defs>{body}')  # fmt: skip


def main() -> None:
    target = Path(sys.argv[1])
    target.mkdir(parents=True, exist_ok=True)
    chevron = "M2.5 4.3 L6 7.8 L9.5 4.3"
    images = {
        "logo": mark(),
        "logo-buchstabe": svg(24, 24, letter()),
        "logo-blase": svg(24, 24, bubble()),
        "auswahl-mitte": selection(8, '<rect width="8" height="48" fill="url(#glas)"/>'),
        "auswahl-links": selection(24, '<path d="M24 0 A24 24 0 0 0 24 48 Z" fill="url(#glas)"/>'
                                       f'<circle cx="19" cy="24" r="3.5" fill="{ACCENT}"/>'),
        "auswahl-rechts": selection(24, '<path d="M0 0 A24 24 0 0 1 0 48 Z" fill="url(#glas)"/>'),
        "punkt": svg(10, 10, f'<circle cx="5" cy="5" r="5" fill="{ACCENT}"/>'),
        "pfeil": svg(12, 12, f'<path d="{chevron}" fill="none" stroke="{TEXT}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/>'),
        "schleier": svg(16, 9, '<defs><linearGradient id="dunkel">'
                               f'<stop offset="0" stop-color="{BACKGROUND}" stop-opacity="0.92"/>'
                               f'<stop offset="0.45" stop-color="{BACKGROUND}" stop-opacity="0.7"/>'
                               f'<stop offset="1" stop-color="{BACKGROUND}" stop-opacity="0"/>'
                               '</linearGradient></defs><rect width="16" height="9" fill="url(#dunkel)"/>'),
    }  # fmt: skip
    for name, content in images.items():
        (target / f"{name}.svg").write_text(content, encoding="utf-8")
    for world in WORLDS:
        (target / f"{world.key}.colors").write_text(plasma_scheme(world), encoding="utf-8")
    (target / "kdeglobals").write_text(plasma_defaults(), encoding="utf-8")
    (target / "LeonOS.colorscheme").write_text(terminal_scheme(), encoding="utf-8")


if __name__ == "__main__":
    main()
