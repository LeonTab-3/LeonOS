"""Rendert die Hintergründe von LeonOS mit Blender: schwebende Glasblasen in farbigem Licht.

Aufruf: python3 assets/blasen.py FARBWELT ZIEL.png [BREITE] [STRAHLEN]
Braucht das Python-Paket bpy. Die fertigen Bilder liegen in assets/bilder, der Bau rendert nicht neu.
"""

import math
import sys

import bpy
from mathutils import Vector

# Je Farbwelt: Raumlicht, dann drei Leuchtflächen (links oben, rechts, unten)
WORLDS = {
    "aurora": ((0.004, 0.007, 0.018), (0.02, 0.38, 1.0), (0.32, 0.10, 1.0), (1.0, 0.12, 0.42)),
    "blut": ((0.012, 0.003, 0.004), (1.0, 0.05, 0.08), (1.0, 0.22, 0.05), (0.75, 0.0, 0.16)),
    "phosphor": ((0.002, 0.010, 0.007), (0.05, 1.0, 0.45), (0.0, 0.65, 0.75), (0.55, 1.0, 0.15)),
    "mono": ((0.006, 0.006, 0.007), (0.75, 0.82, 1.0), (1.0, 0.97, 0.92), (0.6, 0.62, 0.7)),
}
# Mittelpunkt (x, Tiefe, z), Halbmesser in Metern und Anteil der Glaswand, null heißt voll
BUBBLES = [
    ((-6.0, 1.8, 2.7), 2.6, 0.05),
    ((6.0, 0.8, -2.0), 2.9, 0.045),
    ((3.15, -0.9, -0.1), 0.72, 0.09),
    ((1.7, 5.0, 4.1), 1.6, 0.06),
    ((-3.9, -0.2, -3.5), 1.35, 0.07),
    ((-2.35, -1.0, -2.6), 0.42, 0),
    ((-1.5, 2.6, 1.1), 0.8, 0.09),
    ((7.2, -0.6, 3.0), 1.05, 0.08),
    ((-7.4, -0.8, -0.9), 0.55, 0),
    ((0.95, -1.6, -2.3), 0.3, 0),
    ((-3.75, -1.8, 0.2), 0.27, 0),
    ((3.4, -1.5, 2.8), 0.36, 0),
    ((-0.3, 0.5, 3.1), 0.3, 0),
    ((2.35, -2.0, 0.85), 0.17, 0),
    ((-0.9, -1.2, -0.9), 0.14, 0),
]


def node_input(node, name, value):
    if name in node.inputs:
        node.inputs[name].default_value = value


def glass(thickness: float):
    """Klares Glas mit hauchdünner Haut, die wie eine Seifenblase schillert."""
    material = bpy.data.materials.new("Glas")
    material.use_nodes = True
    shader = material.node_tree.nodes["Principled BSDF"]
    node_input(shader, "Base Color", (1, 1, 1, 1))
    node_input(shader, "Transmission Weight", 1.0)
    node_input(shader, "Roughness", 0.0)
    node_input(shader, "IOR", 1.32)
    node_input(shader, "Thin Film Thickness", thickness)
    node_input(shader, "Thin Film IOR", 1.7)
    return material


def softbox(location, target, size, color, strength):
    """Leuchtfläche, die zum Rand hin ausläuft. So bekommt das Glas weiche Spiegelungen statt harter Flecken."""
    bpy.ops.mesh.primitive_plane_add(size=1, location=location)
    plane = bpy.context.object
    plane.scale = (*size, 1)
    plane.rotation_euler = (Vector(target) - Vector(location)).to_track_quat("Z", "Y").to_euler()
    plane.visible_camera = False
    material = bpy.data.materials.new("Licht")
    material.use_nodes = True
    tree = material.node_tree
    tree.nodes.clear()
    place = tree.nodes.new("ShaderNodeTexCoord")
    shift = tree.nodes.new("ShaderNodeVectorMath")
    shift.operation = "SUBTRACT"
    shift.inputs[1].default_value = (0.5, 0.5, 0)
    # Eine Fläche hat keine Dicke, ihre dritte Koordinate darf nicht mitzählen.
    flat = tree.nodes.new("ShaderNodeVectorMath")
    flat.operation = "MULTIPLY"
    flat.inputs[1].default_value = (1, 1, 0)
    length = tree.nodes.new("ShaderNodeVectorMath")
    length.operation = "LENGTH"
    fall = tree.nodes.new("ShaderNodeMapRange")
    fall.interpolation_type = "SMOOTHSTEP"
    for index, value in enumerate((0.05, 0.5, strength, 0), start=1):
        fall.inputs[index].default_value = value
    glow = tree.nodes.new("ShaderNodeEmission")
    glow.inputs["Color"].default_value = (*color, 1)
    out = tree.nodes.new("ShaderNodeOutputMaterial")
    tree.links.new(place.outputs["Generated"], shift.inputs[0])
    tree.links.new(shift.outputs[0], flat.inputs[0])
    tree.links.new(flat.outputs[0], length.inputs[0])
    tree.links.new(length.outputs["Value"], fall.inputs[0])
    tree.links.new(fall.outputs[0], glow.inputs["Strength"])
    tree.links.new(glow.outputs[0], out.inputs["Surface"])
    plane.data.materials.append(material)


