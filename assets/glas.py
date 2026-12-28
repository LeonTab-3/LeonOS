"""Glasflächen als SVG: gemeinsames Werkzeug für die Stile von Programmen und Leiste.

Jede Fläche besteht aus neun Teilen. Die Ecken behalten ihre Form, der Rest wird gedehnt.
"""

from dataclasses import dataclass

from farben import mix

WHITE, BLACK = "#ffffff", "#000000"


@dataclass(frozen=True)
class Look:
    """Aussehen einer Fläche. Füllung und Rand sind Paare aus Farbe und Deckkraft."""

    top: tuple[str, float] = (WHITE, 0)
    bottom: tuple[str, float] = (WHITE, 0)
    edge_top: tuple[str, float] = (WHITE, 0)
    edge_bottom: tuple[str, float] = (WHITE, 0)
    # Rechte Seite bei Flächen, deren Farbe von links nach rechts wechselt
    right: tuple[str, float] | None = None
    width: float = 1

    @property
    def middle(self) -> tuple[str, float]:
        return halfway(self.top, self.bottom)

    @property
    def edge_middle(self) -> tuple[str, float]:
        return halfway(self.edge_top, self.edge_bottom)


def halfway(first: tuple[str, float], second: tuple[str, float]) -> tuple[str, float]:
    return mix(first[0], second[0], 0.5), (first[1] + second[1]) / 2


def attributes(paint: tuple[str, float]) -> str:
    return f'fill="{paint[0]}" fill-opacity="{paint[1]:.3g}"'


