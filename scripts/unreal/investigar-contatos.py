"""Diagnóstico local de alertas da P2-08C. Sem alteração dos ativos."""
from pathlib import Path
import importlib.util
import sys
import json
import numpy as np
import bpy

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import contatos_malha as contacts
from anatomia_corrida import tracks
spec=importlib.util.spec_from_file_location("skin",here/"validar-malhas-atlas.py")
skin=importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
base=here.parents[1]
out=base/"build/qa-p2/pve08/triagem"
read=lambda p:json.loads(p.read_text(encoding="utf8"))
report=read(out/"relatorio.json")
from mathutils import Quaternion,Vector
from copy import deepcopy
from anatomia_corrida import check_run


def trial(data,frames,entry):
    # Abdução no ombro, propagada rigidamente até os dedos. Preservar o restante.
    rigs=read(out.parent/"rigs.json")["rigs"]
    parents=rigs["/Game/Characters/Lobo/Jovem/SK_LoboJovem"]["bones"]
    chain={"upperarm_r"}
    while True:
        more={k for k,p in parents.items() if p in chain}-chain
        if not more:
            break
        chain.update(more)
    names=data["names"]
    def adjust(frame,angle):
        result=deepcopy(frame)
        pivot=Vector(frame[names.index("upperarm_r")][0])
        turn=Quaternion((0,1,0),np.deg2rad(angle))
        for k in chain:
            i=names.index(k)
            pos,q,scale=frame[i]
            r=turn@Quaternion((q[3],*q[:3]))
            result[i]=[list(pivot+turn@(Vector(pos)-pivot)),[r.x,r.y,r.z,r.w],scale]
        return result

    if not any(entry["regions"]["mao_corpo_r"]["hits"]):
        raise RuntimeError("Recalibrar ensaio: sem contato original")
    angles=np.arange(.25,8.01,.25)
    probe=[adjust(frames[0],angle) for angle in angles]
    hits=contacts.evaluate(data,probe,skin.mat,"LoboJovem")["mao_corpo_r"]["hits"]
    first=next(i for i in range(len(probe)-2) if all(j not in hits for j in range(i,i+3)))
    angle=float(angles[first+1])+3.0
    candidate=[adjust(f,angle*(.5+.5*np.cos(d*np.pi/3))) if d<3 else f for i,f in enumerate(frames) for d in [min(i,len(frames)-1-i)]]
    measures=contacts.evaluate(data,candidate,skin.mat,"LoboJovem")
    if any(r["hits"] for r in measures.values()):
        raise RuntimeError("Contato residual")
    for side,stats in check_run(names,candidate).items():
        if stats["issues"]!=check_run(names,frames)[side]["issues"]:
            raise RuntimeError("Mudança de orientação: "+side)
    def metrics(ff):
        t=tracks(names,ff,"r")
        wrist=t["hand"]-t["upperarm"]
        return [round(float(np.linalg.norm(wrist[i+1]-wrist[i])),2) for i in [-1,0,1,2]]
    stats=dict(degrees=angle,original=metrics(frames),candidate=metrics(candidate))
    print("TESTE",stats,flush=True)

    def samples(ff):
        for i in (-4,-3,-2,-1,0,1,2):
            for u in np.arange(1,8)/8:
                interpolated=[]
                for (a,b,c),(p,q,s) in zip(ff[i],ff[i+1]):
                    rot=Quaternion((b[3],*b[:3])).slerp(Quaternion((q[3],*q[:3])),u)
                    interpolated.append([list(Vector(a).lerp(Vector(p),u)),[rot.x,rot.y,rot.z,rot.w],c])
                yield interpolated
    for key,ff in (("before",frames),("after",candidate)):
        test=contacts.evaluate(data,list(samples(ff)),skin.mat,"LoboJovem")
        stats[key]={k:r["hits"] for k,r in test.items()}
        if key=="after" and any(stats[key].values()):
            raise RuntimeError("Contato entre quadros")
    indices=[0,1,2,len(frames)-3,len(frames)-2,len(frames)-1]
    (out/"ensaio-ombro.json").write_text(json.dumps(dict(stats=stats,indices=indices,
        frames=[candidate[i] for i in indices],names=names)))
    compare(data,frames,candidate)
    return candidate

