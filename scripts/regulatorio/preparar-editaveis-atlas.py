"""Blender em segundo plano. Cria cópias de revisão e confere a reabertura."""
import bpy
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[2]
art = root / "entregas/07-cenarios3d-personagens-animacoes"
dest = art / "recebidos/fontes-atlas"
people = art / "Personagens"
jack = people / "Jackky/Smart-integracao"
igor = people / "Igor/Mestico-integracao"
gib = people / "Filhote/Filhote - gib_02"
young = art / "recebidos/Livro 1/A bola Perdida/jovem-lobo"
clips = people / "Movimentos"
items = [
    ("Jackky", jack / "SK_JackkySmart.fbx", jack / "JackkySmart_BaseColor.jpg"),
    ("Gib", gib / "Integracao/SK_GibV02.fbx", gib / "filhote-v02/Gib-V2.jpg"),
    ("Igor", igor / "SK_IgorMestico.fbx", igor / "IgorMestico_BaseColor.jpg"),
    ("Jovem", young / "Jovem.fbx", young / "Jovem.jpg"),
    ("Concordar", clips / "AN_Jackky_Agree.fbx", None),
    ("Reverencia", clips / "AN_Jackky_Bow.fbx", None),
    ("Corrida", dest / "LoboJovem-CorridaNoLugar.fbx", young / "Jovem.jpg"),
]

def check(name, textured):
    rigs = len(bpy.data.armatures)
    meshes = len(bpy.data.meshes)
    actions = len(bpy.data.actions)
    if not rigs or (textured and not meshes) or ((not textured or name == "Corrida") and not actions):
        raise RuntimeError(f"{name}: estrutura incompleta")
    if textured and not any(im.packed_file for im in bpy.data.images):
        raise RuntimeError(f"{name}: textura ausente")
    if textured:
        scene = bpy.context.scene
        if not any(i.packed_file and hashlib.sha256(i.packed_file.data).hexdigest() == scene["cor_sha256"] for i in bpy.data.images):
            raise RuntimeError(f"{name}: cor divergente")
        if not all(o.find_armature() and o.data.uv_layers for o in scene.objects if o.type == 'MESH'):
            raise RuntimeError(f"{name}: verificar UV e esqueleto")
    print(f"LOBO09 {name} | rigs {rigs} | malhas {meshes} | ações {actions}", flush=True)

if not dest.is_dir() or not dest.resolve().is_relative_to(art.resolve()):
    raise RuntimeError("Destino ausente ou fora de 07")
for name, source, texture in items:
    target = dest / f"{name}.blend"
    if target.exists():
        print("LOBO09 preservado", name)
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source), use_image_search=False, use_anim=True)
    scene = bpy.context.scene
    scene["fonte"] = source.relative_to(art).as_posix()
    scene["sha256"] = hashlib.sha256(source.read_bytes()).hexdigest()
    scene["origem_base"] = "Conversão automática para revisão"
    if texture:
        image = bpy.data.images.load(str(texture), check_existing=True)
        image.pack()
        scene["cor_sha256"] = hashlib.sha256(texture.read_bytes()).hexdigest()
        material = bpy.data.materials.new(name + " - Cor para revisão")
        material.use_nodes = True
        tree = material.node_tree
        color = tree.nodes.new("ShaderNodeTexImage")
        color.image = image
        color.location = (-520, 300)
        shader = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
        tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])
        for mesh in bpy.data.meshes:
            mesh.materials.clear()
            mesh.materials.append(material)
        for old in list(bpy.data.images):
            if old != image and old.source == 'FILE':
                bpy.data.images.remove(old)
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type == 'VIEW_3D':
                    space = area.spaces.active
                    space.shading.color_type = 'TEXTURE'
                    space.overlay.show_overlays = False
    for action in bpy.data.actions:
        action.use_fake_user = True
    if bpy.data.actions:
        action = bpy.data.actions[0]
        scene.frame_start = int(action.frame_range[0])
        scene.frame_end = int(action.frame_range[1])
        scene.frame_set(scene.frame_start)
    check(name, bool(texture))
    bpy.ops.wm.save_as_mainfile(filepath=str(target), compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(target), load_ui=False, use_scripts=False)
    check(name, bool(texture))
