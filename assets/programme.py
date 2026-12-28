"""Rundes Glas für alle Programme: erzeugt je Farbwelt einen Stil für Kvantum.

Aufruf: python3 assets/programme.py ZIELORDNER
Kvantum malt damit jedes Qt- und KDE-Programm: Knöpfe und Felder als Kapseln, Menüs als Karten.
"""

import sys
from pathlib import Path

from farben import VISITED, WORLDS, World, mix
from glas import BLACK, WHITE, Look, Sheet, attributes

# Deckkraft der Fenster. Den Wert teilen sich Programme und Fensterrahmen, siehe rahmen/src/frame.cpp.
WINDOW_OPACITY = 0.97
MENU_OPACITY = 0.94
BASE_OPACITY = 0.55
MENU_CORNER, MENU_SHADOW = 10, 16
TIP_CORNER, TIP_SHADOW = 8, 12
# Eckenradius großer Flächen, etwa von Knöpfen mit Bild und Text untereinander
CORNER = 16

# Programme, deren Fenster undurchsichtig bleiben: Videos und eigene Zeichenflächen vertragen kein Glas.
OPAQUE = (
    "leonos-zentrale", "kaffeine", "kdenlive", "vlc", "smplayer", "mpv", "haruna", "dragon", "kamoso", "obs",
    "QtCreator", "VirtualBox", "VirtualBoxVM", "krita", "digikam", "lyx", "wireshark", "qemu",
)  # fmt: skip


def looks(world: World) -> dict[str, dict[str, Look]]:
    """Alle Flächen mit ihren Zuständen."""
    glass = Look((WHITE, 0.13), (WHITE, 0.06), (WHITE, 0.26), (WHITE, 0.09))
    hover = Look((WHITE, 0.21), (WHITE, 0.11), (WHITE, 0.38), (WHITE, 0.15))
    chosen = Look(
        (mix(world.selection, WHITE, 0.10), 0.95), (world.selection, 0.95), (mix(world.accent, WHITE, 0.35), 0.75), (world.accent, 0.35)
    )
    primary = Look((world.selection, 1), edge_top=(WHITE, 0.42), edge_bottom=(WHITE, 0.16), right=(mix(world.ramp[1], world.background, 0.45), 1))
    clear, raised = Look(), Look((WHITE, 0.12), (WHITE, 0.08), (WHITE, 0.20), (WHITE, 0.08))
    well = Look((BLACK, 0.34), (BLACK, 0.24), (WHITE, 0.10), (WHITE, 0.20))
    active_well = Look((BLACK, 0.40), (BLACK, 0.30), (world.accent, 0.95), (world.accent, 0.95), width=1.5)
    card = Look((WHITE, 0.055), (WHITE, 0.035), (WHITE, 0.14), (WHITE, 0.07))
    ring = Look(edge_top=(world.accent, 1), edge_bottom=(world.accent, 1), width=2)
    mark = Look((world.selection, 0.92), (world.selection, 0.80), (world.accent, 0.45), (world.accent, 0.25))
    flat = {"normal": clear, "focused": raised, "pressed": chosen, "toggled": chosen}
    return {
        "button": {"normal": glass, "focused": hover, "pressed": chosen, "toggled": chosen, "default": primary, "focus": ring},
        "tbutton": {**flat, "focus": ring},
        "tab": {**flat, "toggled": hover, "pressed": hover, "focus": ring},
        "lineedit": {"normal": well, "focused": active_well, "pressed": active_well, "toggled": active_well},
        "itemview": {"normal": clear, "focused": Look((WHITE, 0.09), (WHITE, 0.07)), "pressed": mark, "toggled": mark},
        "menuitem": {"normal": clear, "focused": mark, "pressed": mark, "toggled": mark},
        "menubaritem": {"normal": clear, "focused": raised, "pressed": raised, "toggled": raised},
        "header": {"normal": clear, "focused": Look((WHITE, 0.07), (WHITE, 0.07)), "pressed": raised, "toggled": raised},
        "group": {"normal": card},
        "tabframe": {"normal": card},
        "progress": {"normal": Look((BLACK, 0.4), (BLACK, 0.28), (WHITE, 0.08), (WHITE, 0.2))},
        "progress-pattern": {state: Look((world.ramp[0], share), right=(world.ramp[1], share)) for state, share in (("normal", 1), ("disabled", 0.4))},
        "slider": {
            "normal": Look((WHITE, 0.16), (WHITE, 0.16)),
            "toggled": Look((world.ramp[0], 1), right=(world.ramp[1], 1)),
            "focus": ring,
        },
    }