class Sheet:
    """Sammelt die Teile einer SVG-Datei. Jeder Verlauf bekommt eine eigene Nummer."""

    def __init__(self) -> None:
        self._parts: list[str] = []
        self._gradients = 0

    def text(self) -> str:
        return '<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64">\n' + "\n".join(self._parts) + "\n</svg>\n"

    def part(self, name: str, width: float, height: float, body: str) -> None:
        # Das unsichtbare Rechteck gibt dem Teil seine volle Größe, auch wenn er nicht bis zum Rand malt.
        frame = f'<rect width="{width:g}" height="{height:g}" fill="{BLACK}" fill-opacity="0"/>'
        self._parts.append(f'<g id="{name}">{frame}{body}</g>')

    def gradient(self, stops: list[tuple[float, tuple[str, float]]], end: tuple[float, float]) -> str:
        """Gerader Verlauf vom Nullpunkt bis end. Ist er überall gleich, genügt die Farbe selbst."""
        if len({paint for _, paint in stops}) == 1:
            return attributes(stops[0][1])
        self._gradients += 1
        name = f"verlauf{self._gradients}"
        inner = "".join(f'<stop offset="{at:g}" stop-color="{c}" stop-opacity="{o:.3g}"/>' for at, (c, o) in stops)
        size = f'x1="0" y1="0" x2="{end[0]:g}" y2="{end[1]:g}"'
        self._parts.append(f'<linearGradient id="{name}" gradientUnits="userSpaceOnUse" {size}>{inner}</linearGradient>')
        return f'fill="url(#{name})"'

    def radial(self, stops: list[tuple[float, tuple[str, float]]], x: float, y: float, radius: float) -> str:
        self._gradients += 1
        name = f"verlauf{self._gradients}"
        inner = "".join(f'<stop offset="{at:g}" stop-color="{c}" stop-opacity="{o:.3g}"/>' for at, (c, o) in stops)
        size = f'cx="{x:g}" cy="{y:g}" r="{radius:g}"'
        self._parts.append(f'<radialGradient id="{name}" gradientUnits="userSpaceOnUse" {size}>{inner}</radialGradient>')
        return f'fill="url(#{name})"'

    def replace(self, name: str, width: float, height: float, body: str) -> None:
        self._parts = [part for part in self._parts if not part.startswith(f'<g id="{name}">')]
        self.part(name, width, height, body)

    def panel(
        self,
        name: str,
        look: Look,
        radius: float,
        inset: float = 0,
        center: str = "",
        glow: tuple[tuple[str, float], float] | None = None,
    ) -> None:
        """Runde Fläche aus neun Teilen. inset lässt außen Luft, center nennt das Mittelstück anders.

        glow setzt an den unteren Rand einen Leuchtstrich: Farbe und halbe Länge als Anteil der Seite.
        """
        middle = self.gradient([(0, look.top), (1, look.right)], (8, 0)) if look.right else attributes(look.middle)
        self.part(center or name or "center", 8, 8, f'<rect width="8" height="8" {middle}/>')
        self.frame(name, look, radius, inset)
        if glow:
            outer = radius + inset
            tone, reach = glow
            clear = (tone[0], 0)
            stops = [(0.5 - reach - 0.02, clear), (0.5 - reach, tone), (0.5 + reach, tone), (0.5 + reach + 0.02, clear)]
            stroke = f'<rect y="{outer - 3.5:g}" width="8" height="2.5" {self.gradient(stops, (8, 0))}/>'
            self.replace(f"{name}-bottom", 8, outer, self._side(look, "bottom", radius, inset, False) + stroke)

    def frame(self, name: str, look: Look, radius: float, inset: float = 0, depth: float = 0) -> None:
        """Nur die acht Randteile. depth schafft zusätzlich Platz für einen Schatten."""
        outer = radius + inset + depth
        lead = f"{name}-" if name else ""
        for side in ("topleft", "topright", "bottomleft", "bottomright"):
            self.part(f"{lead}{side}", outer, outer, self._corner(look, side, radius, inset + depth, depth > 0))
        for side in ("top", "bottom", "left", "right"):
            size = (8, outer) if side in ("top", "bottom") else (outer, 8)
            self.part(f"{lead}{side}", *size, self._side(look, side, radius, inset + depth, depth > 0))

    def _corner(self, look: Look, side: str, radius: float, gap: float, shaded: bool) -> str:
        """Alle Ecken entstehen links oben und werden gespiegelt. Der Verlauf folgt der wahren Lage."""
        outer, inner = radius + gap, radius - look.width
        flip_x, flip_y = "right" in side, "bottom" in side
        fill = self._upright_fill(look, side, radius, gap)
        edge = attributes(halfway(look.edge_top, look.edge_middle) if not flip_y else halfway(look.edge_middle, look.edge_bottom))
        body = ""
        if shaded:
            body += f'<path d="M0 0 H{outer:g} V{gap:g} A{radius:g} {radius:g} 0 0 0 {gap:g} {outer:g} H0 Z" {self._shade(outer, radius)}/>'
        body += f'<path d="M{gap:g} {outer:g} A{radius:g} {radius:g} 0 0 1 {outer:g} {gap:g} V{outer:g} Z" {fill}/>'
        body += (
            f'<path d="M{gap:g} {outer:g} A{radius:g} {radius:g} 0 0 1 {outer:g} {gap:g} v{look.width:g} '
            f'A{inner:g} {inner:g} 0 0 0 {gap + look.width:g} {outer:g} Z" {edge}/>'
        )
        if not (flip_x or flip_y):
            return body
        move = f"translate({outer if flip_x else 0:g} {outer if flip_y else 0:g}) scale({-1 if flip_x else 1} {-1 if flip_y else 1})"
        return f'<g transform="{move}">{body}</g>'

    def _upright_fill(self, look: Look, side: str, radius: float, gap: float) -> str:
        if look.right:
            return attributes(look.right if "right" in side else look.top)
        first = look.bottom if "bottom" in side else look.top
        end = gap + radius
        return self.gradient([(gap / end, first), (1, look.middle)], (0, end))

    def _side(self, look: Look, side: str, radius: float, gap: float, shaded: bool) -> str:
        outer, width = radius + gap, look.width
        if side in ("left", "right"):
            fill = attributes(look.middle if not look.right else look.right if side == "right" else look.top)
            edge = attributes(look.edge_middle)
            body = f'<rect x="{gap:g}" width="{radius:g}" height="8" {fill}/><rect x="{gap:g}" width="{width:g}" height="8" {edge}/>'
            if shaded:
                body = f'<rect width="{gap:g}" height="8" {self._shade(outer, radius, (outer, 0))}/>' + body
            return body if side == "left" else f'<g transform="translate({outer:g} 0) scale(-1 1)">{body}</g>'
        if look.right:
            fill = self.gradient([(0, look.top), (1, look.right)], (8, 0))
        else:
            fill = self._upright_fill(look, side, radius, gap)
        edge = attributes(look.edge_top if side == "top" else look.edge_bottom)
        body = f'<rect y="{gap:g}" width="8" height="{radius:g}" {fill}/><rect y="{gap:g}" width="8" height="{width:g}" {edge}/>'
        if shaded:
            body = f'<rect width="8" height="{gap:g}" {self._shade(outer, radius, (0, outer))}/>' + body
        return body if side == "top" else f'<g transform="translate(0 {outer:g}) scale(1 -1)">{body}</g>'

    def _shade(self, outer: float, radius: float, end: tuple[float, float] | None = None) -> str:
        """Weicher Schatten, der außen am Rand des Teils verschwindet."""
        steps = [(share, (BLACK, 0.34 * (1 - share) ** 2)) for share in (0, 0.25, 0.5, 0.75, 1)]
        start = radius / outer
        away = [(start + (1 - start) * share, paint) for share, paint in steps]
        if end is None:
            return self.radial(away, outer, outer, outer)
        return self.gradient([(1 - at, paint) for at, paint in reversed(away)], end)
