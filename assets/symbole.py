"""Symbole der Apps und Ordner: weiche Kacheln aus farbigem Glas mit weißem Zeichen.

Aufruf: python3 assets/symbole.py ZIELORDNER
Es entsteht ein vollständiges Symbolthema. Was darin fehlt, kommt von Breeze.
Nur Verläufe und Pfade, denn Filter und Masken kennt das SVG-Modul von Qt nicht.
"""

import sys
from pathlib import Path

from generate import bubble, letter

GLYPH = 'fill="none" stroke="#ffffff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"'
THICK = GLYPH.replace('width="2"', 'width="3"')
SOLID = 'fill="#ffffff"'

# Umriss der Kachel: ein Quadrat, dessen Seiten ohne Knick in die Rundung laufen
TILE = "M32 3 C54 3 61 10 61 32 C61 54 54 61 32 61 C10 61 3 54 3 32 C3 10 10 3 32 3 Z"
# Lichtschein auf der oberen Hälfte, folgt innen dem Umriss
SHINE = "M32 4.6 C52.6 4.6 59 10.8 59.4 29 C52 34.5 42 32 32 32 C22 32 12 34.5 4.6 29 C5 10.8 11.4 4.6 32 4.6 Z"

# Name: Farbe oben links, Farbe unten rechts, Zeichen im Raster von 24 Einheiten
APPS = {
    "system-file-manager": ("#6fdcff", "#2f6bff", f'<path {GLYPH} d="M3.5 8 V6.5 Q3.5 5 5 5 H8.6 Q9.4 5 10 5.6 L11.6 7.2 H19 Q20.5 7.2 20.5 8.7 V17.5 Q20.5 19 19 19 H5 Q3.5 19 3.5 17.5 Z M3.5 11 H20.5"/>'),
    "utilities-terminal": ("#4b5680", "#0c1022", f'<path {GLYPH} d="M5.5 7.5 L10 12 L5.5 16.5"/><path {GLYPH} style="stroke:#6fdcff" d="M12.5 17 H18.5"/>'),
    "plasmadiscover": ("#ff9ad5", "#8a4dff", f'<path {GLYPH} d="M5 8.5 H19 L18.2 18 Q18 20 16 20 H8 Q6 20 5.8 18 Z M8.5 8.5 Q8.5 4 12 4 Q15.5 4 15.5 8.5"/><path {GLYPH} d="M9 12.5 Q12 16 15 12.5"/>'),
    "systemsettings": ("#a9b7dc", "#46527c", f'<path {GLYPH} d="M4 7 H12 M17 7 H20 M4 17 H7 M12 17 H20"/><circle cx="14.5" cy="7" r="2.6" {GLYPH}/><circle cx="9.5" cy="17" r="2.6" {GLYPH}/><path {GLYPH} d="M4 12 H20" stroke-opacity="0.45"/>'),
    "applications-games": ("#c08bff", "#ff4f9a", f'<path {GLYPH} d="M8 7 H16 Q20.8 7 21.3 13 Q21.7 18 18.8 18 Q17.4 18 16.2 16.2 Q15.6 15.2 14.6 15.2 H9.4 Q8.4 15.2 7.8 16.2 Q6.6 18 5.2 18 Q2.3 18 2.7 13 Q3.2 7 8 7 Z M8.3 9.6 V12.8 M6.7 11.2 H9.9"/><circle cx="14.8" cy="12" r="1.1" {SOLID}/><circle cx="17" cy="10.2" r="1.1" {SOLID}/>'),
    "leonos": ("#3f58c8", "#0b1130", f'<g transform="translate(-0.9 -0.7) scale(1.06)">{letter("#ffffff")}{bubble()}</g>'),
    "leonos-claude": ("#ffb86b", "#ff4f6d", f'<path {GLYPH} d="M12 4 Q20.5 4 20.5 11 Q20.5 18 12 18 Q10.8 18 9.7 17.8 L5.6 20 L6 16.3 Q3.5 14.4 3.5 11 Q3.5 4 12 4 Z M8.6 8.8 L10.9 11.1 L8.6 13.4 M13 13.6 H15.8"/>'),
    "leonos-boost": ("#ffe06b", "#ff6a2b", f'<path {SOLID} stroke="#ffffff" stroke-width="1.4" stroke-linejoin="round" d="M13.6 3.5 L5.6 13.4 H11 L10.2 20.5 L18.4 10.4 H12.8 Z"/>'),
    "system-software-update": ("#6ff0c0", "#0a9fb4", f'<path {GLYPH} d="M19.5 10 A8 8 0 0 0 5.4 7.6 M4.5 14 A8 8 0 0 0 18.6 16.4 M5 3.8 V7.8 H9 M19 20.2 V16.2 H15"/>'),
    "leonos-apps": ("#7f8fd0", "#2a2f6e", "".join(f'<circle cx="{x}" cy="{y}" r="2.3" fill="{color}"/>' for (x, y), color in zip([(x, y) for y in (5.5, 12, 18.5) for x in (5.5, 12, 18.5)], ("#ffffff", "#9be8ff", "#ffffff", "#c9b5ff", "#ffffff", "#ffb3d9", "#ffffff", "#9be8ff", "#ffffff"), strict=True))),
    "kate": ("#7ff0e0", "#1c7fd6", f'<path {GLYPH} d="M15.5 4.8 L19.2 8.5 L9 18.7 L4.5 19.5 L5.3 15 Z M13 7.3 L16.7 11"/>'),
    "accessories-calculator": ("#ffd07a", "#ff7a3d", f'<path {GLYPH} d="M8 5 V11 M5 8 H11 M14 8 H20 M5.8 14.8 L10.2 19.2 M10.2 14.8 L5.8 19.2 M14 15.5 H20 M14 18.8 H20"/>'),
    "ark": ("#ffe08a", "#e08a2c", f'<path {GLYPH} d="M5 4.5 H19 V19.5 H5 Z M12 4.5 V6 M12 8.4 V9.4 M12 11.8 V12.4"/><rect x="10" y="13" width="4" height="4" rx="1.2" {GLYPH}/>'),
    "okular": ("#ff9a8a", "#e8315b", f'<path {GLYPH} d="M6 5.5 Q6 3.8 7.7 3.8 H14 L18.5 8.3 V18.5 Q18.5 20.2 16.8 20.2 H7.7 Q6 20.2 6 18.5 Z M13.8 4 V8.5 H18.3 M9.2 12.5 H15.2 M9.2 16 H13.2"/>'),
    "gwenview": ("#86d0ff", "#6a4bff", f'<path {GLYPH} d="M6 4.8 H18 Q20 4.8 20 6.8 V17.2 Q20 19.2 18 19.2 H6 Q4 19.2 4 17.2 V6.8 Q4 4.8 6 4.8 Z M4.3 16.5 L9 11.8 L13 15.8 L15.4 13.4 L19.6 17.4"/><circle cx="15.3" cy="9" r="1.5" {SOLID}/>'),
    "haruna": ("#ff8fd0", "#7a35e8", f'<path {SOLID} stroke="#ffffff" stroke-width="2.4" stroke-linejoin="round" d="M8.6 6.4 V17.6 L18 12 Z"/>'),
    "spectacle": ("#c6f27a", "#12a38c", f'<path {GLYPH} d="M8.2 7 L9.6 5 H14.4 L15.8 7 H18.5 Q20.5 7 20.5 9 V17 Q20.5 19 18.5 19 H5.5 Q3.5 19 3.5 17 V9 Q3.5 7 5.5 7 Z"/><circle cx="12" cy="12.8" r="3.3" {GLYPH}/>'),
    "utilities-system-monitor": ("#8df5b2", "#0f8f86", f'<path {GLYPH} d="M3.5 12.5 H7.5 L10 6 L14 18 L16.4 12.5 H20.5"/>'),
    "partitionmanager": ("#b9c6e6", "#4b5b8c", f'<circle cx="12" cy="12" r="8" {GLYPH}/><circle cx="12" cy="12" r="2.2" {GLYPH}/><path {GLYPH} d="M12 4 V9.8 M18.9 16 L13.9 13.1"/>'),
    "filelight": ("#ffc27a", "#d8417f", f'<path {THICK} d="M12 4.5 A7.5 7.5 0 0 1 18.5 15.7"/><path {THICK} stroke-opacity="0.6" d="M15.7 18.5 A7.5 7.5 0 0 1 4.5 12.5"/><circle cx="12" cy="12" r="2.4" {SOLID}/>'),
    "kdeconnect": ("#8fd8ff", "#2458e0", f'<path {GLYPH} d="M8.8 3.8 H15.2 Q17 3.8 17 5.6 V18.4 Q17 20.2 15.2 20.2 H8.8 Q7 20.2 7 18.4 V5.6 Q7 3.8 8.8 3.8 Z M11 17.2 H13"/>'),
    "timeshift": ("#9fe8d6", "#3368c9", f'<path {GLYPH} d="M4.5 7.5 A8.4 8.4 0 1 1 3.8 13.5 M4.2 3.6 V7.8 H8.4 M12 8 V12.4 L15 14.2"/>'),
    "calamares": ("#7fe0ff", "#7a4dff", f'<path {GLYPH} d="M12 4 V14.5 M7.5 10 L12 14.5 L16.5 10 M4.5 16 Q4.5 20 8 20 H16 Q19.5 20 19.5 16"/>'),
    "kwalletmanager": ("#d3a8ff", "#6236d9", f'<path {GLYPH} d="M5.5 6.5 H17 Q18.5 6.5 18.5 8 V9 M5.5 6.5 Q4 6.5 4 8 V17 Q4 19 6 19 H18 Q20 19 20 17 V11 Q20 9 18 9 H5.5 Q4 9 4 7.8"/><circle cx="16" cy="14" r="1.3" {SOLID}/>'),
    "preferences-security-firewall": ("#ff9d9d", "#c42a4b", f'<path {GLYPH} d="M12 3.8 L19 6.4 V11.5 Q19 17.4 12 20.4 Q5 17.4 5 11.5 V6.4 Z M9 11.8 L11.3 14.1 L15.3 9.8"/>'),
    "printer": ("#b8c4e0", "#56628c", f'<path {GLYPH} d="M7.5 8.5 V4.5 H16.5 V8.5 M7.5 17 H6 Q4 17 4 15 V10.5 Q4 8.5 6 8.5 H18 Q20 8.5 20 10.5 V15 Q20 17 18 17 H16.5 M7.5 14 H16.5 V20 H7.5 Z"/>'),
}  # fmt: skip