# Kleine Zeichen im Feld 12 × 12 als Linienzug
ARROWS = {
    "down": "M2.5 4.3 L6 7.8 L9.5 4.3",
    "up": "M2.5 7.7 L6 4.2 L9.5 7.7",
    "left": "M7.7 2.5 L4.2 6 L7.7 9.5",
    "right": "M4.3 2.5 L7.8 6 L4.3 9.5",
    "plus": "M6 2 V10 M2 6 H10",
    "minus": "M2 6 H10",
}
WINDOW_MARKS = {
    "close": "M3 3 L9 9 M9 3 L3 9",
    "maximize": "M3 3 H9 V9 H3 Z",
    "restore": "M3 5 H7 V9 H3 Z M5 5 V3 H9 V7 H7",
    "minimize": "M2.5 6 H9.5",
    "shade": ARROWS["up"],
    "menu": "M2.5 4 H9.5 M2.5 8 H9.5",
}


def stroke(path: str, color: str, opacity: float = 1, width: float = 1.5) -> str:
    line = 'stroke-linecap="round" stroke-linejoin="round"'
    return f'<path d="{path}" fill="none" stroke="{color}" stroke-opacity="{opacity:g}" stroke-width="{width:g}" {line}/>'


def add_marks(sheet: Sheet, world: World) -> None:
    tones = {"normal": (world.text, 0.85), "focused": (world.text, 1), "pressed": (world.text, 1), "toggled": (world.text, 1), "disabled": (world.muted, 0.5)}
    for state, (color, opacity) in tones.items():
        for name, path in ARROWS.items():
            sheet.part(f"arrow-{name}-{state}", 12, 12, stroke(path, color, opacity))
        disc = f'<circle cx="6" cy="6" r="6" {attributes((WHITE, 0.18))}/>' if state in ("focused", "pressed") else ""
        for name, path in WINDOW_MARKS.items():
            sheet.part(f"mdi-{name}-{state}", 12, 12, disc + stroke(path, color, opacity, 1.2))
        sheet.part(f"tab-close-{state}", 12, 12, disc + stroke(WINDOW_MARKS["close"], color, opacity * 0.9, 1.2))


def add_boxes(sheet: Sheet, world: World) -> None:
    """Kästchen und runde Auswahlpunkte im Feld 20 × 20."""
    ink = world.background
    empty = {"normal": ((BLACK, 0.32), (WHITE, 0.34)), "focused": ((WHITE, 0.14), (world.accent, 0.95)), "pressed": ((WHITE, 0.22), (world.accent, 1))}
    shapes = {
        "checkbox": ('<rect x="1.75" y="1.75" width="16.5" height="16.5" rx="6"', '<rect x="1" y="1" width="18" height="18" rx="6.5"'),
        "radio": ('<circle cx="10" cy="10" r="8.25"', '<circle cx="10" cy="10" r="9"'),
    }
    marks = {
        "checkbox-checked": stroke("M5.8 10.3 L8.8 13.2 L14.2 7.2", ink, 1, 2.2),
        "checkbox-tristate": stroke("M6 10 H14", ink, 1, 2.2),
        "radio-checked": f'<circle cx="10" cy="10" r="3.6" fill="{ink}"/>',
    }
    for state, (fill, edge) in empty.items():
        for name, (outline, _) in shapes.items():
            border = f'stroke="{edge[0]}" stroke-opacity="{edge[1]}" stroke-width="1.5"'
            sheet.part(f"{name}-{state}", 20, 20, f"{outline} {attributes(fill)} {border}/>")
        bright = 0.25 if state == "normal" else 0.5
        for name, inside in marks.items():
            tone = sheet.gradient([(0, (mix(world.accent, WHITE, bright), 1)), (1, (world.accent, 1))], (0, 20))
            sheet.part(f"{name}-{state}", 20, 20, f"{shapes[name.split('-')[0]][1]} {tone}/>{inside}")


