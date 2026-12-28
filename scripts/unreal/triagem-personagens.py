"""Blender em lote. Consome exportações de leitura e nunca grava em Content."""
import importlib.util
import json
import sys
from pathlib import Path
import bpy
import numpy as np

sys.dont_write_bytecode = True
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
import contatos_malha
from anatomia_corrida import check_run, self_test

spec = importlib.util.spec_from_file_location("skin", here/"validar-malhas-atlas.py")
skin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
base = here.parents[1]
p1 = skin.root
p2 = base/"build/qa-p2/pve08"
out = p2/"triagem"
out.mkdir(parents=True, exist_ok=True)
read = lambda p: json.loads(p.read_text(encoding="utf8"))
catalog = read(p2/"rigs.json")
characters = base/"experiments/unreal/RpgEngineProbe/Content/Characters"
def asset(key):
    return (characters.parent/key.removeprefix("/Game/")).with_suffix(".uasset")


assets = [p for p in characters.rglob("*.uasset") if p.name.startswith(("SK_","AN_")) and not p.stem.endswith(("_Skeleton","_PhysicsAsset"))]
if any(p.stat().st_mtime>(p2/"rigs.json").stat().st_mtime for p in assets):
    raise RuntimeError("Renovar Mapear-Rigs.ps1")