# Dieselben Kacheln unter den Namen, die andere Programme verwenden
APP_ALIASES = {
    "org.kde.dolphin": "system-file-manager",
    "dolphin": "system-file-manager",
    "org.kde.konsole": "utilities-terminal",
    "konsole": "utilities-terminal",
    "org.kde.discover": "plasmadiscover",
    "preferences-system": "systemsettings",
    "org.kde.kate": "kate",
    "kwrite": "kate",
    "accessories-text-editor": "kate",
    "kcalc": "accessories-calculator",
    "org.kde.plasma-systemmonitor": "utilities-system-monitor",
    "speedometer": "leonos-boost",
    "update-low": "system-software-update",
}

FOLDER = ("#8fe4ff", "#3f86ff")
# Zeichen auf dem Ordner, ebenfalls im Raster von 24 Einheiten
FOLDERS = {
    "folder": "",
    "folder-documents": f'<path {GLYPH} d="M6 7 H18 M6 12 H18 M6 17 H13"/>',
    "folder-download": f'<path {GLYPH} d="M12 5 V15 M7.5 10.8 L12 15.2 L16.5 10.8 M6 19 H18"/>',
    "folder-music": f'<path {GLYPH} d="M9.5 17 V6.5 L17.5 5 V15.5"/><circle cx="7.3" cy="17" r="2.3" {SOLID}/><circle cx="15.3" cy="15.5" r="2.3" {SOLID}/>',
    "folder-pictures": f'<path {GLYPH} d="M4.5 18 L10 10.5 L14 15.5 L16 13 L19.5 18 Z"/><circle cx="16" cy="8" r="1.7" {SOLID}/>',
    "folder-videos": f'<path {SOLID} stroke="#ffffff" stroke-width="2" stroke-linejoin="round" d="M8.5 6.5 V17.5 L17.5 12 Z"/>',
    "folder-desktop": f'<path {GLYPH} d="M5 6 H19 V15 H5 Z M12 15 V19 M8.5 19 H15.5"/>',
    "folder-publicshare": f'<circle cx="12" cy="8" r="3" {GLYPH}/><path {GLYPH} d="M5.5 18.5 Q6 13.5 12 13.5 Q18 13.5 18.5 18.5"/>',
    "folder-templates": f'<path {GLYPH} d="M5.5 5.5 H18.5 V18.5 H5.5 Z M5.5 10 H18.5 M10 10 V18.5"/>',
    "folder-games": f'<path {GLYPH} d="M12 6 V18 M6 12 H18"/>',
    "folder-network": f'<circle cx="12" cy="12" r="7" {GLYPH}/><path {GLYPH} d="M5 12 H19 M12 5 Q7.5 12 12 19 Q16.5 12 12 5"/>',
    "folder-cloud": f'<path {GLYPH} d="M7.5 17.5 Q4 17.5 4 14.4 Q4 11.4 7.2 11.3 Q8 7 12 7 Q16 7 16.8 11 Q20 11.2 20 14.3 Q20 17.5 16.8 17.5 Z"/>',
    "user-home": f'<path {GLYPH} d="M4.5 12 L12 5.5 L19.5 12 M7 10.5 V18.5 H17 V10.5"/>',
}  # fmt: skip
FOLDER_ALIASES = {
    "inode-directory": "folder",
    "folder-blue": "folder",
    "folder-open": "folder",
    "folder-text": "folder-documents",
    "folder-downloads": "folder-download",
    "folder-sound": "folder-music",
    "folder-image": "folder-pictures",
    "folder-images": "folder-pictures",
    "folder-picture": "folder-pictures",
    "folder-video": "folder-videos",
    "folder-public": "folder-publicshare",
    "folder-remote": "folder-network",
    "network-workgroup": "folder-network",
    "user-desktop": "folder-desktop",
    "folder-home": "user-home",
}


