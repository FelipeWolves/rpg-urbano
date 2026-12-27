"""Read-only inventory of Blender and FBX sources, run by Validar-Chefe.ps1."""
import csv
import itertools
from mathutils.kdtree import KDTree
import hashlib
import json
import re
import sys
from pathlib import Path

import bpy
import numpy as np

profile, output, reference = sys.argv[sys.argv.index("--")+1:]
root = Path(__file__).resolve().parents[2]
out = Path(output)
name = Path(profile).stem
cfg = json.loads(Path(profile).read_text(encoding="utf8"))
ue = root / "experiments/unreal/RpgEngineProbe"
errors, review = [], []
report = dict(versao=1, personagem=name, blender=bpy.app.version_string,
              arquivos={}, modelos={}, erros=errors, revisar=review)


def confined(parent, child):
    value = (parent / child).resolve()
    if not value.is_relative_to(parent.resolve()):
        raise ValueError("Caminho fora do diretório esperado")
    return value


folder = confined(root / 'entregas', cfg['pasta'])


def digest(path):
    with path.open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest().upper()


def register(path):
    key = path.relative_to(root).as_posix()
    if not path.is_file():
        errors.append(f"Ausente: {key}")
        return None
    value = digest(path)
    report["arquivos"][key] = value
    return value


positions = {}

def max_gap(source, target):
    tree = KDTree(len(target))
    for index, point in enumerate(target):
        tree.insert(point,index)
    tree.balance()
    return max(tree.find(point)[2] for point in source)

def inspect_mesh(obj, kind):
    mesh = obj.data
    label = f"{kind}/{obj.name}"
    verts = np.empty(3*len(mesh.vertices), dtype=np.float32)
    mesh.vertices.foreach_get("co", verts)
    mat = np.asarray(obj.matrix_world)
    points = verts.reshape(-1,3) @ mat[:3,:3].T + mat[:3,3]
    if not len(points) or not len(mesh.polygons) or not np.isfinite(points).all():
        raise ValueError(f"{label}: geometria inválida")
    mesh.calc_loop_triangles()
    triangles = np.empty(3*len(mesh.loop_triangles), dtype=np.int32)
    mesh.loop_triangles.foreach_get("loops", triangles)
    uv = mesh.uv_layers.active
    collapsed = 0
    if uv is None:
        errors.append(f"{label}: sem UV")
    else:
        coords = np.empty(len(uv.data)*2, dtype=np.float32)
        uv.data.foreach_get("uv", coords)
        if not np.isfinite(coords).all():
            errors.append(f"{label}: UV inválida")
        a,b,c = coords.reshape(-1,2)[triangles.reshape(-1,3)].transpose(1,0,2)
        ab, ac = b-a, c-a
        collapsed = int(np.count_nonzero(abs(ab[:,0]*ac[:,1]-ab[:,1]*ac[:,0]) < 1e-12))
        if collapsed:
            review.append(f"{label}: {collapsed} triângulos com área UV nula ou mínima")
    images = set()
    for slot in obj.material_slots:
        material = slot.material
        if material and material.node_tree:
            for node in material.node_tree.nodes:
                if node.type != 'TEX_IMAGE' or not node.image:
                    continue
                image = node.image
                path = Path(bpy.path.abspath(image.filepath)).resolve()
                if image.packed_file:
                    images.add("embutida/"+image.name)
                elif path in textures and path.is_file():
                    images.add(path.name)
                else:
                    review.append(f"{label}: conferir vínculo de {path.name}")
    if not images:
        review.append(f"{label}: sem imagem local reconhecida")
    positions[kind,obj.name] = points
    # Compare positions without assuming that the FBX keeps vertex indices.
    rounded = np.unique(np.rint(points*100000).astype("<i8"), axis=0)
    return dict(geometria=hashlib.sha256(rounded.tobytes()).hexdigest(), vertices=len(points), triangulos=len(triangles)//3, uv=len(mesh.uv_layers),
                uv_colapsada=collapsed, texturas=sorted(images), grupos=len(obj.vertex_groups),
                rig=bool(obj.find_armature()), minimo=points.min(axis=0).round(6).tolist(),
                maximo=points.max(axis=0).round(6).tolist())