def sheet(data, frames, chosen, path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    n = len(data["weights"])
    verts = np.array(data["verts"])
    lut = {tuple(x): i for i,x in enumerate(verts[:n])}
    tri = np.array(list(range(n))+[lut[tuple(x)] for x in verts[n:]])[np.array(data["tris"])]
    verts = np.column_stack((verts[:n],np.ones(n)))
    names = data["names"]
    weights = np.zeros((n,len(names)))
    for i,row in enumerate(data["weights"]):
        for k,w in row.items():
            weights[i,names.index(k)] = w
    inv = np.linalg.inv(np.array(list(map(skin.mat,data["ref"]))))
    size = 0.
    objects = []
    for i in chosen:
        bones = np.array(list(map(skin.mat,frames[i])))
        m = weights @ (bones@inv)[:,:3].reshape(len(names),12)
        xyz = np.einsum("nij,nj->ni",m.reshape(-1,3,4),verts)
        size = max(size,float(np.ptp(xyz,axis=0).max()))
        geo = bpy.data.meshes.new("LOD0")
        geo.from_pydata((xyz-(xyz.min(0)+xyz.max(0))/2).tolist(),[],tri.tolist())
        objects.append(geo)
    for col,geo in enumerate(objects):
        for row,angle in enumerate((np.pi,np.pi/2,0)):
            obj = bpy.data.objects.new("pose",geo)
            scene.collection.objects.link(obj)
            obj.location = ((col-(len(chosen)-1)/2)*size,0,(1-row)*size)
            obj.rotation_euler.z = angle
    camera = bpy.data.cameras.new("Leitura")
    camera.type="ORTHO"
    camera.ortho_scale=size*max(len(chosen),3)*1.04
    scene.camera=bpy.data.objects.new("Leitura",camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location=(0,-size*3,0)
    camera.clip_end=size*6
    scene.camera.rotation_euler.x=np.pi/2
    scene.render.engine="BLENDER_WORKBENCH"
    scene.display.shading.show_cavity=True
    scene.display.shading.color_type="SINGLE"
    scene.render.resolution_x=240*len(chosen)
    scene.render.resolution_y=720
    scene.render.resolution_percentage=100
    scene.render.filepath=str(path)
    bpy.ops.render.render(write_still=True)


self_test()
contatos_malha.self_test()
summary = {}
lines = ["# Triagem 3D · testes internos", "",
         "Quadros desde zero. Pranchas centralizadas em cada pose, de frente, perfil e costas. Não avaliam enquadramento.",
         "REVER indica suspeita para inspeção. Sem alerta vale apenas para as verificações listadas.",
         "Naturalidade, cauda, tecido solto, textura e integração no aparelho dependem de revisão separada.", ""]
for key,rig in catalog["rigs"].items():
    bones = rig["bones"]
    if not bones or any(parent not in bones and parent!="none" for parent in bones.values()):
        raise RuntimeError("Hierarquia incompleta "+key)
    tag = key.split("/")[-1][3:]
    lines.append("## "+tag)
    summary[tag] = {}
    files = [p1/(tag+".json")] if tag in ("GibV02","JackkySmart","LoboJovem") else []
    if tag in ("Kouryshuu","IgorLivre"):
        files.append(p2/(tag+".json"))
    if tag=="JackkySmart" and (p2/"JackkySmart.json").exists():
        files.append(p2/"JackkySmart.json")
    if not files:
        lines.append("Somente hierarquia. Sem perfil de movimento nesta rodada.")
    for file in files:
        data=read(file)
        if {k.lower() for k in data["names"]}!=set(bones):
            raise RuntimeError("Remapear ossos "+tag)
        sources = [asset(key)]+[asset(k) for k in rig["direct"] if k.split("/")[-1] in data["clips"]]
        if file.parent==p2 and tag=="JackkySmart":
            sources += [p1/"JackkySmart.json",p1/"LoboJovem.json",here/"ensaiar-corrida.py"]
        if any(s.stat().st_mtime>file.stat().st_mtime for s in sources):
            raise RuntimeError("Exportação desatualizada "+str(file))
        skin.root=file.parent
        skin.report={}
        if tag=="LoboJovem":
            skin.audit_young_wolf()
        elif tag in ("GibV02","JackkySmart"):
            skin.audit(tag)
        for clip,(seconds,frames) in data["clips"].items():
            info=skin.report.get(clip,dict(frames=len(frames),warnings=[]))
            info["source"]=str(file.relative_to(base))
            info["checks"]="margem e deslocamento" if tag=="LoboJovem" else "pele, mãos e mangas"
            issues={w["frame"] for w in info["warnings"] if isinstance(w,dict) and "frame" in w}
            if "_Run" in clip:
                info["checks"]+=", orientação, passada e alternância dos pés"
                info["anatomy"]=check_run(data["names"],frames)
                for side,metrics in info["anatomy"].items():
                    for kind,indices in metrics["issues"].items():
                        info["warnings"].append(dict(side=side,kind=kind,frames=indices))
                        issues.update(indices)
            if tag in ("IgorLivre","Kouryshuu"):
                info["checks"]="cauda distal contra corpo" if tag=="Kouryshuu" else "mãos contra corpo e roupa"
            else:
                info["checks"]+=", mãos contra corpo"
            info["regions"]=contatos_malha.evaluate(data,frames,skin.mat,tag)
            for label,r in info["regions"].items():
                if r["hits"] or r["reference"] or r["bridges"] or r["mixed"]:
                    info["warnings"].append(dict(kind=label,reference=r["reference"],frames=list(r["hits"])))
                    issues.update(r["hits"])
            state="REVER" if info["warnings"] else "Sem alerta"
            indices=sorted(issues)
            if len(indices)>4:
                indices=[indices[i] for i in np.linspace(0,len(indices)-1,4,dtype=int)]
            chosen=sorted(list(dict.fromkeys(indices+[0,len(frames)//4,len(frames)//2,3*len(frames)//4]))[:4])
            info["samples"]=chosen
            info["status"]=state
            summary[tag][clip]=info
            print("TRIAGEM",clip,state,len(issues),flush=True)
            lines.extend([f"- {clip} · {state} · {len(frames)} poses · {info['checks']}.",
                          f"  [Prancha {chosen}]({clip}.png) · quadros sinalizados {sorted(issues)}."])
            for label,r in info["regions"].items():
                if r["hits"] or r["reference"] or r["bridges"] or r["mixed"]:
                    lines.append(f"  - {label} · pares na referência {r['reference']}, quadros em contato {len(r['hits'])}, triângulos de ligação {r['bridges']}, vértices com pesos mistos {r['mixed']}.")
            for side,metrics in info.get("anatomy",{}).items():
                for kind,indices in metrics["issues"].items():
                    lines.append(f"  - {side} · {kind} · {indices}")
            sheet(data,frames,chosen,out/(clip+".png"))
    lines.append("")
(out/"relatorio.json").write_text(json.dumps(summary,indent=2,ensure_ascii=False,allow_nan=False),encoding="utf8")
(out/"relatorio.md").write_text("\n".join(lines),encoding="utf8")
print("TRIAGEM_OK",flush=True)