def svg(size: int, body: str) -> str:
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="0 0 {size} {size}">{body}</svg>\n'


def gradient(name: str, stops: list[tuple[float, str, float]], x2: float = 0, y2: float = 1) -> str:
    inner = "".join(f'<stop offset="{at}" stop-color="{color}" stop-opacity="{strength}"/>' for at, color, strength in stops)
    return f'<linearGradient id="{name}" x1="0" y1="0" x2="{x2}" y2="{y2}">{inner}</linearGradient>'


def light(top: float) -> str:
    """Verläufe für Lichtschein und helle Kante"""
    white = "#ffffff"
    return gradient("schein", [(0, white, top), (1, white, 0.04)]) + gradient("kante", [(0, white, 0.75), (0.4, white, 0.15), (1, white, 0.22)])


def glyph(body: str, x: float, y: float, scale: float) -> str:
    """Zeichen mit feinem Schatten darunter. Bringt es eigene Verläufe mit, entfällt der Schatten."""
    if not body or "<defs>" in body:
        return body and f'<g transform="translate({x} {y}) scale({scale})">{body}</g>'
    shadow = body.replace("#ffffff", "#0a0f24").replace("#6fdcff", "#0a0f24")
    return (
        f'<g transform="translate({x} {y + 1.2}) scale({scale})" opacity="0.28">{shadow}</g>'
        f'<g transform="translate({x} {y}) scale({scale})">{body}</g>'
    )