def inspect(path, kind):
    if path.suffix == ".fbx":
        bpy.ops.wm.read_factory_settings(use_empty=True)
        if hasattr(bpy.ops.wm, "fbx_import"):
            result = bpy.ops.wm.fbx_import(filepath=str(path))
        else:
            result = bpy.ops.import_scene.fbx(filepath=str(path), use_image_search=False)
    else:
        result = bpy.ops.wm.open_mainfile(filepath=str(path), load_ui=False, use_scripts=False)
    if 'FINISHED' not in result:
        raise ValueError(f"Erro ao ler {path.name}")
    bpy.context.view_layer.update()
    objects = bpy.context.scene.objects
    return dict(malhas={o.name:inspect_mesh(o,kind) for o in objects if o.type=='MESH'},
                ossos={o.name:len(o.data.bones) for o in objects if o.type=='ARMATURE'},
                acoes=sorted(a.name for a in bpy.data.actions))


textures = [confined(folder, "Texturas/"+t) for t in cfg["texturas"]]
for texture in textures:
    if register(texture):
        img = bpy.data.images.load(str(texture))
        if not all(img.size):
            errors.append("Imagem ilegível: "+texture.name)
        report.setdefault("resolucao",{})[texture.name] = list(img.size)

models = report["modelos"]
for kind in ["blend","fbx","blend1"]:
    path = confined(folder,cfg['base']+"."+kind)
    if kind=="blend1" and not path.exists():
        continue
    if register(path):
        models[kind] = inspect(path,kind)

expected = {name+"_"+part for part in cfg["partes"]}
for kind, model in models.items():
    if kind=="blend1":
        continue
    if set(model["malhas"]) != expected:
        review.append(f"{kind}: conferir nomes e quantidade de malhas")
    for part,mesh in model["malhas"].items():
        desired = cfg.get("mapas",{}).get(part)
        if desired and mesh["texturas"] != [desired]:
            review.append(f"{kind}/{part}: conferir mapa de cor")
    if model["ossos"] and any(not m["rig"] for m in model["malhas"].values()):
        review.append(f"{kind}: verificar peças sem vínculo com o esqueleto")

def bounds(mesh):
    return np.array([mesh["minimo"],mesh["maximo"]])

def compare_models(first, second):
    if first not in models or second not in models:
        return {}
    a,b = models[first]["malhas"],models[second]["malhas"]
    result = {}
    for part in sorted(a.keys() & b.keys()):
        delta = bounds(b[part])-bounds(a[part])
        shift = delta.mean(axis=0)
        left,right = positions[first,part]+shift,positions[second,part]
        gap = max(max_gap(left,right),max_gap(right,left))
        result[part] = dict(deslocamento=shift.round(6).tolist(), residuo_apos_translacao=gap,
                            desvio=float(np.abs(delta).max()),
                            triangulos_iguais=a[part]["triangulos"]==b[part]["triangulos"],
                            texturas_iguais=a[part]["texturas"]==b[part]["texturas"])
    return result

report["edicao"] = compare_models("blend1","blend")
report["backup_exportacao"] = compare_models("blend1","fbx")
report["exportacao"] = compare_models("blend","fbx")
for part,row in report["exportacao"].items():
    if max(row["desvio"],row["residuo_apos_translacao"])>0.0001 or not row["triangulos_iguais"] or not row["texturas_iguais"]:
        review.append(part+": FBX diverge do editável")
if "blend" in models and "fbx" in models:
    if models["blend"]["ossos"] != models["fbx"]["ossos"]:
        review.append("Esqueletos divergentes")
    if bool(models["blend"]["acoes"])!=bool(models["fbx"]["acoes"]):
        review.append("Conferir ações exportadas")

with (root/"scripts/regulatorio/referencia-r18/entradas.csv").open(encoding="utf-8-sig") as source:
    baseline = {row["Path"]:row["SHA256"] for row in csv.DictReader(source)}
base = "Content/Characters/"+name+"/"
parts = [base+"SM_"+name+"_"+part+".uasset" for part in cfg["partes"]]
current = {f.relative_to(ue).as_posix() for f in confined(ue,base).glob("*.uasset")}
assets = sorted(current | set(parts) | {p for p in baseline if p.startswith(base)})
for key in assets:
    value = register(confined(ue,key))
    if value and value!=baseline.get(key):
        review.append("Revisar diferença em relação à r18: "+key)
