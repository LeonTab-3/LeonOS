#!/usr/bin/env python3
"""Erzeugt Logo, Hintergrundbild und Startbild von LeonOS als SVG."""

import math
import random
import sys
from pathlib import Path

NIGHT, DUSK, EMBER, AMBER, CREAM = "#17121f", "#3a1f3d", "#c9502b", "#f2a33a", "#ffe2b0"
WIDTH, HEIGHT = 3840, 2160


def lion(size: float = 256) -> str:
    """Geometrischer Löwe: Mähne aus zwei Blattkränzen, reduziertes Gesicht."""
    center = size / 2
    unit = size / 256

    def ring(count, distance, length, width, color, turn):
        petal = (
            f'<ellipse cx="{center}" cy="{center - distance * unit}" '
            f'rx="{width * unit}" ry="{length * unit}" fill="{color}"'
        )
        return "".join(
            f'{petal} transform="rotate({turn + 360 / count * index:.2f} {center} {center})"/>'
            for index in range(count)
        )

    def at(x, y):
        return f"{center + x * unit:.1f} {center + y * unit:.1f}"

    face = (
        f'<circle cx="{center}" cy="{center}" r="{62 * unit}" fill="{CREAM}"/>'
        f'<path d="M{at(-30, -14)} L{at(-12, -8)}" stroke="{NIGHT}" stroke-width="{9 * unit}" stroke-linecap="round"/>'
        f'<path d="M{at(30, -14)} L{at(12, -8)}" stroke="{NIGHT}" stroke-width="{9 * unit}" stroke-linecap="round"/>'
        f'<path d="M{at(-14, 14)} L{at(14, 14)} L{at(0, 30)} Z" fill="{NIGHT}" stroke="{NIGHT}" '
        f'stroke-width="{5 * unit}" stroke-linejoin="round"/>'
        f'<path d="M{at(0, 30)} L{at(0, 42)}" stroke="{NIGHT}" stroke-width="{6 * unit}" stroke-linecap="round"/>'
    )
    return ring(12, 80, 40, 23, EMBER, 15) + ring(12, 66, 38, 21, AMBER, 0) + face


def logo() -> str:
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256">{lion()}</svg>\n'


def hill(rng, base: float, height: float, color: str) -> str:
    phases = [(rng.uniform(0, math.tau), rng.uniform(0.6, 2.4)) for _ in range(3)]
    points = []
    for x in range(0, WIDTH + 1, 40):
        wave = sum(math.sin(x / WIDTH * math.tau * rate + phase) for phase, rate in phases) / 3
        points.append(f"{x},{base - wave * height:.0f}")
    return f'<polygon points="0,{HEIGHT} {" ".join(points)} {WIDTH},{HEIGHT}" fill="{color}"/>'


def acacia(x: float, y: float, scale: float, color: str) -> str:
    canopy = "".join(
        f'<ellipse cx="{cx}" cy="{cy}" rx="{rx}" ry="{ry}"/>'
        for cx, cy, rx, ry in ((-95, -300, 150, 30), (85, -330, 175, 34), (0, -365, 130, 28), (190, -285, 95, 20))
    )
    trunk = (
        '<path d="M-13 0 C-6 -110 -14 -160 -95 -292 L-80 -296 C-18 -205 0 -190 6 -165 '
        'C18 -205 50 -250 95 -325 L109 -319 C62 -225 26 -130 15 0 Z"/>'
        '<path d="M34 -200 C90 -240 140 -255 190 -285 L196 -276 C146 -240 96 -222 38 -180 Z"/>'
    )
    return f'<g transform="translate({x} {y}) scale({scale})" fill="{color}">{canopy}{trunk}</g>'


def wallpaper() -> str:
    rng = random.Random(26)
    stars = "".join(
        f'<circle cx="{rng.randrange(WIDTH)}" cy="{rng.randrange(900)}" r="{rng.choice((1.5, 2, 3))}" '
        f'fill="{CREAM}" opacity="{rng.uniform(0.15, 0.7):.2f}"/>'
        for _ in range(170)
    )
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {HEIGHT}">'
        '<defs><linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">'
        f'<stop offset="0" stop-color="{NIGHT}"/><stop offset=".38" stop-color="{DUSK}"/>'
        f'<stop offset=".62" stop-color="{EMBER}"/><stop offset=".78" stop-color="{AMBER}"/></linearGradient>'
        '<radialGradient id="glow"><stop offset="0" stop-color="#ffd98a" stop-opacity=".75"/>'
        '<stop offset="1" stop-color="#ffd98a" stop-opacity="0"/></radialGradient></defs>'
        f'<rect width="{WIDTH}" height="{HEIGHT}" fill="url(#sky)"/>{stars}'
        '<circle cx="2600" cy="1390" r="900" fill="url(#glow)"/>'
        f'<circle cx="2600" cy="1390" r="265" fill="{CREAM}"/>'
        + hill(rng, 1500, 70, "#8c3a34")
        + hill(rng, 1640, 60, "#5b2738")
        + acacia(2985, 1800, 1.15, "#341a2e")
        + hill(rng, 1780, 50, "#341a2e")
        + acacia(760, 1995, 2.1, NIGHT)
        + hill(rng, 1980, 35, NIGHT)
        + "</svg>\n"
    )


def main() -> None:
    target = Path(sys.argv[1])
    target.mkdir(parents=True, exist_ok=True)
    (target / "logo.svg").write_text(logo())
    (target / "wallpaper.svg").write_text(wallpaper())


if __name__ == "__main__":
    main()