def compare(data,frames,candidate):
    names=data["names"]
    n=len(data['weights'])
    v=np.array(data['verts'])
    lut={tuple(x):i for i,x in enumerate(v[:n])}
    tri=np.array(list(range(n))+[lut[tuple(x)] for x in v[n:]])[np.array(data["tris"])]
    w=np.zeros((n,len(names)))
    for i,row in enumerate(data["weights"]):
        for k,value in row.items():
            w[i,names.index(k)]=value
    inv=np.linalg.inv(np.array(list(map(skin.mat,data["ref"]))))
    hand=w[:,[i for i,k in enumerate(names) if k.endswith('_r') and k.split('_')[0] in ('thumb','hand','middle','index','ring','pinky')]].sum(1)>.5
    leg=w[:,names.index('thigh_r')]>.5
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    origin=np.array(frames[0][names.index("thumb_01_r")][0])
    for col,frame in enumerate((frames[0],candidate[0])):
        m=np.array(list(map(skin.mat,frame)))@inv
        transforms=w@m[:,:3].reshape(len(names),12)
        xyz=np.einsum("nij,nj->ni",transforms.reshape(-1,3,4),np.column_stack((v[:n],np.ones(n))))-origin
        for mask,color in ((hand,(1,.47,.06,1)),(leg,(.14,.45,.79,1))):
            faces=tri[mask[tri].all(1)]
            geo=bpy.data.meshes.new("regiao")
            geo.from_pydata(xyz.tolist(),[],faces.tolist())
            obj=bpy.data.objects.new("pose",geo)
            obj.color=color
            scene.collection.objects.link(obj)
            obj.rotation_euler.z=np.pi
            obj.location.x=(col-.5)*43
    camera=bpy.data.cameras.new("Leitura")
    camera.type="ORTHO"
    camera.ortho_scale=86
    scene.camera=bpy.data.objects.new("Leitura",camera)
    scene.collection.objects.link(scene.camera)
    scene.camera.location=(0,-200,0)
    scene.camera.rotation_euler.x=np.pi/2
    scene.render.engine="BLENDER_WORKBENCH"
    scene.display.shading.show_cavity=True
    scene.display.shading.color_type="OBJECT"
    scene.render.resolution_x=880
    scene.render.resolution_y=380
    scene.render.resolution_percentage=100
    scene.render.filepath=str(out/"ombro.png")
    bpy.ops.render.render(write_still=True)

cases=[]
def inspect(label,frame,x,tri,w,a,b):
    def region(faces):
        ids=np.unique(faces)
        influence=w[ids].mean(axis=0)
        return {data["names"][j]:round(float(influence[j]),3) for j in np.argsort(-influence)[:4] if influence[j]>.01}
    event=dict(tag=tag,clip=clip,frame=None if frame is None else chosen[frame],
               pairs=len(a),region=label,source=region(a),other=region(b))
    print("CONTACT",event,flush=True)
    cases.append(event)

contacts.self_test()
for tag,clip in [('LoboJovem','AN_LoboJovem_Run'),('GibV02','AN_GibV02_Run'),('JackkySmart','AN_Jackky_Agree'),('Kouryshuu','AN_Garra')]:
    entry=report[tag][clip]
    path=base/entry["source"]
    if not path.resolve().is_relative_to((base/"build").resolve()):
        raise ValueError(path)
    if path.stat().st_mtime>(out/"relatorio.json").stat().st_mtime:
        raise RuntimeError('Renovar triagem: '+tag)
    data=read(path)
    frames=data['clips'][clip][1]
    chosen=[0,1,2,23,24,25,26,27,len(frames)-2,len(frames)-1] if tag=='LoboJovem' else [0]
    contacts.evaluate(data,[frames[i] for i in chosen],skin.mat,tag,inspect)
    if tag=='LoboJovem':
        trial(data,frames,entry)
        t=tracks(data['names'],frames,'r')
        fore=t["hand"]-t["lowerarm"]
        thumb=t["thumb_02"]-t["pinky_01"]
        index=t["index_01"]-t["pinky_01"]
        def unit(v):
            return v/np.linalg.norm(v,axis=1)[:,None]
        def degrees(a,b):
            return np.degrees(np.arccos(np.clip(np.sum(unit(a)*unit(b),axis=1),-1,1)))
        normal=np.cross(fore,index)
        values=np.column_stack((unit(np.cross(fore,thumb))[:,0],unit(normal)[:,0],
                                degrees(normal,np.roll(normal,1,axis=0)),
                                degrees(thumb,np.roll(thumb,1,axis=0))))
        print("THUMB",np.round(values[23:28],3).tolist(),flush=True)
        (out/'polegar.json').write_text(json.dumps(values.tolist()))
(out/'contatos.json').write_text(json.dumps(cases,indent=2))
