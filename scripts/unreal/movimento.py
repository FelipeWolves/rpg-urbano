"""P2-08E. Análise de corridas locais em centímetros, segundos e graus."""
import json
import sys
from pathlib import Path
import numpy as np
base=Path(__file__).resolve().parents[2]


def mat(p):
    t,q,s=p
    x,y,z,w=np.array(q)/np.linalg.norm(q)
    m=np.eye(4)
    m[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                       [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                       [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])*np.array(s)
    m[:3,3]=t
    return m


out=base/"build/qa-p2/pve08"
read=lambda p: json.loads(p.read_text(encoding="utf8"))


def angles(a,b):
    norm=lambda q:q/np.linalg.norm(q,axis=-1,keepdims=True)
    return np.degrees(2*np.arccos(np.clip(abs((norm(a)*norm(b)).sum(-1)),0,1)))


def wrist_rates(names,frames,dt):
    """Separar o giro do punho em relação ao antebraço do giro na arena."""
    def rotation(name):
        j=names.index(name)
        return np.array([mat((v[0],v[1],[1,1,1]))[:3,:3] for v in (f[j] for f in frames)])

    def speed(r):
        delta=r[:-1].transpose(0,2,1) @ r[1:]
        cosine=(np.trace(delta,axis1=1,axis2=2)-1)*.5
        return np.degrees(np.arccos(np.clip(cosine,-1,1)))/dt

    result={}
    for side,prefix in (("l","Left"),("r","Right")):
        fore=rotation(prefix+"ForeArm" if "Hips" in names else "lowerarm_"+side)
        hand=rotation(prefix+"Hand" if "Hips" in names else "hand_"+side)
        local=speed(fore.transpose(0,2,1) @ hand)
        result[side]=dict(forearm_deg_s=float(speed(fore).max()),hand_deg_s=float(speed(hand).max()),
                          relative_deg_s=float(local.max()),relative_peak=int(local.argmax()+1))
    return result


def spikes(x,floor,offset=1):
    median=np.median(x,axis=0)
    mad=np.median(abs(x-median),axis=0)
    return np.argwhere(x>np.maximum(floor,median+8*1.4826*mad))+[offset,0]


def support(x,height,dt,stationary):
    # Sola aproximada pelo percentil baixo da pele vinculada ao pé.
    z=x[:,:,2]
    floor=float(np.percentile(z.min(1),10))
    low=z<floor+.02*height
    events=[]
    for side in range(2):
        idx=np.flatnonzero(low[:,side])
        for run in np.split(idx,np.where(np.diff(idx)>1)[0]+1):
            if len(run)<2 or (len(run)-1)*dt<.035:
                continue
            path=x[run,side,:2]
            events.append(dict(side="esq" if side==0 else "dir",start=int(run[0]),end=int(run[-1]),
                               path=path))
    speed=0.
    if stationary and events:
        speed=float(np.median(np.concatenate([-np.diff(e["path"][:,1])/dt for e in events])))
    for event in events:
        path=event.pop("path").copy()
        path[:,1]+=speed*dt*np.arange(len(path))
        event["residual_cm"]=float(np.linalg.norm(path-path[0],axis=1).max())
    return dict(floor_cm=floor,estimated_speed=speed,events=events,
                missing=[side for side in ("esq","dir") if not any(e["side"]==side for e in events)])


def controls():
    q=np.array([0.,0.,0.,1.])
    if angles(q,-q)!=0 or not np.isclose(angles(q,[1.,0.,0.,0.]),180):
        raise ValueError("Rotação inválida")
    x=np.zeros((20,1));x[7]=100
    if spikes(x,20).tolist()!=[[8,0]]:
        raise ValueError("Pico ignorado")
    rig=["lowerarm_l","hand_l","lowerarm_r","hand_r"]
    neutral=[[0,0,0],q,[2,2,2]]
    turn=[[0,0,0],[1,0,0,0],[2,2,2]]
    test=wrist_rates(rig,[[neutral]*4,[turn,turn,neutral,turn]],1)
    if test["l"]["relative_deg_s"]>.001 or abs(test["r"]["relative_deg_s"]-180)>.001:
        raise ValueError("Giro local do punho incorreto")
    feet=np.zeros((10,2,3));feet[:,:,1]=-np.arange(10)[:,None]
    if support(feet,100,.05,True)["events"][0]["residual_cm"]>.001:
        raise ValueError("Passada no lugar confundida com deslize")
    if support(feet,100,.05,False)["events"][0]["residual_cm"]!=9:
        raise ValueError("Deslize ignorado")
    feet[:,1,2]=20
    if support(feet,100,.05,False)["missing"]!=["dir"]:
        raise ValueError("Falta de apoio ignorada")


def analyze(d,clip,stride):
    seconds,frames=d["clips"][clip]
    frames=frames[::stride]
    n=len(frames)
    dt=seconds/(n-1)
    names=d["names"]
    height=float(d["bounds"][1][2])*2
    mix="Hips" in names
    root="Hips" if mix else "pelvis"
    joints=[root,"Head" if mix else "head"]
    for s in ("Left","Right"):
        joints.extend([s+k for k in ("Arm","ForeArm","Hand","UpLeg","Leg","Foot","ToeBase")] if mix else
                      [k+"_"+s[0].lower() for k in ("upperarm","lowerarm","hand","thigh","calf","foot","ball")])
    ids=[names.index(k) for k in joints]
    poses=np.array([[mat(p) for p in f] for f in frames])
    q=np.array([[f[i][1] for i in ids] for f in frames])
    p=poses[:,:,:3,3][:,ids].copy()
    travel=p[-1,0,:2]-p[0,0,:2]
    stationary=np.linalg.norm(travel)<.05*height
    # Remover deslocamento horizontal da pelve para medir o gesto.
    p[:,:,:2]-=p[:,0:1,:2].copy()
    if not np.isfinite(poses).all() or not np.isfinite(q).all():
        raise ValueError(clip)
    seam=np.linalg.norm(p[-1]-p[0],axis=1)
    turn=angles(q[-1],q[0])
    velocity=np.diff(p,axis=0)/dt
    change=np.linalg.norm(velocity[-1]-velocity[0],axis=1)
    speed=np.linalg.norm(velocity,axis=2)
    accel=np.linalg.norm(np.diff(velocity,axis=0),axis=2)/dt
    angular=angles(q[1:],q[:-1])/dt
    issues=[]
    for key,values,threshold in [("posição",seam,.03*height),("giro",turn,15),("velocidade",change,1.5*height)]:
        for j in np.flatnonzero(values>threshold):
            issues.append([key,joints[j],0,float(values[j])])
    for key,values,floor in [("pico de velocidade",speed,3*height),("aceleração",accel,35*height),("giro rápido",angular,720)]:
        for i,j in spikes(values,floor):
            issues.append([key,joints[j],int(i),float(values[i-1,j])])
    inv=np.linalg.inv(np.array([mat(p) for p in d["ref"]]))
    skinning=(poses@inv)[:,:,:3].reshape(n,len(names),12)
    feet=[]
    for a,b in [(7,8),(14,15)]:
        selected=[i for i,w in enumerate(d["weights"]) if w.get(joints[a],0)+w.get(joints[b],0)>.5]
        if len(selected)<10:
            raise ValueError("Remapear pés "+clip)
        weights=np.array([[d["weights"][i].get(k,0) for k in names] for i in selected])
        verts=np.column_stack((np.array(d["verts"])[selected],np.ones(len(selected))))
        xyz=np.einsum("fnij,nj->fni",(weights@skinning).reshape(n,-1,3,4),verts)
        foot=poses[:,ids[b],:3,3].copy()
        foot[:,2]=np.percentile(xyz[:,:,2],2,axis=1)
        if stationary:
            foot[:,:2]-=poses[:,ids[0],:2,3]
        feet.append(foot)
    stance=support(np.stack(feet,axis=1),height,dt,stationary)
    issues.extend(["sem apoio",side,0,None] for side in stance["missing"])
    for e in stance["events"]:
        if e["residual_cm"]>.05*height:
            issues.append(["apoio",e["side"],e["start"],e["residual_cm"]])
    return dict(wrists=wrist_rates(names,frames,dt),samples=n,seconds=seconds,stationary=bool(stationary),travel_cm=travel.tolist(),
                seam_cm=dict(zip(joints,seam.tolist())),seam_deg=dict(zip(joints,turn.tolist())),
                peak_cm_s=float(speed.max()),peak_cm_s2=float(accel.max()),peak_deg_s=float(angular.max()),
                support=stance,issues=issues)



if __name__ == "__main__":
    import postura_corpo
    controls()
    results={}
    for label,file,clip in [
        ("Gib V2",base/'build/qa-p1'/"GibV02.json","AN_GibV02_Run"),
        ("Jovem original",base/'build/qa-p1'/"LoboJovem.json","AN_LoboJovem_Run"),
        ("Jovem Editor",out/"ombro/LoboJovem.json","AN_LoboJovem_Run"),
        ("Jackky ensaio",out/"JackkySmart.json","AN_Jackky_Run_Test")]:
        assets={"Gib V2":"Elenco/GibV02/AN_GibV02_Run",
                "Jovem original":"Lobo/Jovem/AN_LoboJovem_Run",
                "Jovem Editor":"Lobo/Jovem/AN_LoboJovem_Run_Ombro"}
        if label in assets:
            source=base/"experiments/unreal/RpgEngineProbe/Content/Characters"/(assets[label]+".uasset")
            if source.stat().st_mtime>file.stat().st_mtime:
                raise ValueError("Reexportar poses de "+label)
        data=read(file)
        count=len(data["clips"][clip][1])
        if count not in (33,257):
            raise ValueError("Rever amostragem "+label)
        result=analyze(data,clip,(count-1)//32)
        seconds,poses=data["clips"][clip]
        result["postura"]=postura_corpo.check(data["names"],poses[::(count-1)//32],"correr",seconds/32)
        results[label]=result
        result["file"]=str(file.relative_to(base))
        result["clip"]=clip
        if count==257:
            result["dense"]=analyze(data,clip,1)
        print("MOV",label,len(result["issues"]),result["support"]["missing"],flush=True)
    (out/"movimento.json").write_text(json.dumps(results,ensure_ascii=False,allow_nan=False,indent=2),encoding="utf8")
    lines=["# P2-08E · Corridas", "",
           "Comparação em 33 poses por ciclo. Índice 0 nas medidas de emenda indica a passagem do fim ao início.",
           "Apoio estimado pela altura da sola e pelo deslocamento do antepé, descontada a passada longitudinal nas corridas estacionárias.",
           "Os alertas orientam a inspeção visual. O ensaio do Jackky é uma simulação local.",
           "Unidades em cm, graus e segundos. Os limites são experimentais."]
    review=False
    for name,r in results.items():
        lines.extend(["","## "+name,"",r["clip"],""])
        if r["issues"]:
            review=True
            for kind,joint,index,value in r["issues"]:
                measure="" if value is None else f" · {value:.2f}"
                lines.append(f"- {kind} · {joint} · amostra {index}{measure}")
        else:
            lines.append("Sem alerta de continuidade ou apoio nas amostras comparáveis.")
        for side,metrics in r["postura"].items():
            label="esquerdo" if side=="l" else "direito"
            for kind,indices in metrics["issues"].items():
                review=True
                lines.append(f"- Postura · lado {label} · {kind} · amostras {indices}")
        for side,peak in r["wrists"].items():
            lines.append(f"- Punho {side} · pico relativo {peak['relative_deg_s']:.1f}°/s · mão na arena {peak['hand_deg_s']:.1f}°/s")
        if "dense" in r:
            lines.extend(["", "Diagnóstico extra em 257 poses no JSON. A interpolação entre chaves amplifica picos de aceleração. Apenas as 33 poses comuns determinam o resultado comparativo."])
    (out/"movimento.md").write_text("\n".join(lines)+"\n",encoding="utf8")
    print("MOV_REVER" if review else "MOV_OK")
    sys.exit(2 if review else 0)
