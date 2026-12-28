"""P2-08J. Avaliação local de postura e tecido em cópia do Jackky."""
import sys
from pathlib import Path
import json
import copy
import numpy as np
from mathutils import Vector
from mathutils import Matrix

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import repouso as h
import postura_corpo as body
import manga

out=h.motion.out/"jackky-passos"
out.mkdir(exist_ok=True)
names=h.names
skin=h.skin
dt=h.seconds/32
idx=names.index


def neutral():
    # Reorientar os dois segmentos a partir do plano de flexão já verificado.
    # Os ossos auxiliares e dedos acompanham o respectivo segmento.
    frame=copy.deepcopy(h.rest)
    source=h.run[0]
    for suffix,sign in (("_r",-1),("_l",1)):
        arm,elbow,wrist=[idx(k+suffix) for k in ("upperarm","lowerarm","hand")]
        a,b,c=[np.array(source[i][0]) for i in (arm,elbow,wrist)]
        start=np.array(frame[arm][0])
        u=body.unit(np.array([(.30 if sign==1 else .56)*sign,-.11,-1.]))
        v=body.unit(np.array([(.22 if sign==1 else .48)*sign,.22,-1.]))
        middle=start+u*np.linalg.norm(b-a)
        for k,pose,src in zip(names,frame,source):
            if not k.endswith(suffix):
                continue
            if k.startswith("upperarm"):
                old,new,axis,direction=a,start,b-a,u
            elif k.startswith(("lowerarm","hand","index","middle","thumb","ring","pinky")):
                old,new,axis,direction=b,middle,c-b,v
            else:
                continue
            # Alinhar primeiro a flexão no plano sagital para não torcer a manga.
            theta=np.arctan2(direction[1],-direction[2])-np.arctan2(axis[1],-axis[2])
            swing=np.array(Matrix.Rotation(theta,3,"X"))
            rot=h.tr.align(swing@axis,direction)@swing
            if suffix=="_r" and k.startswith("upperarm"):
                rot=np.array(Matrix.Rotation(np.deg2rad(27),3,Vector(u)))@rot
            pose[0]=(new+rot@(src[0]-old)).tolist()
            q=Matrix(rot@skin.mat(src)[:3,:3]).to_quaternion()
            pose[1]=[q.x,q.y,q.z,q.w]
    return frame


rest=neutral()
h.ground(rest,0)
stop=h.brake(rest)
run=h.run
def steps(frame,phase,amount):
    """Marcha no lugar. Dois apoios alternados por ciclo de 16 amostras."""
    for side,shift in (("r",2),("l",10)):
        x=(phase+shift)%16
        if x<=8:
            y,z=7.6-1.9*x,0.
        else:
            t=(x-8)/8
            flight=np.clip((x-9)/6,0,1)
            y=-7.6+15.2*flight*flight*(3-2*flight)
            z=5.2*np.sin(np.pi*t)**2
        # Preservar o eixo lateral e a inclinação da bota em repouso.
        # Deixar espaço para a flexão do joelho no apoio duplo.
        delta=np.array([0,y,z+1.45+.4*np.cos(np.pi*x/4)])*amount
        delta[2]+=z*(amount**.32-amount)
        hip,knee,ankle=[idx(k+side) for k in ("thigh_","calf_","foot_")]
        a,b,c=[np.array(rest[k][0]) for k in (hip,knee,ankle)]
        start=np.array(frame[hip][0])
        end=c+delta
        length=np.linalg.norm(end-start)
        u=(end-start)/length
        l1,l2=np.linalg.norm(b-a),np.linalg.norm(c-b)
        if length>=l1+l2:
            raise ValueError("Passo fora do alcance da perna "+side)
        along=(l1*l1-l2*l2+length*length)/(2*length)
        forward=np.array([0.,1.,0.])
        bend=body.unit(forward-u*np.dot(forward,u))
        # Desvanecer a correção do plano ao voltar à pose original.
        axis=body.unit(c-a)
        old=body.unit(b-a-axis*np.dot(b-a,axis))
        old=body.unit(old-u*np.dot(old,u))
        if amount<.1:
            bend=body.unit(old*(1-amount*10)+bend*amount*10)
        mid=start+u*along+bend*np.sqrt(l1*l1-along*along)
        for k,p,src in zip(names,frame,rest):
            if not k.endswith("_"+side):
                continue
            if k.startswith(("foot_","ball_")):
                p[0]=(src[0]+delta).tolist()
                p[1]=src[1][:]
            elif k.startswith(("thigh_","calf_")):
                if k.startswith("thigh_"):
                    pivot,dest,rot=a,start,h.tr.align(b-a,mid-start)
                else:
                    pivot,dest,rot=b,mid,h.tr.align(c-b,end-mid)
                q=Matrix(rot@skin.mat(src)[:3,:3]).to_quaternion()
                p[0]=(dest+rot@(src[0]-pivot)).tolist()
                p[1]=[q.x,q.y,q.z,q.w]
    h.ground(frame,0)
    return frame


