"""P2-05E. Exportação local da cópia de teste. Sem substituir a vitrine."""
import bpy
import hashlib
from pathlib import Path
import runpy

cfg = runpy.run_path(str(Path(__file__).with_name("repouso-chefe.py")))
source = cfg["FOLDER"] / "Kouryshuu_Ataque_v01.blend"
if hashlib.sha256(source.read_bytes()).hexdigest() != "0195cac3a9a4a30d2cfcf459fcf8b0dfcf6161c52130223b224f5ff6be3dd0bc":
    raise ValueError("Rever origem e autorização")
bpy.ops.wm.open_mainfile(filepath=str(source),load_ui=False,use_scripts=False)
folder = cfg["ROOT"] / "build/qa-p2/rig/fbx"
folder.mkdir(parents=True,exist_ok=True)
rig = bpy.data.objects["Kouryshuu_Rig"]
# Preservar o nó de escala do FBX. O importador remove o nome especial Armature.
rig.name = "Kouryshuu_Rig"
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
for part in cfg["PROFILE"]["partes"]:
    obj = bpy.data.objects["Kouryshuu_"+part]
    obj.select_set(True)
    transform = obj.matrix_world.copy()
    obj.parent = rig
    obj.matrix_world = transform
    for g in list(obj.vertex_groups):
        if g.name not in rig.data.bones:
            obj.vertex_groups.remove(g)
    for mat in obj.data.materials:
        mat.name = "Corpo" if part=="Corpo" else "Asas_Cauda"
for clip,end in (("Repouso",121),("Garra",43)):
    rig.animation_data.action = bpy.data.actions["Kouryshuu_"+clip+"_01"]
    bpy.context.scene.frame_end = end
    bpy.context.scene.frame_set(1)
    bpy.ops.export_scene.fbx(filepath=str(folder/(clip+".fbx")),use_selection=True,
        object_types={"ARMATURE","MESH"},add_leaf_bones=False,bake_anim=True,
        bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
        bake_anim_simplify_factor=0,path_mode="STRIP")