def add_bubbles(sheet: Sheet, world: World) -> None:
    """Griff der Schieberegler: eine kleine Glaskugel, dazu die Fläche des Drehknopfs."""
    skin = [(0, (WHITE, 1)), (0.55, (mix(WHITE, world.accent, 0.22), 1)), (1, (mix(WHITE, world.accent, 0.55), 1))]
    ball = f'<circle cx="11" cy="11" r="8.5" {sheet.radial(skin, 9, 7, 13)} stroke="{world.background}" stroke-opacity="0.5"/>'
    for state, halo in {"normal": 0.0, "focused": 0.2, "pressed": 0.36}.items():
        sheet.part(f"slidercursor-{state}", 22, 22, f'<circle cx="11" cy="11" r="11" {attributes((world.accent, halo))}/>{ball}')
    sheet.part("slidercursor-disabled", 22, 22, f'<g opacity="0.45">{ball}</g>')
    sheet.part("dial-handle", 22, 22, ball)
    sheet.part("dial", 64, 64, f'<circle cx="32" cy="32" r="30" {attributes((WHITE, 0.09))} stroke="{WHITE}" stroke-opacity="0.22"/>')
    sheet.part("dial-notches", 64, 64, "")


def add_popups(sheet: Sheet, world: World) -> None:
    """Menüs und Hinweise mit weichem Schatten."""
    fill = (mix(world.surface, world.raised, 0.5), MENU_OPACITY)
    look = Look(fill, fill, (WHITE, 0.24), (WHITE, 0.10))
    for name, radius, depth in (("menu", MENU_CORNER, MENU_SHADOW), ("tooltip", TIP_CORNER, TIP_SHADOW)):
        sheet.panel(f"{name}-normal", look, radius)
        sheet.frame(f"{name}-shadow", look, radius, depth=depth)
        for side in ("top", "bottom", "left", "right"):
            # Sagt dem Stil, wie viel des Rands nur Schatten ist: Dort wird nichts weichgezeichnet.
            sheet.part(f"{name}-shadow-hint-{side}", *((8, depth) if side in ("top", "bottom") else (depth, 8)), "")


def theme_svg(world: World) -> str:
    sheet = Sheet()
    for name, states in looks(world).items():
        for state, look in states.items():
            sheet.panel(f"{name}-{state}", look, 6)
            sheet.panel(f"expand-{name}-{state}", look, CORNER)
    base = (world.background, BASE_OPACITY)
    view = Look(base, base, (WHITE, 0.10), (WHITE, 0.10))
    sheet.panel("common-normal", view, 6)
    sheet.panel("expand-common-normal", view, 12)
    add_marks(sheet, world)
    add_boxes(sheet, world)
    add_bubbles(sheet, world)
    add_popups(sheet, world)
    for state, share in (("normal", 0.26), ("focused", 0.44), ("pressed", 0.6)):
        sheet.panel(f"scrollbarslider-{state}", Look((WHITE, share), (WHITE, share)), 3, inset=3)
    window = (world.surface, WINDOW_OPACITY)
    sheet.part("window-normal", 8, 8, f'<rect width="8" height="8" {attributes(window)}/>')
    hair = f'<rect x="2" width="1" height="16" {attributes((WHITE, 0.13))}/>'
    sheet.part("toolbar-separator", 5, 16, hair)
    sheet.part("header-separator", 2, 16, f'<rect x="1" y="4" width="1" height="8" {attributes((WHITE, 0.16))}/>')
    sheet.part("menuitem-separator", 16, 9, f'<rect y="4" width="16" height="1" {attributes((WHITE, 0.12))}/>')
    sheet.part("toolbar-handle", 8, 16, f'<rect x="3" y="3" width="2" height="10" rx="1" {attributes((WHITE, 0.3))}/>')
    grip = "".join(f'<circle cx="{x}" cy="{y}" r="1" {attributes((WHITE, 0.35))}/>' for x, y in ((10, 10), (6, 10), (10, 6)))
    # Ein leeres Teil, sonst nimmt Kvantum die Ecke seines eigenen Stils.
    sheet.part("button-default-indicator", 8, 8, "")
    sheet.part("sizegrip-normal", 13, 13, grip)
    sheet.part("slider-tick-normal", 5, 1, f'<rect width="5" height="1" {attributes((WHITE, 0.4))}/>')
    return sheet.text()


def alpha(color: str, share: float) -> str:
    return f"{color}{round(share * 255):02x}"


