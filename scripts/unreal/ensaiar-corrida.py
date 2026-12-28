"""Ensaio offline, sem importação no jogo. Usa as poses exportadas do Editor."""
import json
import importlib.util
import sys
sys.dont_write_bytecode=True
from pathlib import Path
import numpy as np
from mathutils import Matrix, Vector
import bpy

here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("skin", here/"validar-malhas-atlas.py")
skin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
out = here.parents[1]/"build/qa-p2/pve08"
def read(path):
    return json.loads(path.read_text(encoding="utf8"))
rigs = read(out/"rigs.json")["rigs"]
def rig(key):
    return rigs["/Game/Characters/"+key]["bones"]
parents = rig("Elenco/JackkySmart/SK_JackkySmart")
assert parents == rig("Lobo/Jovem/SK_LoboJovem")
src = read(skin.root/"LoboJovem.json")
dst = read(skin.root/"JackkySmart.json")
names = dst["names"]
assert set(names)==set(src["names"])==set(parents)
duration, run = src["clips"]["AN_LoboJovem_Run"]
# A referência tem o antebraço dobrado. Partir da pose aberta do gesto aprovado.
neutral = dict(zip(names,map(skin.mat,dst["clips"]["AN_Jackky_Agree"][1][0])))
def point(m,k):
    return m[k][:3,3]
def pack(m):
    p,q,s = Matrix(m).decompose()
    return [list(p),[q.x,q.y,q.z,q.w],list(s)]
def align(a,b):
    return np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())
def transfer(frame):
    wolf = dict(zip(src["names"],map(skin.mat,frame)))
    rotations = {}
    for side,sign in [('l',1),('r',-1)]:
        for start,end in [('thigh','calf'),('calf','foot'),('foot','ball')]:
            a,b = [k+'_'+side for k in [start,end]]
            direction = point(wolf,b)-point(wolf,a)
            rotations[a] = align(point(neutral,b)-point(neutral,a),direction)
        # O eixo de flexão vem da frente dos pés (+Y), não da pose do gesto.
        upper, elbow, hand, index, pinky, thigh, knee = [
            k+'_'+side for k in ('upperarm','lowerarm','hand','index_01','pinky_01','thigh','calf')]
        stride = point(wolf,knee)-point(wolf,thigh)
        swing = np.clip(-np.arctan2(stride[1],-stride[2]),-.91,.91)
        angle = -.36 + .86*swing
        bend = 1.38 + .16*swing
        arm = np.array([sign*.82,np.sin(angle),-np.cos(angle)])
        fore = np.array([sign*.36,np.sin(angle+bend),-np.cos(angle+bend)])
        def basis(axis, edge):
            z = axis/np.linalg.norm(axis)
            x = np.cross(edge,z)
            x /= np.linalg.norm(x)
            return np.column_stack((x,np.cross(z,x),z))
        rotations[upper] = align(point(neutral,elbow)-point(neutral,upper),arm)
        rotations[elbow] = basis(fore,-arm)@basis(
            point(neutral,hand)-point(neutral,elbow),
            point(neutral,index)-point(neutral,pinky)).T
        if side=='r':
            # Distribuir a pronação sem carregar toda a torção no cotovelo.
            rotations[hand] = rotations[elbow].copy()
            from mathutils import Quaternion
            rotations[upper] = np.array(Quaternion(Vector(arm).normalized(),np.deg2rad(55)).to_matrix())@rotations[upper]
            rotations[elbow] = np.array(Quaternion(Vector(fore).normalized(),np.deg2rad(-57)).to_matrix())@rotations[elbow]
    rotations['spine_01']=align(point(neutral,'head')-point(neutral,'spine_01'),
                                 point(wolf,'head')-point(wolf,'spine_01'))
    result = {}
    for k in names:
        parent=parents[k]
        m=neutral[k].copy()
        if parent in parents:
            m[:3,3]=point(result,parent)+rotations[parent]@(point(neutral,k)-point(neutral,parent))
        if k=='pelvis':
            m[2,3]+=(point(wolf,k)[2]-99)*.54
        if '_twist_' in k:
            rotations[k]=rotations[k.split('_twist_')[0]+'_'+k[-1]]
        rotations.setdefault(k,rotations.get(parent,np.eye(3)))
        m[:3,:3]=rotations[k]@m[:3,:3]
        result[k]=m
    return [pack(result[k]) for k in names]