def app(first: str, second: str, body: str) -> str:
    fill = gradient("glas", [(0, first, 1), (1, second, 1)], x2=0.75)
    return svg(64, (
        f"<defs>{fill}{light(0.42)}</defs>"
        f'<path d="{TILE}" fill="url(#glas)"/><path d="{SHINE}" fill="url(#schein)"/>'
        f"{glyph(body, 14, 14, 1.5)}"
        f'<path d="{TILE}" transform="translate(0.75 0.75) scale(0.9766)" fill="none" stroke="url(#kante)" stroke-width="1.5"/>'
    ))  # fmt: skip


def folder(body: str) -> str:
    first, second = FOLDER
    back = "M5 18 Q5 11 12 11 H23 Q26 11 28 13 L31.5 16.5 H52 Q59 16.5 59 23.5 V44 H5 Z"
    front = "M4 30 Q4 23 11 23 H53 Q60 23 60 30 V46 Q60 55 51 55 H13 Q4 55 4 46 Z"
    shine = "M5.4 30 Q5.4 24.4 11 24.4 H53 Q58.6 24.4 58.6 30 V36 Q46 40 32 39 Q18 38 5.4 41 Z"
    colors = gradient("glas", [(0, first, 1), (1, second, 1)], x2=0.4) + gradient("rueck", [(0, "#4f9dff", 1), (1, "#2c4fd6", 1)])
    return svg(64, (
        f"<defs>{colors}{light(0.45)}</defs>"
        f'<path d="{back}" fill="url(#rueck)"/><path d="{front}" fill="url(#glas)"/><path d="{shine}" fill="url(#schein)"/>'
        f"{glyph(body, 21, 28, 0.92)}"
        f'<path d="{front}" transform="translate(0.75 0.75) scale(0.9766)" fill="none" stroke="url(#kante)" stroke-width="1.5"/>'
    ))  # fmt: skip