report["ativos_ue"] = len(assets)
config = (ue/"Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
settings = re.findall(r"^"+re.escape(name)+r"=(.*)$",config,re.M)
report["vitrine"] = settings
if settings != [cfg["vitrine"]]:
    review.append("Perfil da vitrine diverge da referência")
# Unreal can swap axes, flip handedness and use centimetres. Use one common
# transform for the entire assembly; never fit pieces independently.
previous = None
if reference!='-':
    previous=json.loads(Path(reference).read_text(encoding='utf8'))
    if previous['personagem']!=name or previous['versao']!=report['versao']:
        raise ValueError("Referência incompatível")
report["fonte_ue"] = "não inspecionada"
if (out/"unreal.json").exists():
    report["fonte_ue"] = "editor"
elif previous and previous.get("unreal") and previous.get("fonte_ue")=="editor":
    def asset_hashes(data):
        return {k:v for k,v in data["arquivos"].items() if k.endswith(".uasset")}
    if asset_hashes(previous)==asset_hashes(report) and asset_hashes(report):
        report["fonte_ue"] = "referência local com os mesmos ativos"
    else:
        review.append("Ativos alterados. Repetir com -Unreal.")
if report["fonte_ue"]!="não inspecionada" and "blend" in models:
    unreal = (json.loads((out/"unreal.json").read_text(encoding="utf8"))
              if report["fonte_ue"]=="editor" else previous["unreal"])
    report["unreal"] = unreal
    keys = sorted(expected.intersection(unreal,models["blend"]["malhas"]))
    if set(keys)!=expected:
        errors.append("Montagem incompleta na Unreal")
    elif not any(None in unreal[k]["materiais"] or not unreal[k]["materiais"] for k in keys):
        actual = np.array([bounds(unreal[k]) for k in keys])
        source = np.array([bounds(models["blend"]["malhas"][k]) for k in keys])
        def transforms():
            for axes in itertools.permutations(range(3)):
                for signs in itertools.product([-1,1],repeat=3):
                    for units in (1,100):
                        pred = np.sort(source[:,:,axes]*signs,axis=1)*units
                        yield float(abs(actual-pred).sum()),axes,signs,units
        _,axes,signs,units = min(transforms())
        report["eixos_ue"] = [axes,signs,units]
        for k in keys:
            matches=[]
            for kind,model in models.items():
                if k not in model["malhas"]:
                    continue
                pred = np.sort(bounds(model["malhas"][k])[:,axes]*signs,axis=0)*units
                if np.max(abs(bounds(unreal[k])-pred))<=0.0001*units:
                    matches.append(kind)
            unreal[k]["limites_compativeis"]=matches
            if "blend" not in matches:
                review.append(f"{k}: limites UE divergem do editável")
    else:
        errors.append("Material ausente na Unreal")
if previous:
    before, after=previous["arquivos"], report["arquivos"]
    delta=sorted(k for k in before.keys()|after.keys() if before.get(k)!=after.get(k))
    report["alterados"]=delta
    if delta or previous["vitrine"]!=settings:
        review.append(f"Comparar com a referência fornecida ({len(delta)} arquivos alterados)")
for key,value in report["arquivos"].items():
    if digest(root/key)!=value:
        errors.append("Arquivo alterado durante a leitura: "+key)
lines=[f"{name} | erros: {len(errors)} | revisar: {len(review)}"]
for kind,model in models.items():
    lines.append(f"{kind}: {len(model['malhas'])} malhas, {sum(model['ossos'].values())} ossos, {len(model['acoes'])} ações")
if "blend" in models and "fbx" in models:
    if not models["blend"]["ossos"]:
        lines.append("Fonte estática sem esqueleto. Animação por ossos ainda não avaliada.")
    for part,entry in report["edicao"].items():
        if entry["desvio"]>0.0001:
            lines.append(f"{part}: mudança em relação ao backup {entry['deslocamento']}")
lines.append("Geometria UE: "+report["fonte_ue"])
lines.append("Vitrine: "+("perfil conferido" if settings==[cfg["vitrine"]] else "revisar"))
if "unreal" in report:
    for key,part in report["unreal"].items():
        lines.append(key+" · limites UE compatíveis com: "+(", ".join(part.get("limites_compativeis",[])) or "revisar"))
if "alterados" in report:
    lines.append(f"Arquivos alterados desde a referência: {len(report['alterados'])}")
(out/"resumo.txt").write_text("\n".join(lines+errors+review),encoding="utf8")
(out/"relatorio.json").write_text(json.dumps(report,ensure_ascii=False,indent=2,allow_nan=False),encoding="utf8")