def general(world: World) -> dict[str, dict[str, object]]:
    return {
        "%General": {
            "author": "Leon Tabasco", "comment": f"LeonOS {world.name}: rundes Glas", "respect_DE": True, "x11drag": "all",
            "alt_mnemonic": True, "left_tabs": True, "attach_active_tab": False, "embedded_tabs": False, "joined_inactive_tabs": False,
            "mirror_doc_tabs": False, "group_toolbar_buttons": False, "toolbar_item_spacing": 3, "toolbar_interior_spacing": 4,
            "spread_progressbar": True, "composite": True, "translucent_windows": True, "blurring": True,
            "popup_blurring": True, "menu_shadow_depth": MENU_SHADOW, "menu_blur_radius": MENU_CORNER - 1,
            "tooltip_shadow_depth": TIP_SHADOW, "tooltip_blur_radius": TIP_CORNER - 1,
            "spread_menuitems": False, "menu_separator_height": 9, "scroll_width": 12, "scroll_arrows": False, "scroll_min_extent": 48,
            "transient_scrollbar": False, "scrollbar_in_view": True, "slider_width": 6, "slider_handle_width": 22,
            "slider_handle_length": 22, "check_size": 20, "splitter_width": 6, "inline_spin_indicators": True,
            "combo_as_lineedit": True, "combo_menu": True, "groupbox_top_label": True, "layout_spacing": 6, "layout_margin": 9,
            "animate_states": True, "fill_rubberband": True, "remove_extra_frames": True, "dark_titlebar": True,
            "merge_menubar_with_toolbar": True, "tree_branch_line": False, "opaque": ",".join(OPAQUE),
        },
        "GeneralColors": {
            "window.color": alpha(world.surface, WINDOW_OPACITY), "base.color": alpha(world.background, BASE_OPACITY),
            "alt.base.color": alpha(WHITE, 0.03), "button.color": world.raised, "light.color": mix(world.raised, WHITE, 0.22),
            "mid.light.color": mix(world.raised, WHITE, 0.12), "dark.color": world.background, "mid.color": world.line,
            "highlight.color": world.selection, "inactive.highlight.color": mix(world.selection, world.surface, 0.35),
            "tooltip.base.color": world.raised, "text.color": world.text, "window.text.color": world.text,
            "button.text.color": world.text, "disabled.text.color": mix(world.muted, world.surface, 0.35),
            "tooltip.text.color": world.text, "highlight.text.color": world.text, "link.color": world.accent,
            "link.visited.color": VISITED, "progress.indicator.text.color": world.background,
        },
        "Hacks": {
            "transparent_dolphin_view": True, "transparent_ktitle_label": True, "transparent_menutitle": True, "blur_translucent": True,
            "respect_darkness": True, "normal_default_pushbutton": True, "transparent_arrow_button": True, "no_selection_tint": True,
            "disabled_icon_opacity": 50, "style_vertical_toolbars": False,
        },
    }  # fmt: skip


