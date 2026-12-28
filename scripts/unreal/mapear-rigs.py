"""Inventário somente leitura dos rigs e clipes locais da P2-08."""
import json
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
folder = root / "Content" / "Characters"
rigs, clips = {}, {}
for path in sorted(folder.rglob("*.uasset")):
    if not path.name.startswith(("SK_", "AN_")) or path.stem.endswith(("_Skeleton", "_PhysicsAsset")):
        continue
    key = "/Game/" + path.relative_to(folder.parent).with_suffix("").as_posix()
    asset = ue.load_asset(key)
    if not asset:
        raise RuntimeError(key)
    if not isinstance(asset, (ue.SkeletalMesh, ue.AnimSequence)):
        continue
    skeleton = asset.get_editor_property("skeleton").get_path_name()
    if isinstance(asset, ue.AnimSequence):
        clips[key] = skeleton
        continue
    component = ue.SkeletalMeshComponent()
    component.set_skeletal_mesh_asset(asset)
    bones = {}
    for i in range(component.get_num_bones()):
        name = component.get_bone_name(i)
        bones[str(name).lower()] = str(component.get_parent_bone(name)).lower()
    if not bones:
        raise RuntimeError(key)
    rigs[key] = dict(skeleton=skeleton, bones=bones)

source = clips["/Game/Characters/Elenco/Movimentos/AN_Jovem_Lobo_Corrida"]
base = next(r["bones"] for r in rigs.values() if r["skeleton"] == source)
for key, rig in rigs.items():
    bones = rig["bones"]
    rig["direct"] = sorted(k for k, sk in clips.items() if sk == rig["skeleton"])
    rig["missing"] = sorted(base.keys() - bones.keys())
    rig["different_parent"] = sorted(k for k in base.keys() & bones.keys() if base[k] != bones[k])
    ue.log(f"RIG_MAP {key.split('/')[-1]} bones={len(bones)} missing={len(rig['missing'])} parent={len(rig['different_parent'])} direct={rig['skeleton']==source}")
out = root.parents[2] / "build/qa-p2/pve08/rigs.json"
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(dict(rigs=rigs, clips=clips), indent=2), encoding="utf8")
ue.log(f"RIG_MAP_OK {len(rigs)} rigs {len(clips)} clips {out}")
