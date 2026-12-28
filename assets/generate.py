#!/usr/bin/env python3
"""Erzeugt Zeichen, Symbole, Hintergrund und Farbschemata von LeonOS.

Alles besteht aus Quadraten im selben Raster.
"""

import math
import sys
from pathlib import Path

from farben import (
    ACCENT,
    BACKGROUND,
    LINE,
    RAISED,
    RAMP,
    TEXT,
    plasma_defaults,
    plasma_scheme,
    rgb,
    terminal_scheme,
)

WIDTH, HEIGHT, PITCH = 3840, 2160, 24
# Mittelpunkt der Wellen, gemessen in Bildhöhen
SOURCE = (1.26, 0.56)

# Das Zeichen im Raster von 24 Einheiten, dieselben Maße wie in zentrale/src/icons.cpp:
# ein L, in dessen Ecke der Cursor steht.
LETTER = "3,2 8,2 8,17 21,17 21,22 3,22"
CURSOR = (12, 2, 9, 11)


def svg(width: float, height: float, body: str) -> str:
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}">{body}</svg>\n'


def block(x: float, y: float, width: float, height: float, color: str) -> str:
    return f'<rect x="{x:g}" y="{y:g}" width="{width:g}" height="{height:g}" fill="{color}"/>'


def mark(letter: str | None = TEXT, cursor: str | None = ACCENT) -> str:
    """Das Zeichen. Mit None bleibt ein Teil weg, etwa für das blinkende Startbild."""
    body = f'<polygon points="{LETTER}" fill="{letter}"/>' if letter else ""
    return svg(24, 24, body + (block(*CURSOR, cursor) if cursor else ""))


def tile(body: str) -> str:
    """Kachel eines App-Symbols. Die feine helle Kante hebt sie von dunklen Flächen ab."""
    base = f'<rect x="2.5" y="2.5" width="43" height="43" rx="10" fill="{RAISED}" stroke="{LINE}"/>'
    return svg(48, 48, base + body)


def app_icon() -> str:
    letter = f'<polygon points="{LETTER}" fill="{TEXT}"/>'
    return tile(f'<g transform="translate(9 9) scale(1.25)">{letter}{block(*CURSOR, ACCENT)}</g>')


def assistant_icon() -> str:
    prompt = f'<path d="M12 13.5 L22.5 24 L12 34.5" fill="none" stroke="{TEXT}" stroke-width="5"/>'
    return tile(prompt + block(25, 31, 12, 5, ACCENT))


def heat(value: float) -> str:
    """Farbe für einen Wert zwischen 0 und 1, wie Theme::heat in der Zentrale."""
    position = min(max(value, 0.0), 1.0) * (len(RAMP) - 1)
    lower = min(int(position), len(RAMP) - 2)
    share = position - lower
    return "#" + "".join(f"{round(a + (b - a) * share):02x}" for a, b in zip(rgb(RAMP[lower]), rgb(RAMP[lower + 1]), strict=True))


def interference(x: float, y: float) -> float:
    """Ringe um eine Quelle rechts der Mitte, von einer zweiten Welle leicht gestört."""
    distance = math.hypot(x - SOURCE[0], y - SOURCE[1])
    ring = math.sin(distance * 46)
    other = math.sin(math.hypot(x - 2.1, y + 0.5) * 30)
    wave = 0.5 + 0.36 * ring + 0.14 * other
    return wave**1.8 * math.exp(-((distance / 0.62) ** 2))


def wallpaper(top: int = 0, height: int = HEIGHT) -> str:
    """Hintergrund oder ein waagerechter Streifen daraus."""
    dots = []
    for row in range(top // PITCH, (top + height) // PITCH):
        for column in range(WIDTH // PITCH):
            x, y = (column + 0.5) * PITCH, (row + 0.5) * PITCH
            value = interference(x / HEIGHT, y / HEIGHT)
            size = round(3 + 15 * value)
            dots.append(block(x - size / 2, y - top - size / 2, size, size, heat(0.06 + 0.86 * value)))
    return svg(WIDTH, height, block(0, 0, WIDTH, height, BACKGROUND) + "".join(dots))


def main() -> None:
    target = Path(sys.argv[1])
    target.mkdir(parents=True, exist_ok=True)
    images = {
        "logo": mark(),
        "logo-buchstabe": mark(cursor=None),
        "logo-cursor": mark(letter=None),
        "leonos": app_icon(),
        "leonos-claude": assistant_icon(),
        "auswahl": svg(8, 8, block(0, 0, 8, 8, RAISED)),
        "auswahl-rand": svg(16, 8, block(0, 0, 16, 8, RAISED) + block(0, 0, 3, 8, ACCENT)),
        "punkt": svg(8, 8, block(0, 0, 8, 8, TEXT)),
        "pfeil": svg(12, 12, "".join(block(x, y, 2, 2, TEXT) for x, y in ((1, 3), (3, 5), (5, 7), (7, 5), (9, 3)))),
        "wellen-band": wallpaper(top=480, height=1440),
        "wallpaper": wallpaper(),
    }
    for name, content in images.items():
        (target / f"{name}.svg").write_text(content, encoding="utf-8")
    (target / "LeonOS.colors").write_text(plasma_scheme(), encoding="utf-8")
    (target / "kdeglobals").write_text(plasma_defaults(), encoding="utf-8")
    (target / "LeonOS.colorscheme").write_text(terminal_scheme(), encoding="utf-8")


if __name__ == "__main__":
    main()
