"""Export BlackConductor_Boss to a small runtime mesh pack with Blender."""
import hashlib
import json
import math
import struct
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "assets/monsters/BlackConductor_Boss.blend"
OUTPUT = ROOT / "runtime/subway_boss.bin"

bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
for collection in list(bpy.data.collections):
    if collection.name not in bpy.context.scene.collection.children:
        bpy.context.scene.collection.children.link(collection)
bpy.context.view_layer.update()

rig = next(obj for obj in bpy.data.objects if obj.type == "ARMATURE")
meshes = []
for clip, frame in (("Idle", 1), ("Attack", 13), ("Electric_Attack", 18)):
    track = next(track for track in rig.animation_data.nla_tracks if track.name == clip)
    rig.animation_data.action = track.strips[0].action
    bpy.context.scene.frame_set(frame)
    bpy.context.view_layer.update()
    deps = bpy.context.evaluated_depsgraph_get()
    triangles = []
    for obj in rig.children:
        if obj.type != "MESH":
            continue
        evaluated = obj.evaluated_get(deps)
        mesh = evaluated.to_mesh()
        mesh.calc_loop_triangles()
        for face in mesh.loop_triangles:
            material = mesh.materials[face.material_index] if mesh.materials else None
            color = tuple(material.diffuse_color) if material else (.8, .8, .8, 1)
            points = [evaluated.matrix_world @ mesh.vertices[i].co - rig.matrix_world.translation
                      for i in face.vertices]
            if clip != "Idle":
                part = obj.name.split("__")[-1]
                if part.startswith("SleeveUpper"):
                    forward, inward = .15, .04
                elif part.startswith("SleeveLower"):
                    forward, inward = .45, .16
                elif part.startswith(("Cuff", "Glove", "Baton")):
                    forward, inward = .75, .22
                else:
                    forward, inward = 0, 0
                if forward:
                    points = [Vector((point.x * (1 - inward), point.y - forward, point.z))
                              for point in points]
            triangles.append((points, color))
        evaluated.to_mesh_clear()

    for sector in range(8):
        rotation = Matrix.Rotation(sector * math.pi / 4 + math.pi / 2, 3, "Z")
        ordered = []
        for points, color in triangles:
            vertices = [rotation @ point for point in points]
            normal = (vertices[1] - vertices[0]).cross(vertices[2] - vertices[0])
            if normal.length < 1e-8:
                continue
            normal.normalize()
            if normal.dot(Vector((1, 1, 1))) <= 0:
                continue
            shade = .72 + .28 * max(0, normal.dot(Vector((-.3, -.5, 1)).normalized()))
            rgb = [min(1, max(0, color[i] * shade)) for i in range(3)]
            depth = sum(v.x + v.y + v.z for v in vertices) / 3
            projected = [(float((v.x - v.y) * 28),
                          float((v.x + v.y) * 14 - v.z * 28), *rgb, color[3])
                         for v in vertices]
            ordered.append((depth, projected))
        ordered.sort(key=lambda entry: entry[0])
        baked = [vertex for _, face in ordered for vertex in face]
        if not baked or len(baked) % 3 or len(baked) > 60000:
            raise ValueError(f"Invalid boss mesh: {clip} sector {sector}")
        meshes.append(baked)

payload = bytearray(b"MGSBOSS1" + struct.pack("<II", len(meshes), 8))
for mesh in meshes:
    payload.extend(struct.pack("<I", len(mesh)))
    for vertex in mesh:
        payload.extend(struct.pack("<6f", *vertex))
checksum = 2166136261
for value in payload:
    checksum = ((checksum ^ value) * 16777619) & 0xffffffff
payload.extend(struct.pack("<I", checksum))
OUTPUT.parent.mkdir(exist_ok=True)
temporary = OUTPUT.with_suffix(".bin.tmp")
temporary.write_bytes(payload)
temporary.replace(OUTPUT)
(OUTPUT.parent / "subway_boss.json").write_text(
    json.dumps({"source": SOURCE.name, "source_sha256": hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
                "clips": ["Idle", "Attack", "Electric_Attack"], "directions": 8,
                "mesh_count": len(meshes), "bytes": len(payload)}, ensure_ascii=False, indent=2),
    encoding="utf-8")
print("EXPORTED subway boss", len(meshes), "meshes", len(payload), "bytes")
