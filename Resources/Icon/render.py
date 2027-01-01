"""Build the editable PlayableUIKit icon in Blender and render it with Cycles."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

out = Path(__file__).resolve().parent
size, samples = map(int, sys.argv[sys.argv.index("--") + 1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
width, height, radius, gap = 4.0, 0.56, 0.65, 0.46
pitch, travel = 0.89, 2.64
settings = (0.32, 0.70)
base_height = .90
top = base_height * 2 + height + gap
angle = math.asin(118 / 194)


def material(name, color, metal, rough, grain=0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    mat.diffuse_color = (*color, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    if grain:
        noise, bump = nodes.new("ShaderNodeTexNoise"), nodes.new("ShaderNodeBump")
        noise.inputs["Scale"].default_value = 110
        bump.inputs["Strength"].default_value = grain
        bump.inputs["Distance"].default_value = .003
        links.new(nodes.new("ShaderNodeNewGeometry").outputs["Position"], noise.inputs["Vector"])
        links.new(noise.outputs["Fac"], bump.inputs["Height"])
        links.new(bump.outputs["Normal"], shader.inputs["Normal"])
    return mat


metal = material("Graphite", (.025, .033, .041), .50, .39, .12)
silver = material("Satin aluminium", (.64, .67, .72), .68, .32, .09)
cap = material("Polished aluminium", (.48, .49, .50), .72, .29, .14)
def linear(rgb):
    return tuple(((v / 255 + .055) / 1.055) ** 2.4 if v > 10 else v / 3294.6
                 for v in bytes.fromhex(rgb))


accent = linear("FFC100")
mute = material("Accent yellow", accent, .12, .32)
mute.diffuse_color = (*linear("FFCC00"), 1)
# Keep the shaded base vivid at icon size without casting yellow light on the metal.
base_shader = mute.node_tree.nodes["Principled BSDF"]
base_shader.inputs["Emission Color"].default_value = (*accent, 1)
camera_ray = mute.node_tree.nodes.new("ShaderNodeLightPath").outputs["Is Camera Ray"]
gain = mute.node_tree.nodes.new("ShaderNodeMath")
gain.operation = "MULTIPLY"
gain.inputs[1].default_value = .53
mute.node_tree.links.new(camera_ray, gain.inputs[0])
mute.node_tree.links.new(gain.outputs[0], base_shader.inputs["Emission Strength"])
dark = material("Track", (.004, .005, .006), .12, .48)
screw = material("Black steel", (.029, .028, .028), .72, .25)
line = material("Indicator", (.92, .005, .001), .12, .2)
surface = line.node_tree.nodes.get("Principled BSDF")
surface.inputs["Emission Color"].default_value = (1, .003, .001, 1)
surface.inputs["Emission Strength"].default_value = .6


def plate(name, x, y, z, w, d, h, r, mat=None):
    points = []
    for corner, (u, v) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for i in range(33):
            a = (corner + i / 32) * math.pi / 2
            points.append((u * (w / 2 - r) + r * math.cos(a), v * (d / 2 - r) + r * math.sin(a)))
    n = len(points)
    verts = [(a, b, c) for c in (-h / 2, h / 2) for a, b in points]
    faces = [tuple(reversed(range(n))), tuple(range(n, 2 * n))]
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, j + n, i + n))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    obj.location = (x, y, z)
    if mat:
        mesh.materials.append(mat)
    return obj


def finish(obj, edge):
    for poly in obj.data.polygons:
        poly.use_smooth = True
    bevel = obj.modifiers.new("Edge radius", "BEVEL")
    bevel.width, bevel.segments, bevel.limit_method = edge, 6, "ANGLE"
    bevel.use_clamp_overlap = False
    obj.modifiers.new("Surface normals", "WEIGHTED_NORMAL").keep_sharp = True
    return obj


def cylinder(name, x, y, z, r, h, sides=96, mat=None):
    bpy.ops.mesh.primitive_cylinder_add(vertices=sides, radius=r, depth=h, location=(x, y, z))
    obj = bpy.context.object
    obj.name = name
    if mat:
        obj.data.materials.append(mat)
    return obj


def inset(obj, cutter):
    mod = obj.modifiers.new("Recess", "BOOLEAN")
    mod.operation, mod.object = "DIFFERENCE", cutter
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.data.objects.remove(cutter, do_unlink=True)


finish(plate("Base", 0, 0, base_height / 2, width, width, base_height, radius, mute), .048)
middle = plate("Middle", 0, 0, base_height * 1.5, width, width, base_height, radius, silver)
deck = plate("Console", 0, 0, top - height / 2, width, width, height, radius, metal)
for i, level in enumerate(settings):
    x = (i - 1) * pitch
    y = (level - .5) * travel
    inset(deck, plate("Slot", x, 0, top, .21, travel + .21, .46, .104))
    finish(plate(f"Track {i+1}", x, 0, top - .135, .209, travel + .209, .15, .104, dark), .009)
    knob = finish(plate(f"Fader {i+1}", x, y, top + .111, .55, .46, .208, .078, cap), .039)
    mark = finish(plate(f"Mark {i+1}", 0, 0, .104, .444, .029, .004, .012, line), .0015)
    mark.parent = knob
    knob["level"] = level


def meter_lens(name, rgb):
    color = linear(rgb)
    lens = material(name, tuple(v * .22 for v in color), .12, .24)
    shader = lens.node_tree.nodes["Principled BSDF"]
    nodes, links = lens.node_tree.nodes, lens.node_tree.links
    distance = nodes.new("ShaderNodeVectorMath")
    distance.operation = "DISTANCE"
    distance.inputs[1].default_value = (.5, .5, 1)
    links.new(nodes.new("ShaderNodeTexCoord").outputs["Generated"], distance.inputs[0])
    glow = nodes.new("ShaderNodeValToRGB")
    center, edge = glow.color_ramp.elements
    center.color = (*(v + .65 * (1 - v) for v in color), 1)
    edge.position, edge.color = .33, (*color, 1)
    links.new(distance.outputs["Value"], glow.inputs["Fac"])
    links.new(glow.outputs["Color"], shader.inputs["Emission Color"])
    shader.inputs["Emission Strength"].default_value = 1.06
    return lens


# One channel of the upright player's seven-lamp meter, lit through amber.
low = meter_lens("Signal", "86F562")
limit = meter_lens("Limit", "FFAF01")
off = material("Unlit lens", linear("222222"), .12, .48)
lamps = [low] * 5 + [limit, off]
step = travel / (len(lamps) - 1)
lamp_radius = step * .30
for index, lens in enumerate(lamps):
    y = index * step - travel / 2
    inset(deck, cylinder("Lamp seat", pitch, y, top, lamp_radius, .22))
    finish(cylinder(f"LED {index+1:02}", pitch, y, top - .045,
                    lamp_radius - .004, .078, mat=lens), .012)

for x in (-1.52, 1.52):
    for y in (-1.52, 1.52):
        # Blind mounting holes share the socket screws' axes.
        inset(middle, cylinder("Mounting bore", x, y, 2 * base_height - .25, .085, .60))
        inset(deck, cylinder("Seat", x, y, top, .159, .25))
        cylinder("Washer", x, y, top - .068, .158, .07, mat=dark)
        bolt = cylinder("Socket screw", x, y, top - .03, .138, .064, mat=screw)
        inset(bolt, cylinder("Hex", x, y, top, .069, .084, 6))
        finish(bolt, .009)
finish(middle, .045)
finish(deck, .022)

target = Vector((0, 0, top / 2))
def place(name, data, right, back, up):
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    obj.location = target + Vector(((right - back) / math.sqrt(2), (right + back) / math.sqrt(2), up))
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()
    return obj


def light(name, pos, dimensions, power):
    data = bpy.data.lights.new(name, "AREA")
    data.shape, data.size, data.size_y = "RECTANGLE", *dimensions
    data.energy = power
    place(name, data, *pos)


light("Key", (-8, -5, 9), (6, 8), 1120)
light("Softbox", (1, 4, 10), (7, 5), 230)
light("Rim", (-1, 8, 4.5), (9, 2), 130)
light("Fill", (8, -5, 4), (4, 7), 87)
scene.world = bpy.data.worlds.new("Studio")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = .46
scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (.86, .89, .96, 1)
camera = bpy.data.cameras.new("Orthographic")
camera.type, camera.ortho_scale = "ORTHO", 5.85
scene.camera = place("Camera", camera, 0, -12 * math.cos(angle), 12 * math.sin(angle))
scene.render.engine = "CYCLES"
scene.cycles.samples = samples
scene.cycles.use_denoising = True
scene.render.threads_mode, scene.render.threads = "FIXED", 2
scene.render.film_transparent = True
scene.render.use_stamp_filename = False
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"
scene.render.resolution_x = scene.render.resolution_y = size
scene.view_settings.view_transform = "Standard"
scene.render.filepath = f"//PNG/PlayableUIKit-{size}.png"
bpy.ops.object.select_all(action="DESELECT")
for area in bpy.context.screen.areas:
    if area.type == "VIEW_3D":
        area.spaces.active.region_3d.view_perspective = "CAMERA"
        area.spaces.active.overlay.show_overlays = False
        area.spaces.active.shading.color_type = "MATERIAL"
if size == 1024:
    for screen in bpy.data.screens:
        for area in screen.areas:
            for space in area.spaces:
                if space.type == "FILE_BROWSER" and space.params:
                    space.params.directory = b"//"
    bpy.ops.wm.save_as_mainfile(filepath=str(out / "PlayableUIKit.blend"), compress=True)
else:
    scene.render.filepath = str(out / f"Preview-{size}.png")
bpy.ops.render.render(write_still=True)
