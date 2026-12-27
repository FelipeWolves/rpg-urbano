"""Read static meshes in the editor without importing or saving packages."""
import json
from pathlib import Path
import unreal

_, _, params = unreal.SystemLibrary.parse_command_line(unreal.SystemLibrary.get_command_line())
target = Path(params["ChefeOut"])
root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve().parents[2]
if not target.resolve().is_relative_to(root/"build/qa-p2/chefes"):
    raise ValueError("Destino de auditoria inválido")
name = target.parent.name
cfg = json.loads((root/"scripts/unreal/chefes"/(name+".json")).read_text(encoding="utf8"))
result = {}
for part in cfg["partes"]:
    key = name+"_"+part
    asset = unreal.load_asset("/Game/Characters/"+name+"/SM_"+key)
    if not isinstance(asset,unreal.StaticMesh):
        raise ValueError(key)
    box = asset.get_bounding_box()
    def xyz(vector):
        return [vector.x, vector.y, vector.z]
    result[key] = dict(minimo=xyz(box.min), maximo=xyz(box.max),
                       materiais=[asset.get_material(i).get_name() if asset.get_material(i) else None
                                  for i in range(len(asset.get_editor_property("static_materials")))])
(target/"unreal.json").write_text(json.dumps(result,indent=2),encoding="utf8")
