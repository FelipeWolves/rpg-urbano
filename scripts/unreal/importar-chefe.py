"""Importar uma vez para ensaio local fora das pastas de empacotamento."""
import unreal as u
from pathlib import Path

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parents[2]
folder = root/"build/qa-p2/rig/fbx"
dest = "/Game/Characters/Ensaios/Kouryshuu"
lib = u.get_editor_subsystem(u.EditorAssetSubsystem)
if lib.does_directory_exist(dest) and lib.list_assets(dest):
    raise ValueError("Destino ocupado. Preservar a versão registrada.")


def load(clip, name, skeleton=None):
    task = u.AssetImportTask()
    task.filename = str(folder/(clip+".fbx"))
    task.destination_path = dest
    task.destination_name = name
    task.automated = True
    opt = u.FbxImportUI()
    opt.automated_import_should_detect_type = False
    opt.import_as_skeletal = True
    opt.import_mesh = skeleton is None
    opt.import_animations = skeleton is not None
    opt.import_materials = False
    opt.import_textures = False
    opt.create_physics_asset = False
    opt.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION if skeleton else u.FBXImportType.FBXIT_SKELETAL_MESH
    if skeleton:
        opt.skeleton = skeleton
    task.options = opt
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assets = task.get_objects()
    u.log("DRAGON "+str([a.get_path_name() for a in assets]))
    return next(a for a in assets if isinstance(a,u.AnimSequence if skeleton else u.SkeletalMesh))


def animated_material(name):
    path = "/M_Kouryshuu_"+name
    if lib.does_asset_exist(dest+path):
        return u.load_asset(dest+path)
    mat = lib.duplicate_asset("/Game/Characters/Kouryshuu"+path,dest+path)
    if not mat:
        raise ValueError(name)
    u.MaterialEditingLibrary.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    if not lib.save_loaded_asset(mat,only_if_is_dirty=False):
        raise ValueError(name)
    return mat

mesh = load("Repouso","SK_Kouryshuu")
materials = list(mesh.get_editor_property("materials"))
for slot in materials:
    name = str(slot.get_editor_property("material_slot_name"))
    u.log("DRAGON slot "+name)
    if not name.startswith(("Corpo","Asas_Cauda")):
        raise ValueError(name)
    mat = animated_material("Corpo" if name.startswith("Corpo") else "Asas_Cauda")
    if not mat:
        raise ValueError(name)
    slot.set_editor_property("material_interface",mat)
mesh.set_editor_property("materials",materials)
skel = mesh.get_editor_property("skeleton")
for clip,seconds in (("Repouso",4),("Garra",1.4)):
    anim = load(clip,"AN_"+clip,skel)
    if abs(anim.get_play_length()-seconds)>.01:
        raise ValueError(anim.get_play_length())
if not lib.save_directory(dest,only_if_is_dirty=False):
    raise RuntimeError("Falha ao salvar")
u.log("DRAGON OK")