def walking(phase,amount):
    pose=h.blend(rest,run[phase%16],.41*amount)
    # A pelve mantém sua referência de altura durante a resolução das pernas.
    dy=np.array(rest[idx("pelvis")][0])-pose[idx("pelvis")][0]
    for p in pose:
        p[0]=(p[0]+dy).tolist()
    return steps(pose,phase,amount)


walk=[walking(i,1.) for i in range(33)]


def transition(steps,reverse):
    result=[]
    for i in range(25):
        t=i/24
        if steps is walk:
            x=t if reverse else 1-t
            result.append(walking(i-24 if reverse else i,x*x*(3-2*x)))
            continue
        phase=-12+12*t*t if reverse else 24*(t-t*t/2)
        j=int(np.floor(phase))%16
        f=h.tr.interpolate(names,h.parents,steps[j:j+2],[phase%1])[0]
        pose=h.blend(rest,f,t if reverse else 1-t)
        h.ground(pose,0)
        result.append(pose)
    return result


clips={"Idle":[dt,[rest,rest]],"Start":[dt,transition(run,True)],"Run":[dt,run],
       "Stop":[dt,[run[-1]]+stop],"WalkStart":[dt*1.5,transition(walk,True)],
       "Walk":[dt*1.5,walk],"WalkStop":[dt*1.5,transition(walk,False)]}
sleeve=manga.sleeve(h,clips)
print("MANGA",sleeve,flush=True)
manga.fingers(h,clips)
modes={"Idle":"repouso","Run":"correr","Walk":"andar"}
checks={}
for k,(interval,frames) in clips.items():
    checks[k]=body.check(names,frames,modes.get(k,"transicao"),interval)
    print("POSTURA",k,[v["issues"] for v in checks[k].values()],flush=True)
print("REST",checks["Idle"],flush=True)
before=body.check(names,[h.rest],"repouso",dt)
print("ANTES",before,flush=True)
body.controls(names,rest)
if "palma" not in before["r"]["issues"]:
    raise RuntimeError("Regressão da mão original ignorada")

# Avaliar a barra em espaço de referência antes dos pesos, mantendo a cintura.
hem=np.array(h.hem)
orig=np.array(h.original["verts"])[hem]
drop=np.maximum(0,48-orig[:,2])
angle=np.deg2rad(56)*np.clip(drop/24,0,1)**.65*(.65+.35*np.clip((23-orig[:,1])/12,0,1))
hands={}
for side in "lr":
    bones=[i for i,k in enumerate(names) if k.endswith("_"+side) and
           k.startswith(("hand","thumb","pinky","index","middle","ring"))]
    hands[side]=h.faces(np.where(h.weights[:,bones].sum(1)>.5)[0])
regions=dict(h.regions,**hands)
body_surfaces={}
for side in "lr":
    own=[j for j,k in enumerate(names) if k.endswith("_"+side) and
         k.startswith(("hand","thumb","pinky","index","middle","ring","upperarm","lowerarm"))]
    mask=h.weights[:,own].sum(1)<.01
    body_surfaces[side]=h.tri[mask[h.tri].all(1)]