def widgets(world: World) -> dict[str, dict[str, object]]:
    """Maße und Teile der einzelnen Bedienelemente. Nicht Genanntes erbt vom normalen Knopf."""

    def frame(size: int, element: str = "", **more: object) -> dict[str, object]:
        sides = {f"frame.{side}": size for side in ("top", "bottom", "left", "right")}
        names = {"frame.element": element, "interior.element": element} if element else {}
        return {**sides, **names, **{key.replace("_", "."): value for key, value in more.items()}}

    def text(vertical: int, horizontal: int) -> dict[str, object]:
        return {"text.margin.top": vertical, "text.margin.bottom": vertical, "text.margin.left": horizontal, "text.margin.right": horizontal}

    colors = {f"text.{state}.color": world.text for state in ("normal", "focus", "press", "toggle")}
    quiet = {**colors, "text.normal.color": world.muted}
    sections: dict[str, dict[str, object]] = {
        "PanelButtonCommand": {
            "frame": True, "interior": True, **frame(4, "button"), "frame.expansion": 36, "focusFrame": True, "indicator.element": "arrow",
            "indicator.size": 11, **colors, "text.shadow": False, "text.margin": True, **text(4, 10), "text.iconspacing": 6,
            "min_height": 32, "min_width": "+0.4font",
        },
        # Oben und unten schmal: Die Statusleiste von Dolphin ist flacher als ein Knopf und schnitte die Schrift ab.
        "PanelButtonTool": {**frame(4, "tbutton"), **text(0, 5), "frame.top": 1, "frame.bottom": 1, "min_height": 30, "min_width": 30},
        "Dock": {"frame": False, "interior": False},
        "DockTitle": {"frame": False, "interior": False, "text.bold": True, "text.boldness": 2, "frame.expansion": 0},
        "IndicatorSpinBox": {**frame(4, "lineedit"), "min_height": 32},
        "RadioButton": {"frame": False, "interior.element": "radio", **text(2, 4), "min_height": 26},
        "CheckBox": {"frame": False, "interior.element": "checkbox", **text(2, 4), "min_height": 26},
        "Focus": {"frame": True, "interior": False, **frame(2, "button-focus"), "frame.expansion": 0},
        "GenericFrame": {"frame": True, "interior": False, **frame(4, "common"), "frame.expansion": 24, "focusFrame": False},
        "LineEdit": {**frame(4, "lineedit"), "focusFrame": False, **text(3, 8), "min_height": 32},
        "ComboBox": {**frame(4, "button"), "focusFrame": False, **text(3, 9)},
        "DropDownButton": {"indicator.element": "arrow-down"},
        "IndicatorArrow": {"indicator.element": "arrow", "indicator.size": 11},
        "ToolboxTab": {**colors, "text.boldness": 2},
        "Tab": {**frame(4, "tab"), "indicator.element": "tab", "indicator.size": 14, **quiet, **text(4, 12), "min_height": 34},
        "TabFrame": {**frame(8, "tabframe"), "frame.expansion": 0},
        "TabBarFrame": {"frame": False, "interior": False},
        "TreeExpander": {"frame": False, "interior": False, "indicator.size": 11, "indicator.element": "arrow"},
        "HeaderSection": {**frame(3, "header"), "frame.expansion": 0, **quiet, **text(4, 6), "focusFrame": False},
        "SizeGrip": {"indicator.element": "sizegrip"},
        "Toolbar": {"frame": False, "interior": False, **frame(4), "frame.expansion": 0, "indicator.element": "toolbar", "indicator.size": 5, "text.margin": False},
        "Slider": {**frame(3, "slider"), "frame.expansion": 6, "focusFrame": False},
        "SliderCursor": {"frame": False, "interior.element": "slidercursor"},
        "Progressbar": {**frame(3, "progress"), "frame.expansion": 8, "text.margin": False, "text.bold": True, "text.boldness": 2},
        "ProgressbarContents": {"frame": True, **frame(3, "progress-pattern"), "frame.expansion": 8},
        "ItemView": {**frame(4, "itemview"), "frame.expansion": 18, "focusFrame": False, **text(3, 4), "min_height": 28, "min_width": 0},
        "Splitter": {"frame": False, "interior": False, "indicator.size": 0},
        "Scrollbar": {"indicator.element": "arrow", "indicator.size": 11},
        "ScrollbarSlider": {"frame": True, **frame(6, "scrollbarslider"), "interior": True, "indicator.size": 0, "frame.expansion": 0},
        "ScrollbarGroove": {"frame": False, "interior": False},
        "Menu": {**frame(MENU_CORNER, "menu"), "frame.expansion": 0},
        "MenuItem": {**frame(4, "menuitem"), "indicator.element": "menuitem", "frame.expansion": 16, **text(3, 6), "min_height": 30, "focusFrame": False},
        "MenuBar": {"frame": False, "interior": False, "frame.expansion": 0, "text.normal.color": world.text},
        "MenuBarItem": {**frame(4, "menubaritem"), "frame.expansion": 28, **text(3, 7), "focusFrame": False},
        "TitleBar": {"frame": False, "interior": False, "indicator.size": 14, "indicator.element": "mdi", "text.bold": True, "frame.expansion": 0},
        "GroupBox": {**frame(8, "group"), "frame": True, "interior": True, "frame.expansion": 28, "text.bold": True, "text.boldness": 2, "focusFrame": False},
        "ToolTip": {**frame(TIP_CORNER, "tooltip"), "frame.expansion": 0, "interior": True, "focusFrame": False},
        "StatusBar": {"frame": False, "interior": False},
        "Window": {"interior": True, "interior.element": "window", "frame": False},
    }  # fmt: skip
    for name, section in sections.items():
        if name not in ("PanelButtonCommand", "Window", "SizeGrip"):
            section["inherits"] = "PanelButtonCommand"
    return sections


def theme_config(world: World) -> str:
    def written(value: object) -> str:
        return str(value).lower() if isinstance(value, bool) else str(value)

    lines = []
    for name, section in {**general(world), **widgets(world)}.items():
        lines += [f"[{name}]", *(f"{key}={written(value)}" for key, value in section.items()), ""]
    return "\n".join(lines)


def write(target: Path) -> None:
    for world in WORLDS:
        folder = target / world.key
        folder.mkdir(parents=True, exist_ok=True)
        (folder / f"{world.key}.svg").write_text(theme_svg(world), encoding="utf-8")
        (folder / f"{world.key}.kvconfig").write_text(theme_config(world), encoding="utf-8")


if __name__ == "__main__":
    write(Path(sys.argv[1]))