def trash(full: bool) -> str:
    papers = '<path d="M20 20 L26 8 L34 14 L40 7 L46 20 Z" fill="#ffffff" fill-opacity="0.85"/>' if full else ""
    can = "M13 20 H51 L47.6 50 Q46.8 57 40 57 H24 Q17.2 57 16.4 50 Z"
    colors = gradient("glas", [(0, "#cfd9f4", 0.95), (1, "#6474a6", 0.95)], x2=0.4)
    return svg(64, (
        f"<defs>{colors}{light(0.5)}</defs>{papers}"
        f'<path d="{can}" fill="url(#glas)"/><path d="{can}" fill="none" stroke="url(#kante)" stroke-width="1.5"/>'
        '<rect x="9" y="15" width="46" height="8" rx="4" fill="#e4eafb"/>'
        f'<path d="M25 31 L26.4 47 M32 31 V47 M39 31 L37.6 47" {THICK} stroke-opacity="0.8"/>'
    ))  # fmt: skip


THEME = """[Icon Theme]
Name=LeonOS
Comment=Apps und Ordner aus farbigem Glas
Inherits=breeze-dark,hicolor
Example=folder
FollowsColorScheme=true
Directories=apps/scalable,places/scalable

[apps/scalable]
Size=64
MinSize=16
MaxSize=1024
Context=Applications
Type=Scalable

[places/scalable]
Size=64
MinSize=16
MaxSize=1024
Context=Places
Type=Scalable
"""


def write(target: Path) -> None:
    apps, places = target / "apps/scalable", target / "places/scalable"
    apps.mkdir(parents=True, exist_ok=True)
    places.mkdir(parents=True, exist_ok=True)
    (target / "index.theme").write_text(THEME, encoding="utf-8")
    for name, parts in APPS.items():
        (apps / f"{name}.svg").write_text(app(*parts), encoding="utf-8")
    for name, body in FOLDERS.items():
        (places / f"{name}.svg").write_text(folder(body), encoding="utf-8")
    (places / "user-trash.svg").write_text(trash(full=False), encoding="utf-8")
    (places / "user-trash-full.svg").write_text(trash(full=True), encoding="utf-8")
    for folder_path, aliases in ((apps, APP_ALIASES), (places, FOLDER_ALIASES)):
        for alias, name in aliases.items():
            link = folder_path / f"{alias}.svg"
            link.unlink(missing_ok=True)
            link.symlink_to(f"{name}.svg")


if __name__ == "__main__":
    write(Path(sys.argv[1]))