frames=[transfer(f) for f in run]
frames[-1]=frames[0]
clip="AN_Jackky_Run_Test"
dst['clips']={clip:[duration,frames]}
# Suavizar apenas a transição dos pesos inferiores na cópia.
n=len(dst['weights'])
weights=np.zeros((n,len(names)))
for i,row in enumerate(dst['weights']):
    for name,w in row.items():weights[i,names.index(name)]=w
v=np.array(dst['verts'])
lut={tuple(x):i for i,x in enumerate(v[:n])}
link=np.array(list(range(n))+[lut[tuple(x)] for x in v[n:]])
tri=link[np.array(dst['tris'])]
v=v[:n]
edges=np.vstack([tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]]])
a,b=np.unique(np.vstack([edges,edges[:,::-1]]),axis=0).T
legs=np.array([k.startswith(('thigh','calf','foot','ball')) for k in names])
mask=(np.bincount(a,minlength=n)>0)&(weights[:,legs].sum(1)>.01)&(v[:,2]<57)
for _ in range(20):
    avg=np.zeros_like(weights)
    np.add.at(avg,a,weights[b])
    weights[mask]=avg[mask]/np.maximum(1,np.bincount(a,minlength=n)[mask,None])
weights[np.arange(n)[:,None],np.argsort(weights,axis=1)[:,:-8]]=0
weights[weights<.001]=0
assert np.all(weights.sum(1)>0)
weights/=weights.sum(1)[:,None]
# Ilha da barra abaixo da cintura. Bloquear se a topologia mudar.
def island(seed,height=50):
    todo=[seed]
    seen={seed}
    while todo:
        i=todo.pop()
        for j in adjacency[i]:
            if j not in seen and v[j,2]<=height:
                seen.add(j)
                todo.append(j)
    return sorted(seen)
adjacency=[[] for _ in v]
for i,j in zip(a,b):
    adjacency[i].append(j)
hem=island(0)
if len(hem)!=564 or len(island(580))!=1352:
    raise ValueError("Remapear barra e pernas do Jackky")
from mathutils.bvhtree import BVHTree
cloth=tri[np.isin(tri,hem).all(1)]
lower=tri[np.isin(tri,island(580)+island(143)+island(8497)+island(16)+island(8498)).all(1)]
def overlaps(x):
    tree=lambda t:BVHTree.FromPolygons(x,t,all_triangles=True)
    return len(tree(cloth).overlap(tree(lower)))
def contacts(w):
    result=[]
    for frame in frames:
        m=np.array(list(map(skin.mat,frame)))@np.linalg.inv(np.array(list(map(skin.mat,dst['ref']))))
        x=np.einsum('nij,nj->ni',(w@m[:,:3].reshape(len(names),12)).reshape(-1,3,4),np.column_stack((v,np.ones(n))))
        result.append(overlaps(x))
    return result
