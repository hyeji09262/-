"""Bake amusement park prop meshes for the quarter-view runtime."""
import math
import struct
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parent
NAMES = ("Park_Entrance", "Park_TicketBooth", "Park_FerrisWheel",
         "Park_TeaCups", "Park_PopcornCart", "Park_Bench", "Park_Lamp")

for name in NAMES:
    source = ROOT / "assets/props/amusement_park" / (name + ".blend")
    bpy.ops.wm.open_mainfile(filepath=str(source))
    for collection in list(bpy.data.collections):
        if collection.name not in bpy.context.scene.collection.children:
            bpy.context.scene.collection.children.link(collection)
    bpy.context.view_layer.update()
    triangles = []
    deps = bpy.context.evaluated_depsgraph_get()
    for obj in bpy.context.scene.objects:
        if obj.type != "MESH":
            continue
        evaluated = obj.evaluated_get(deps)
        mesh = evaluated.to_mesh()
        mesh.calc_loop_triangles()
        for face in mesh.loop_triangles:
            material = mesh.materials[face.material_index] if mesh.materials else None
            color = tuple(material.diffuse_color) if material else (.8, .8, .8, 1)
            points = [evaluated.matrix_world @ mesh.vertices[i].co for i in face.vertices]
            triangles.append((obj.name, points, color))
        evaluated.to_mesh_clear()
    animated = name in ("Park_FerrisWheel", "Park_TeaCups")
    frames = 16 if animated else 1
    output = bytearray(b"MGSBOSS1" + struct.pack("<II", frames * 8, 8))
    for frame in range(frames):
      phase = frame * math.tau / frames
      for sector in range(8):
        rotation = Matrix.Rotation(sector * 3.141592653589793 / 4 +
                                   3.141592653589793 / 2, 3, "Z")
        ordered = []
        for part, points, color in triangles:
            vertices = []
            for point in points:
                animated_point = point.copy()
                if name == "Park_FerrisWheel" and any(
                    item in part for item in ("WheelRim", "Spoke", "Cabin")):
                    x, z = point.x, point.z - 2.85
                    rotated_x = x * math.cos(phase) - z * math.sin(phase)
                    rotated_z = x * math.sin(phase) + z * math.cos(phase)
                    if "Cabin" in part:
                        # Keep cabins upright by rotating only their anchor position.
                        anchors = ((2.3, 2.6), (1.63, 4.23), (0, 4.9),
                                   (-1.63, 4.23), (-2.3, 2.6), (-1.63, .97),
                                   (0, .3), (1.63, .97))
                        index = min(range(len(anchors)),
                                    key=lambda i: (point.x - anchors[i][0]) ** 2 +
                                                  (point.z - anchors[i][1]) ** 2)
                        anchor_x, anchor_z = anchors[index]
                        ax = anchor_x * math.cos(phase) - (anchor_z - 2.85) * math.sin(phase)
                        az = anchor_x * math.sin(phase) + (anchor_z - 2.85) * math.cos(phase) + 2.85
                        rotated_x = point.x + ax - anchor_x
                        rotated_z = point.z + az - anchor_z
                    animated_point.x, animated_point.z = rotated_x, rotated_z + 2.85 if "Cabin" not in part else rotated_z
                elif name == "Park_TeaCups" and "Cup" in part:
                    animated_point.x = point.x * math.cos(phase) - point.y * math.sin(phase)
                    animated_point.y = point.x * math.sin(phase) + point.y * math.cos(phase)
                vertices.append(rotation @ animated_point)
            normal = (vertices[1] - vertices[0]).cross(vertices[2] - vertices[0])
            if normal.length < 1e-8:
                continue
            normal.normalize()
            if normal.dot(Vector((1, 1, 1))) <= 0:
                continue
            shade = .72 + .28 * max(0, normal.dot(Vector((-.3, -.5, 1)).normalized()))
            pastel = (.94, .82, .90)
            rgb = [min(1, max(0, (.76 * color[i] + .24 * pastel[i]) * shade))
                   for i in range(3)]
            depth = sum(v.x + v.y + v.z for v in vertices) / 3
            projected = [(float((v.x - v.y) * 28),
                          float((v.x + v.y) * 14 - v.z * 28), *rgb, color[3])
                         for v in vertices]
            ordered.append((depth, projected))
        ordered.sort(key=lambda entry: entry[0])
        baked = [vertex for _, face in ordered for vertex in face]
        if not baked or len(baked) % 3 or len(baked) > 60000:
            raise ValueError(f"Invalid park prop {name} sector {sector}")
        output.extend(struct.pack("<I", len(baked)))
        for vertex in baked:
            output.extend(struct.pack("<6f", *vertex))
    checksum = 2166136261
    for value in output:
        checksum = ((checksum ^ value) * 16777619) & 0xffffffff
    output.extend(struct.pack("<I", checksum))
    target = ROOT / "runtime" / (name + ".bin")
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(output)
    print(name, len(triangles), len(output))