clouds=[]
hits={}
all_frames=[]
chosen=[]
levels=[]
for key,(interval,frames) in clips.items():
    if key in ("Idle","Start","Run","Stop","Walk"):
        chosen.extend([len(clouds)+i for i in {"Idle":[0],"Start":[13],"Run":[4],"Stop":[12,24],"Walk":[4]}[key]])
    for i,frame in enumerate(frames):
        bones=np.array(list(map(skin.mat,frame)))
        transform=(h.weights@(bones@h.inv)[:,:3].reshape(len(names),12)).reshape(-1,3,4)
        t=i/(len(frames)-1)
        rate=1 if key in ("Run","Walk") else (0 if key=="Idle" else (t if key.endswith("Start") else 1-t))
        rate=min(1,max(0,rate*1.45))
        rate=rate*rate*(3-2*rate)
        if key.startswith("Walk"):
            rate*=.55
        level=.10+.90*rate
        points=h.points.copy()
        points[hem,0]=orig[:,0]+rate*(points[hem,0]-orig[:,0])
        if key.startswith("Walk"):
            # O painel esquerdo invade a coxa na marcha. O direito já tem
            # folga junto à perna e precisa deixar espaço para a mão.
            knee=bones[idx("calf_l"),1,3]
            reach=np.clip((knee-rest[idx("calf_l")][0][1])/6,0,1)
            wing=np.clip((orig[:,0]-4)/7,0,1)*np.clip((orig[:,1]-21)/6,0,1)
            points[hem,0]+=wing*reach*2.8*np.clip(drop/5,0,1)
        points[hem,1]=orig[:,1]-drop*np.sin(angle*level)
        points[hem,2]=orig[:,2]+drop*(1-np.cos(angle*level))
        xyz=np.einsum("nij,nj->ni",transform,points)
        for label,surface in regions.items():
            pairs=h.tr.contacts.pairs(xyz,h.cloth,surface)
            if pairs and (key=="Idle" or i==12):
                centers=xyz[surface[[b for a,b in pairs]]].mean((0,1))
                print("INTER",label,centers,flush=True)
            count=len(pairs)
            if count:
                hits.setdefault(key+"_"+label,{})[i]=count
        for side,surface in hands.items():
            count=h.tr.contacts.overlap(xyz,surface,body_surfaces[side])
            if count:
                hits.setdefault(key+"_corpo_"+side,{})[i]=count
        clouds.append(xyz)
        all_frames.append(frame)
        levels.append(level)
print("TECIDO",hits,flush=True)
# Conferir o antepé no ciclo estacionário. Nas transições a velocidade varia.
probe=dict(h.data,clips={"Walk":[32*clips["Walk"][0],walk]})
gait=h.motion.analyze(probe,"Walk",1)
print("MARCHA",gait["issues"],flush=True)

skin.sheet(h.data,all_frames,chosen,out/"poses.png",clouds)

# As mesmas posições de vértices alimentam os testes e a prévia.
ranges={}
cursor=0
for key,(interval,frames) in clips.items():
    ranges[key]=clouds[cursor:cursor+len(frames)]
    cursor+=len(frames)
# A prévia usa chaves lineares. Conferir o ponto médio de cada par
# com a geometria final, incluindo a abertura da barra.
def check_intervals():
    from mathutils.bvhtree import BVHTree
    surfaces={"barra":h.cloth,**regions}
    surfaces.update({"corpo_"+s:v for s,v in body_surfaces.items()})
    tests=[("barra",key) for key in regions]+[(s,"corpo_"+s) for s in hands]
    bounds={}
    for key,faces in surfaces.items():
        ids,local=np.unique(faces.ravel(),return_inverse=True)
        bounds[key]=(ids,local.reshape(-1,3).tolist())
    problems={}
    count=0
    gap=0.
    for k,seq in ranges.items():
        for i,(a,b) in enumerate(zip(seq,seq[1:])):
            xyz=(a+b)*.5
            if k.startswith("Walk"):
                gap=max(gap,abs(float(min(xyz[foot,2].min() for foot in h.feet))))
            trees={}
            def tree(key):
                if key not in trees:
                    ids,faces=bounds[key]
                    trees[key]=BVHTree.FromPolygons(xyz[ids].tolist(),faces,all_triangles=True)
                return trees[key]
            for x,y in tests:
                if tree(x).overlap(tree(y)):
                    problems.setdefault(k+"_"+x+"_"+y,[]).append(i+.5)
            count+=1
    return dict(samples=count,contacts=problems,walk_gap_cm=gap)


