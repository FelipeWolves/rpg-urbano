import bpy, json, sys
from pathlib import Path

folder = Path(sys.argv[-1])
fbx, = folder.rglob("*.fbx")
maps = {}
for path in sorted(folder.rglob("*")):
    if path.suffix.lower() in {".jpg", ".jpeg", ".png", ".tga", ".webp", ".exr"}:
        image = bpy.data.images.load(str(path), check_existing=False)
        maps[str(path.relative_to(folder))] = list(image.size)
        bpy.data.images.remove(image)

bpy.ops.wm.read_factory_settings(use_empty=True)
if 'FINISHED' not in bpy.ops.import_scene.fbx(filepath=str(fbx), use_image_search=False, use_anim=False):
    raise RuntimeError("FBX inválido")
objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
if not objects:
    raise RuntimeError("FBX sem malha")
summary = dict(blender=bpy.app.version_string, meshes=len(objects),
               vertices=sum(len(o.data.vertices) for o in objects),
               triangles=sum(len(o.data.loop_triangles) for o in objects),
               materials=len(bpy.data.materials),
               missing_uv=[o.name for o in objects if not o.data.uv_layers],
               missing_material=[o.name for o in objects if not o.data.materials],
               external_maps=maps,
               imported_images={i.name: list(i.size) for i in bpy.data.images},
               missing_images=[i.name for i in bpy.data.images if not all(i.size)])
(folder / "resumo.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