before=contacts(weights)
# A cintura segue a pelve. Conservar parte do movimento das pernas na barra.
influence=np.clip((50-v[hem,2])/10,0,1)*.98
weights[hem]*=1-influence[:,None]
weights[hem,names.index('pelvis')]+=influence
# Curvar a barra para trás, preservando o comprimento dos painéis verticais.
drop=np.maximum(0,48-v[hem,2])
angle=np.deg2rad(56)*np.clip(drop/24,0,1)**.65
back=np.clip((23-v[hem,1])/12,0,1)
angle*=.65+.35*back
v[hem,0]+=np.tanh((v[hem,0]-4)/6)*np.minimum(1,drop/12)*2
v[hem,1]-=drop*np.sin(angle)
v[hem,2]+=drop*(1-np.cos(angle))
# A cauda é uma ilha distinta, presa à pelve e não à passada das coxas.
tailids=island(2864,60)
if len(tailids)!=485:raise ValueError("Remapear cauda")
weights[tailids]=0
weights[tailids,names.index("pelvis")]=1
v[tailids,2]+=np.clip((15-v[tailids,1])/10,0,1)*3
dst["verts"]=v[link].tolist()
weights[np.arange(n)[:,None],np.argsort(weights,axis=1)[:,:-8]]=0
weights/=weights.sum(1)[:,None]
after=contacts(weights)
if any(after):
    raise RuntimeError('Contato da barra com a perna')
tail=tri[np.isin(tri,tailids).all(1)]
# Raiz inserida na cintura. Acompanhar também a área livre da cauda.
tip=tail[(v[tail,1]<10).all(1)]
if not len(tail):raise RuntimeError('Rever ilha traseira')
print("BARRA",sum(before),max(before),sum(after),max(after),flush=True)

dst['weights']=[{names[j]:row[j] for j in np.flatnonzero(row)} for row in weights]
inv=np.linalg.inv(np.array(list(map(skin.mat,dst['ref']))))
center,extent=np.array(dst['bounds'])
radius=np.linalg.norm(extent[:2]+np.abs(center[:2]))
tangent=np.tan(np.deg2rad(19))
distance=max(100,max(extent[2],radius)*1.18/tangent+radius*.25)
pitch=np.arctan2(extent[2]*.04,distance)
c,s=np.cos(pitch),np.sin(pitch)
feet=[weights[:,[names.index(p+'_'+side) for p in ('foot','ball')]].sum(1)>.5 for side in ('l','r')]
tip_contacts=[]
rear_contacts=[]
clouds=[]
support=[]
peak=0
for frame in frames:
    m=np.array(list(map(skin.mat,frame)))@inv
    transforms=weights@m[:,:3].reshape(len(names),12)
    xyz=np.einsum('nij,nj->ni',transforms.reshape(-1,3,4),np.column_stack((v,np.ones(n))))
    zmin=min(xyz[foot,2].min() for foot in feet)
    delta=-float(zmin)
    xyz[:,2]+=delta
    for p in frame:p[0][2]+=delta
    support.append([float(xyz[foot,2].min()) for foot in feet])
    clouds.append(xyz)
    tip_contacts.append(len(BVHTree.FromPolygons(xyz,cloth,all_triangles=True).overlap(
        BVHTree.FromPolygons(xyz,tip,all_triangles=True))))
    rear_contacts.append(len(BVHTree.FromPolygons(xyz,cloth,all_triangles=True).overlap(
        BVHTree.FromPolygons(xyz,tail,all_triangles=True))))
    rel=xyz-center
    r=np.linalg.norm(rel[:,:2],axis=1)
    z=rel[:,2]
    depth=distance/c-z*s
    assert np.all(depth>r*c)
    peak=max(peak,float(np.max([r/np.sqrt(depth**2-(r*c)**2),*[np.abs(z*c+y*s)/(depth+y*c) for y in (r,-r)]])/tangent))
skin.root=out
(out/'JackkySmart.json').write_text(json.dumps(dst))
skin.audit('JackkySmart')
report=skin.report[clip]
report['hem']=dict(before=before,after=after)
report['rear_contacts']=rear_contacts
report['tip_contacts']=tip_contacts
print('REAR',max(rear_contacts),max(tip_contacts))
report['support_cm']=support
report['margin_px']=(1-peak)*256
report['loop_cm']=float(np.linalg.norm(clouds[-1]-clouds[0],axis=1).max())
print("apoios",np.argmin(support,axis=1),"margem",report['margin_px'],flush=True)
(out/'resultado.json').write_text(json.dumps(report,indent=2))
print(report['wrists'],report['sleeves'],flush=True)

