"""Triagem local do lote TER_PARTES. Executar pelo Blender sem interface."""
import bpy
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
from mathutils import Vector

root = Path(__file__).resolve().parents[2]
src = root / "entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios/TER_PARTES"
if root.drive:
    src = Path("\\\\?\\" + str(src))
out = root / "build/qa-p2/ter" / datetime.now().strftime("%Y%m%d-%H%M%S")
out.mkdir(parents=True)
print(out, flush=True)
ids = dict(zip("70565528 a056b4c5 3d50a6b1 55f16d09 9ac8a5b5 6bb372bd af6f6ee1 8b0dc514 a4750d22".split(),
               "atrio metro trem fachada mono jardim mezanino lateral onibus".split()))
maps = {"basecolor", "normal", "metallic", "roughness", "rm"}


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def channel(name):
    return Path(name).stem.lower().split("_")[-1]


def inspect(fbx):
    code = fbx.parent.name if fbx.stem == "modelo" else ids[fbx.stem.split("_")[-1][:8]]
    folder = out / code
    folder.mkdir()
    files = {}
    for item in fbx.parent.rglob("*"):
        if not item.is_file():
            continue
        name = {".fbx": "modelo.fbx", ".png": "ref.png", ".jpg": channel(item.name)+".jpg"}[item.suffix.lower()]
        dst = folder / name
        if dst.exists() or len(str(dst)) > 240 or len(str(dst.relative_to(root))) > 150:
            raise ValueError(dst)
        shutil.copyfile(item, dst)
        digest = sha(item)
        if sha(dst) != digest:
            raise ValueError(item)
        files[name] = dict(source=str(item.relative_to(src)), sha256=digest)
    if files.keys() != {"modelo.fbx", "ref.png"} | {k+".jpg" for k in maps}:
        raise ValueError(files.keys())
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sizes = {}
    for name in files:
        if name != "modelo.fbx":
            im = bpy.data.images.load(str(folder/name))
            sizes[name] = list(im.size)
            if not all(im.size):
                raise ValueError(name)
            bpy.data.images.remove(im)
    if 'FINISHED' not in bpy.ops.import_scene.fbx(filepath=str(folder/"modelo.fbx"), use_image_search=False, use_anim=False):
        raise ValueError(code)
    objs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    linked, missing = [], []
    for im in bpy.data.images:
        if not im.users:
            continue
        key = channel(im.filepath or im.name)
        if key in maps:
            im.filepath = str(folder/(key+".jpg"))
            im.reload()
        if all(im.size) and (im.packed_file or key in maps):
            linked.append(key)
        else:
            missing.append(im.name)
    corners = [o.matrix_world @ Vector(v) for o in objs for v in o.bound_box]
    bounds = [[round(f(axis), 5) for axis in zip(*corners)] for f in (min, max)]
    dims = [round(b-a, 5) for a, b in zip(*bounds)]
    if len(dims) != 3 or min(dims) <= 0:
        raise ValueError(code)
    row = dict(id=code, files=files, sizes=sizes, bounds=bounds, dimensions=dims,
               mesh_count=len(objs), triangles=sum(len(o.data.loop_triangles) for o in objs),
               no_uv=sum(not o.data.uv_layers for o in objs), no_material=sum(not o.data.materials for o in objs),
               linked=linked, missing=missing, pivots=[list(o.matrix_world.translation) for o in objs])
    (folder/"audit.json").write_text(json.dumps(row, ensure_ascii=False, indent=2), encoding="utf8")
    if not missing:
        for im in bpy.data.images:
            if im.users and not im.packed_file:
                im.filepath = "//"+Path(im.filepath).name
        bpy.ops.wm.save_as_mainfile(filepath=str(folder/"teste.blend"), relative_remap=False)
    return row


import csv
with (root/"docs/regulatorio/ter-partes.csv").open(encoding="utf-8-sig") as manifest:
    entries = list(csv.DictReader(manifest))
for e in entries:
    path = src/e["Modulo"]/e["Copia"]
    if sha(path) != e["SHA256"]:
        raise ValueError(path)
if len(entries) != 63 or sum(p.is_file() for p in src.rglob("*")) != 63:
    raise ValueError("Verificar autorização do lote")
rows = [inspect(f) for f in sorted(src.rglob("*.fbx"))]
if {r["id"] for r in rows} != set(ids.values()):
    raise ValueError("Lote incompleto")
(out/"lote.json").write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding="utf8")
