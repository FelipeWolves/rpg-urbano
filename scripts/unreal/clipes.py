"""P2-08K. Preparação offline para importação. Não escreve em Content."""
from pathlib import Path
import json
import hashlib
import sys
import bpy
import numpy as np
from mathutils import Matrix

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from movimento import mat, read, out

src=out/"jackky-passos"
dest=out/"jackky-clipes"
dest.mkdir(exist_ok=True)
data=read(src/"JackkySmart.json")
names=data["names"]
parents=read(out/"rigs.json")["rigs"]["/Game/Characters/Elenco/JackkySmart/SK_JackkySmart"]["bones"]
if read(src/"relatorio.json")["status"]!="Sem alerta" or len(names)!=80 or set(names)!=set(parents):
    raise ValueError("Rever a postura e a hierarquia antes de converter")
ids=[-1 if k=="root" else names.index(parents[k]) for k in names]
if names[0]!="root" or any(j>=i for i,j in enumerate(ids)):
    raise ValueError("Hierarquia fora de ordem")
bpy.ops.wm.open_mainfile(filepath=str(src/"Jackky-Postura.blend"),load_ui=False,use_scripts=False)
mesh=next(iter(bpy.context.scene.objects)).data
blocks=mesh.shape_keys.key_blocks
n=len(data["weights"])
v=np.array(data["verts"][:n])
center=np.array(data["bounds"][0])
if len(mesh.vertices)!=n or len(blocks)!=161:
    raise ValueError("Prévia incompatível")
weights=np.zeros((n,len(names)))
for i,row in enumerate(data["weights"]):
    for k,w in row.items():
        weights[i,names.index(k)]=w
inv=np.linalg.inv(np.array(list(map(mat,data["ref"]))))
# Remover a deformação esquelética somente nos vértices que mudam de forma.
def geometry(key):
    arr=np.empty(n*3,dtype=np.float32)
    blocks[key].data.foreach_get("co",arr)
    return arr.reshape(-1,3)+center


def global_pose(local):
    result=[]
    for parent,p in zip(ids,local,strict=True):
        m=mat(p)
        result.append(m if parent<0 else result[parent]@m)
    return np.array(result)


def local_pose(frame,prev):
    matrices=np.array(list(map(mat,frame)))
    local=np.linalg.inv(matrices[ids])@matrices
    local[0]=matrices[0]
    result=[]
    for i,m in enumerate(local):
        p,q,s=Matrix(m).decompose()
        quat=[q.x,q.y,q.z,q.w]
        if prev and np.dot(prev[i][1],quat)<0:
            quat=[-x for x in quat]
        result.append([list(p),quat,list(s)])
    return result


def deform(pose):
    return np.einsum('vb,bij->vij',weights,(pose@inv)[:,:3,:],optimize=False)


def apply(m,points):
    return np.einsum("nij,nj->ni",m[:,:,:3],points)+m[:,:,3]


# As chaves compartilhadas nas emendas aparecem uma única vez na prévia.
if list(data["clips"])!=["Idle","Start","Run","Stop","WalkStart","Walk","WalkStop"]:
    raise ValueError("Rever ordem dos clipes e emendas")
clips={}
deltas=[]
active=set()
end="Base"
errors=[]
for label,(duration,frames) in data["clips"].items():
    samples=[]
    for i,frame in enumerate(frames):
        key=end if i==0 or label=="Idle" else f"{label} {i:02}"
        local=local_pose(frame,samples[-1]["local"] if samples else None)
        pose=global_pose(local)
        errors.append(np.linalg.norm(pose[:,:3,3]-np.array([p[0] for p in frame]),axis=1).max())
        m=deform(pose)
        delta=geometry(key)-apply(m,v)
        changed=np.flatnonzero(np.linalg.norm(delta,axis=1)>.001)
        if len(changed)>564:
            raise ValueError(f"Prévia e malha divergentes em {key}: {len(changed)} vértices")
        offsets=np.linalg.solve(m[changed,:,:3],delta[changed,:,None])[:,:,0]
        active.update(changed.tolist())
        deltas.append((changed,offsets))
        samples.append(dict(key=key,local=local))
    end=key
    clips[label]=dict(seconds=duration,samples=samples)
index=sorted(active)
if len(errors)!=168 or len(index)>564 or not index:
    raise ValueError("Rever região do tecido")
print("OSSOS",len(errors),max(errors),len(index),flush=True)
# Decomposição compacta. Deslocar a base para manter curvas entre 0 e 1.
delta=np.zeros((len(deltas),len(index),3))
for row,(changed,offsets) in zip(delta,deltas):
    row[np.searchsorted(index,changed)]=offsets
flat=delta.reshape(len(delta),-1)
u,s,basis=np.linalg.svd(flat,full_matrices=False)
for count in range(1,13):
    coeff=u[:,:count]*s[:count]
    shapes=basis[:count]
    if np.abs(flat-coeff@shapes).max()<.002:
        break
else:
    raise ValueError("Tecido fora do limite de 12 formas")
minimum=coeff.min(0)
span=np.ptp(coeff,axis=0)
curves=(coeff-minimum)/span
targets=shapes*span[:,None]
for sample,curve in zip((p for c in clips.values() for p in c["samples"]),curves,strict=True):
    sample["cloth"]=curve.tolist()
packet=dict(scope="Somente teste interno",units="cm",rotation="XYZW",space="parent",
            names=names,parents=ids,clips=clips,vertices=index,
            base_offset=(minimum@shapes).reshape(-1,3).tolist(),
            morphs=targets.reshape(count,-1,3).tolist(),
            mesh_sha256=hashlib.sha256((src/"JackkySmart.json").read_bytes()).hexdigest())
raw=json.dumps(packet,allow_nan=False,separators=(",",":"))
# Conferir a representação serializada contra cada pose do Blender.
saved=json.loads(raw)
peak=0.
for c in saved["clips"].values():
    for p in c["samples"]:
        x=v.copy()
        x[saved["vertices"]]+=np.array(saved["base_offset"])+np.einsum("i,ijk->jk",p["cloth"],saved["morphs"])
        xyz=apply(deform(global_pose(p["local"])),x)
        peak=max(peak,float(np.linalg.norm(xyz-geometry(p["key"]),axis=1).max()))
if not np.isfinite(peak) or peak>.01 or max(errors)>.001:
    raise ValueError(f"Erro de reconstrução: {peak} cm")
report=dict(poses=len(errors),bones=len(names),clips=len(clips),vertices=n,cloth_vertices=len(index),
            morphs=count,bone_error_cm=float(max(errors)),mesh_error_cm=peak)
(dest/"clipes.json").write_text(raw,encoding="utf8")
(dest/"relatorio.json").write_text(json.dumps(report,indent=2),encoding="utf8")
print("CLIPES_OK",report,flush=True)