# Verificar orientação em coordenadas reais após a transferência.
report['orientation']={}
for side in ('l','r'):
    def track(name):
        return np.array([f[names.index(name+'_'+side)][0] for f in frames])
    arm=track('lowerarm')-track('upperarm')
    fore=track('hand')-track('lowerarm')
    flex=np.cross(arm,fore)[:,0]
    edge=track('index_01')-track('pinky_01')
    thumb=track('thumb_02')-track('pinky_01')
    def facing(axis):
        return np.cross(fore,axis)[:,0]
    stride=track('calf')[:,1]-track('thigh')[:,1]
    phase=float(np.corrcoef(stride,arm[:,1])[0,1])
    report['orientation'][side]=dict(min_bend=float(flex.min()),min_index=float(facing(edge).min()),
                                   min_thumb=float(facing(thumb).min()),phase=phase)
    bad=np.flatnonzero((flex<=0)|(facing(edge)<=0)|(facing(thumb)<=0))
    if len(bad) or not phase<-.7:
        report['warnings'].append(dict(side=side,orientation_frames=bad.tolist(),phase=phase))
(out/'resultado.json').write_text(json.dumps(report,indent=2))
print(report['orientation'])
if any(rear_contacts) or report['warnings'] or peak>=1 or len(set(np.argmin(support,axis=1)))<2 or report['loop_cm']>.01:
    raise RuntimeError('Rever resultado.json')
# Prévia geométrica da pele avaliada, sem alterar o rig de produção.
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
mesh=bpy.data.meshes.new('Jackky Smart LOD0')
mesh.from_pydata(clouds[0].tolist(),[],tri.tolist())
mesh.update()
obj=bpy.data.objects.new('Jackky - corrida experimental',mesh)
scene.collection.objects.link(obj)
scene.render.fps=32
scene.render.fps_base=32*duration/(len(frames)-1)
scene.frame_start=1
scene.frame_end=len(frames)-1
obj.shape_key_add(name='Base')
for i,xyz in enumerate(clouds[1:-1],2):
    key=obj.shape_key_add(name=f'Pose {i}')
    key.data.foreach_set('co',xyz.astype('f').ravel())
    for j,value in [(i-1,0),(i,1),(i+1,0)]:
        key.value=value
        key.keyframe_insert('value',frame=j)
scene.frame_set(1)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active.region_3d
        view.view_location=center
        view.view_distance=165
        view.view_rotation=Vector((.35,-1,-.1)).to_track_quat('-Z','Y')
scene.render.fps=32
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Jackky-Barra.blend'))

# Prancha de leitura, sem salvar câmeras ou duplicatas no editável.
obj.hide_render=True
for i,index in enumerate([0,4,8,12,16,20,24,28]):
    geo=bpy.data.meshes.new('pose')
    geo.from_pydata((clouds[index]-center).tolist(),[],tri.tolist())
    pose=bpy.data.objects.new('amostra',geo)
    scene.collection.objects.link(pose)
    pose.location=((i%4-1.5)*100,0,55 if i<4 else -55)
    pose.rotation_euler.z=3.14 if i<4 else 1.57
cam=bpy.data.cameras.new('Leitura')
cam.type='ORTHO'
cam.ortho_scale=400
scene.camera=bpy.data.objects.new('Leitura',cam)
scene.collection.objects.link(scene.camera)
scene.camera.location=(0,-500,0)
scene.camera.rotation_euler.x=np.pi/2
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.show_cavity=True
scene.display.shading.color_type='SINGLE'
scene.render.resolution_x=1020
scene.render.resolution_y=660
scene.render.resolution_percentage=100
scene.render.filepath=str(out/'barra.png')
bpy.ops.render.render(write_still=True)