mid=check_intervals()
print("INTERVALOS",mid,flush=True)
h.data["clips"]={k:[dt_k*(len(f)-1),f] for k,(dt_k,f) in clips.items()}
(out/"JackkySmart.json").write_text(json.dumps(h.data,allow_nan=False))
skin.root=out
skin.audit("JackkySmart",ranges)
warnings={k:r["warnings"] for k,r in skin.report.items() if r["warnings"]}
print("PELE",{k:v[:1] for k,v in warnings.items()},flush=True)
support={}
for name in ("WalkStart","Walk","WalkStop"):
    soles=np.array([[x[mask,2].min() for mask in h.feet] for x in ranges[name]])
    support[name]=dict(advance=h.slide(clips[name][1],soles),
                       gap_cm=float(abs(soles.min(axis=1)).max()))
print("SOLO",support,flush=True)
joins={}
timeline=["Idle","Start","Run","Stop","Idle","WalkStart","Walk","WalkStop","Idle"]
for a,b in zip(timeline,timeline[1:]):
    joins[a+"_"+b]=float(np.linalg.norm(ranges[a][-1]-ranges[b][0],axis=1).max())
print("EMENDAS",joins,flush=True)
review=bool(any(v["total"][1]>=v["total"][0] for v in sleeve.values()) or mid["contacts"] or mid["walk_gap_cm"]>.3 or gait["issues"] or any(r["gap_cm"]>.1 or max(r["advance"].values())>1 for r in support.values()) or max(joins.values())>.01 or hits or warnings or any(r["issues"] for pair in checks.values() for r in pair.values()))
report=dict(sleeve=sleeve,mid=mid,gait=gait,support=support,joins_cm=joins,status="REVER" if review else "Sem alerta",frames=len(clouds),before=before,
            checks=checks,contacts=hits,skin=skin.report,hem_curve=levels)
(out/"relatorio.json").write_text(json.dumps(report,allow_nan=False,indent=2),encoding="utf8")
(out/"poses.json").write_text(json.dumps(dict(clips=h.data["clips"],hem_curve=levels),allow_nan=False),encoding="utf8")
def preview():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    mesh=bpy.data.meshes.new("Jackky Smart LOD0")
    center=np.array(h.data["bounds"][0])
    mesh.from_pydata((clouds[0]-center).tolist(),[],h.tri.tolist())
    mesh.update()
    obj=bpy.data.objects.new("Jackky · ensaio interno de postura",mesh)
    scene.collection.objects.link(obj)
    scene.render.fps=256
    scene.render.fps_base=5
    obj.shape_key_add(name="Base")
    # Um único relógio linear evita extrapolação das poses entre chaves.
    keys=mesh.shape_keys
    keys.use_relative=False
    bpy.context.preferences.edit.keyframe_new_interpolation_type='LINEAR'
    time=1
    keys.eval_time=0.
    keys.keyframe_insert("eval_time",frame=time)
    for key in ("Start","Run","Stop","WalkStart","Walk","WalkStop"):
        if key in ("Start","WalkStart"):
            time+=26
            keys.keyframe_insert("eval_time",frame=time)
        scene.timeline_markers.new(key,frame=time)
        for i,xyz in enumerate(ranges[key][1:],1):
            shape=obj.shape_key_add(name=f"{key} {i:02}",from_mix=False)
            shape.interpolation="KEY_LINEAR"
            shape.data.foreach_set("co",(xyz-center).astype("f").ravel())
            time+=round(clips[key][0]*scene.render.fps/scene.render.fps_base)
            keys.eval_time=shape.frame
            keys.keyframe_insert("eval_time",frame=time)
    scene.frame_end=time+26
    scene.frame_set(1)
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            view=area.spaces.active.region_3d
            view.view_location=(0,0,0)
            view.view_distance=155
            view.view_rotation=Vector((.25,-1,-.05)).to_track_quat("-Z","Y")
    # Conferir se o relógio efetivamente reproduz as poses gravadas.
    scene.frame_set(29)
    if abs(keys.eval_time-10)>.001:
        raise RuntimeError("Relógio da prévia divergente")
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out/"Jackky-Postura.blend"))

if not review:
    preview()
print("TRANSFERENCIA_OK",report["status"],flush=True)