def bubble(location, radius: float, wall: float, material) -> None:
    """Kugel aus Glas. Mit wall über null ist sie hohl, die Wand misst diesen Anteil des Halbmessers."""
    for size in (radius, radius * (1 - wall))[: 2 if wall else 1]:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=128, ring_count=64, radius=size, location=location)
        ball = bpy.context.object
        if size != radius:
            ball.data.flip_normals()
        bpy.ops.object.shade_smooth()
        ball.modifiers.new("Rund", "SUBSURF").render_levels = 2
        ball.data.materials.append(material)


def backdrop(room, first, second, third):
    """Weiche Farbwolken weit hinter den Blasen. Das Glas bricht sie zu Bögen."""
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 14, 0), rotation=(math.pi / 2, 0, 0))
    wall = bpy.context.object
    wall.scale = (46, 27, 1)
    material = bpy.data.materials.new("Himmel")
    material.use_nodes = True
    tree = material.node_tree
    tree.nodes.clear()
    place = tree.nodes.new("ShaderNodeTexCoord")
    total = None
    clouds = [((0.26, 0.74), 0.30, first, 1.5), ((0.80, 0.44), 0.32, second, 1.7), ((0.55, 0.12), 0.24, third, 1.0)]
    for (x, y), reach, color, strength in clouds:
        shift = tree.nodes.new("ShaderNodeVectorMath")
        shift.operation = "SUBTRACT"
        shift.inputs[1].default_value = (x, y, 0)
        stretch = tree.nodes.new("ShaderNodeVectorMath")
        stretch.operation = "MULTIPLY"
        stretch.inputs[1].default_value = (1.7, 1, 0)
        length = tree.nodes.new("ShaderNodeVectorMath")
        length.operation = "LENGTH"
        fall = tree.nodes.new("ShaderNodeMapRange")
        fall.interpolation_type = "SMOOTHERSTEP"
        for index, value in enumerate((0, reach * 1.7, 1, 0), start=1):
            fall.inputs[index].default_value = value
        tint = tree.nodes.new("ShaderNodeVectorMath")
        tint.operation = "SCALE"
        tint.inputs[0].default_value = [part * strength * 0.075 for part in color]
        tree.links.new(place.outputs["Generated"], shift.inputs[0])
        tree.links.new(shift.outputs[0], stretch.inputs[0])
        tree.links.new(stretch.outputs[0], length.inputs[0])
        tree.links.new(length.outputs["Value"], fall.inputs[0])
        tree.links.new(fall.outputs[0], tint.inputs["Scale"])
        if total:
            add = tree.nodes.new("ShaderNodeVectorMath")
            tree.links.new(total, add.inputs[0])
            tree.links.new(tint.outputs[0], add.inputs[1])
            total = add.outputs[0]
        else:
            total = tint.outputs[0]
    base = tree.nodes.new("ShaderNodeVectorMath")
    base.inputs[1].default_value = room
    glow = tree.nodes.new("ShaderNodeEmission")
    out = tree.nodes.new("ShaderNodeOutputMaterial")
    tree.links.new(total, base.inputs[0])
    tree.links.new(base.outputs[0], glow.inputs["Color"])
    tree.links.new(glow.outputs[0], out.inputs["Surface"])
    wall.data.materials.append(material)


def build(world: str) -> None:
    room, first, second, third = WORLDS[world]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new("Raum")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (*room, 1)
    backdrop(room, first, second, third)
    for number, (location, radius, wall) in enumerate(BUBBLES):
        bubble(location, radius, wall, glass(330 + 47 * (number % 5)))
    softbox((-8, -5, 7), (-2, 1, 0), (11, 5), first, 13)
    softbox((12, -4, 3), (4, 1, 0), (5, 13), second, 13)
    softbox((1, -6, -9), (0, 1, 0), (16, 4), third, 9)
    softbox((-1, 1, 10), (0, 1, 0), (18, 1.6), (0.8, 0.9, 1), 9)

    camera = bpy.data.cameras.new("Kamera")
    camera.lens, camera.sensor_width = 40, 36
    camera.dof.use_dof, camera.dof.focus_distance, camera.dof.aperture_fstop = True, 15.0, 0.55
    eye = bpy.data.objects.new("Kamera", camera)
    eye.location, eye.rotation_euler = (0, -15, 0), (math.pi / 2, 0, 0)
    bpy.context.collection.objects.link(eye)
    scene.camera = eye


def render(target: str, width: int, samples: int) -> None:
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = scene.cycles.transmission_bounces = 14
    scene.cycles.caustics_refractive = scene.cycles.caustics_reflective = False
    scene.render.resolution_x, scene.render.resolution_y = width, width * 9 // 16
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_depth = "16"
    scene.render.filepath = target
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    build(sys.argv[1])
    render(sys.argv[2], *(int(value) for value in (*sys.argv[3:5], *("3840", "160")[len(sys.argv[3:5]) :])))
