"""Blender em segundo plano. Avalia a pele no LOD0 com as poses da Unreal."""
import json
import numpy as np
from pathlib import Path
from mathutils import Quaternion,Matrix,Vector
from mathutils.bvhtree import BVHTree
def mat(p):
    t,q,s=p
    return np.array(Matrix.LocRotScale(Vector(t),Quaternion((q[3],*q[:3])),Vector(s)))
root=Path(__file__).resolve().parents[2]/'build/qa-p1'
def audit(tag,clouds=None):
    d=json.loads((root/(tag+'.json')).read_text())
    v=np.array(d['verts']);tri=np.array(d['tris'])
    n=len(d['weights'])
    names=d['names']
    ids={k:i for i,k in enumerate(names)}
    bind=np.array(list(map(mat,d['ref'])))
    inv=np.linalg.inv(bind)
    # GeometryScript acrescenta cópias de vértices não manifold ao fim do vetor.
    lut={tuple(x):i for i,x in enumerate(v[:n])}
    link=np.array(list(range(n))+[lut[tuple(x)] for x in v[n:]])
    tri=link[tri]
    v=v[:n]
    weights=d['weights']
    w=np.zeros((n,len(names)))
    for i,row in enumerate(weights):
        for name,wt in row.items(): w[i,ids[name]]=wt
    edges=np.unique(np.sort(np.vstack((tri[:,[0,1]],tri[:,[1,2]],tri[:,[2,0]])),axis=1),axis=0)
    def lengths(x):return np.linalg.norm(x[edges[:,0]]-x[edges[:,1]],axis=1)
    rest=lengths(v)

    groups=[set() for _ in v]
    for a,b in edges:groups[a].add(b);groups[b].add(a)
    parts=[];seen=set()
    for i in range(n):
        if i in seen:continue
        todo=[i];seen.add(i);part=[]
        while todo:
            z=todo.pop();part.append(z)
            for j in groups[z]:
                if j not in seen:seen.add(j);todo.append(j)
        parts.append(part)
    def arm_index(bone):
        for side,(prefix,suffix) in enumerate([('Left','_l'),('Right','_r')],1):
            if tag=='GibV02':
                if bone.startswith(tuple(prefix+k for k in ('Arm','ForeArm','Hand'))):return side
            elif bone.endswith(suffix) and bone.split('_')[0] in ('hand','upperarm','lowerarm','thumb','index','pinky','middle','ring'):
                return side
        return 0
    limb=np.array([arm_index(b) for b in names])
    lab=limb[w.argmax(1)]
    gib=tag=='GibV02'
    # Ilhas das mãos mapeadas nestas duas topologias. Excluir junções naturais do ombro.
    labels=lab[tri]
    body=tri[(labels==0).all(1)]
    hand=np.zeros(n,dtype=int)
    for p in parts:
        if len(p) in ((954,957) if gib else (809,798)):hand[p]=lab[p]
    if sorted(np.count_nonzero(hand==j) for j in (1,2)) != ([954,957] if gib else [798,809]):raise ValueError('Remapear mãos '+tag)
    arms=[tri[(hand[tri]==j).all(1)] for j in (1,2)]
    def collisions(x):
        result=[]
        points=x[body]
        for a in arms:
            target=x[a].reshape(-1,3)
            mask=np.where(((points.max(1)>=target.min(0)) & (points.min(1)<=target.max(0))).all(1))[0]
            tree=BVHTree.FromPolygons(x,body[mask],all_triangles=True)
            result.append({(int(mask[i]),j) for i,j in tree.overlap(BVHTree.FromPolygons(x,a,all_triangles=True))})
        return result
    # Jackky Smart LOD0. Localize a seção da pele e as duas ilhas do punho de roupa.
    wrists=[]
    if tag=='JackkySmart':
        for side,suffix,sizes in [(1,'l',(233,179)),(2,'r',(241,175))]:
            fore,palm,finger=(ids[k+'_'+suffix] for k in ('lowerarm','hand','middle_01'))
            center=bind[palm,:3,3]
            ring=np.flatnonzero((hand==side)&(np.linalg.norm(v-center,axis=1)<4.4))
            cuffs=[p for p in parts if len(p) in sizes and np.min(np.linalg.norm(v[p]-center,axis=1))<7]
            if len(ring)<12 or sorted(map(len,cuffs))!=sorted(sizes):
                raise ValueError('Remapear pulso '+suffix)
            cloth=tri[np.isin(tri,np.concatenate(cuffs)).all(1)]
            axis=Vector(bind[palm,:3,:3].T@(bind[finger,:3,3]-center)).normalized()
            local=Matrix((inv[fore]@bind[palm])[:3,:3]).to_quaternion()
            wrists.append((fore,palm,ring,np.linalg.pinv(v[ring]-v[ring].mean(0)),axis,local,cloth))
    def wrist_metrics(frame,x,j):
        fore,palm,ring,fit,axis,local,cloth=wrists[j]
        def rotation(i):
            a,b,c,d=frame[i][1]
            return Quaternion((d,a,b,c)).normalized()
        delta=local.inverted()@rotation(fore).inverted()@rotation(palm)
        twist=abs(float(np.degrees(2*np.arctan2(abs(Vector((delta.x,delta.y,delta.z)).dot(axis)),abs(delta.w)))))
        # Determinante do ajuste afim local. Inversão ou colapso podem ocorrer sem estirar arestas.
        volume=float(np.linalg.det(fit@(x[ring]-x[ring].mean(0))))
        sleeve=BVHTree.FromPolygons(x,cloth,all_triangles=True)
        contacts=len(sleeve.overlap(BVHTree.FromPolygons(x,arms[j],all_triangles=True)))
        return twist,volume,contacts
    # Arestas podem encolher sem ultrapassar o limite de alongamento.
    # Medir a mistura das transformações junto ao cotovelo e a folga do punho.
    from mathutils.kdtree import KDTree
    def cuff_gap(x,skin,cuff):
        tree=KDTree(len(skin))
        for i in skin:tree.insert(x[i],int(i))
        tree.balance()
        return float(np.percentile([tree.find(x[i])[2] for i in cuff],95))
    sleeves=[]
    for j,(prefix,suffix) in enumerate([('Left','l'),('Right','r')]):
        bones=(prefix+'Arm',prefix+'ForeArm',prefix+'Hand') if gib else (
            'upperarm_'+suffix,'lowerarm_'+suffix,'hand_'+suffix)
        upper,fore,palm=(ids[k] for k in bones)
        elbow=bind[fore,:3,3]
        center=bind[palm,:3,3]
        length=np.linalg.norm(center-elbow)
        zone=(np.linalg.norm(v-elbow,axis=1)<min(6.,length*.5))
        blend=w[zone & ((w[:,upper]+w[:,fore])>.001)]
        active=np.flatnonzero(blend.any(0))
        skin=np.unique(arms[j])
        if gib:
            # Manga contínua no corpo do Gib. Recorte distal do antebraço.
            body_ids=np.asarray(max(parts,key=len))
            cuff=body_ids[(w[body_ids,fore]>.5)&(np.linalg.norm(v[body_ids]-center,axis=1)<length*.48)]
        else:
            cuff=np.unique(wrists[j][-1])
            # O lado do cotovelo assenta na manga, não na pele nua.
            # Considerar ambos os suportes apenas na região do próprio braço.
            body_ids=np.asarray(max(parts,key=len))
            support=body_ids[(lab[body_ids]==j+1)&(np.linalg.norm(v[body_ids]-elbow,axis=1)<.75*length)]
            if len(support)<12:raise ValueError('Remapear suporte da manga '+tag+' '+suffix)
            skin=np.union1d(skin,support)
        if len(cuff)<12 or len(blend)<10:raise ValueError('Remapear manga '+tag+' '+suffix)
        # Folga medida entre vértices, em cm. A abertura direita do Jackky
        # já é excessiva no repouso importado. Limite próprio para o gesto.
        limit=cuff_gap(v,skin,cuff)+.8
        if not gib and suffix=='r':limit=min(limit,2.5)
        sleeves.append((blend[:,active],active,skin,cuff,limit))
    def sleeve_metrics(m,x,region):
        blend,active,skin,cuff,limit=region
        linear=blend@m[active,:3,:3].reshape(len(active),9)
        compression=float(np.linalg.det(linear.reshape(-1,3,3)).min())
        return compression,cuff_gap(x,skin,cuff)
    baseline=collisions(v)
    print("base",[len(s) for s in baseline])
    influences=[(j,np.flatnonzero(w[:,j]>0)) for j in np.flatnonzero(w.any(0))]
    def deform(m):
        result=np.zeros_like(v)
        for j,i in influences:
            result[i]+=(v[i]@m[j,:3,:3].T+m[j,:3,3])*w[i,j,None]
        return result
    for clip,(duration,frames) in d['clips'].items():
        peak=0.
        max_hits=[0,0]
        findings=[]
        samples=[]
        sleeve_samples=[]
        # A concordância tem mão aberta. A reverência permite punho fechado.
        palm_samples=[]
        if tag=='JackkySmart' and clip=='AN_Jackky_Agree':
            fore,palm=wrists[1][:2]
            center=bind[palm,:3,3]
            def unit(v):return v/np.linalg.norm(v)
            axis=unit(unit(center-bind[fore,:3,3])+unit(bind[ids['middle_01_r'],:3,3]-center))
            distance=(v-center)@axis
            region=(hand==2)&(distance>-4)&(distance<5.5)
            palm_edges=region[edges].all(1)&(rest>1.e-5)
            if palm_edges.sum()<50:raise ValueError('Remapear palma direita')
            digits=[ids[finger+'_01_r'] for finger in ('thumb','index','middle','ring','pinky')]
        for i,frame in enumerate(frames):
            m=np.array(list(map(mat,frame)))@inv
            x=deform(m) if clouds is None else clouds[clip][i]
            if not np.isfinite(x).all():raise ValueError('Coordenadas inválidas '+clip)
            delta=lengths(x)-rest
            edge=edges[delta.argmax()]
            peak=max(peak,float(delta.max()))
            if tag=='JackkySmart' and clip=='AN_Jackky_Agree':
                # Rotações relativas à pose de referência, sem a rotação global da mão.
                rotations=m[palm,:3,:3].T@m[digits,:3,:3]
                traces=np.trace(rotations,axis1=1,axis2=2)
                angle=float(np.degrees(np.arccos(np.clip((traces.min()-1)/2,-1,1))))
                stretch=float(np.percentile(1+delta[palm_edges]/rest[palm_edges],99))
                palm_samples.append((angle,stretch))
                if angle>120 or stretch>1.85:
                    findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),
                                         finger_angle_deg=angle,palm_stretch_p99=stretch))
            hit=[len(a) for a in collisions(x)]
            max_hits=list(map(max,hit,max_hits))
            metrics=[wrist_metrics(frame,x,j) for j in range(len(wrists))]
            samples.append(metrics)
            readings=[sleeve_metrics(m,x,r) for r in sleeves]
            sleeve_samples.append(readings)
            for j,(compression,gap) in enumerate(readings):
                if compression<.40 or gap>sleeves[j][-1]:
                    findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),
                        side=('left','right')[j],elbow_min_det=compression,cuff_gap_p95_cm=gap))
            if any(t>90 or volume<0.45 or volume>1.5 or contacts for t,volume,contacts in metrics):
                findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),wrists=metrics))
            if max(hit) or delta.max()>5.0:
                findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),pairs=hit,stretch=float(delta.max()),edge=edge.tolist(),region=[names[w[j].argmax()] for j in edge]))
        report[clip]=dict(peak=peak,contacts=max_hits,frames=len(frames),rest=[len(x) for x in baseline],warnings=findings)
        if palm_samples:
            angles,stretches=np.array(palm_samples).T
            report[clip]['right_palm']=dict(max_finger_angle_deg=float(angles.max()),
                angle_frame=int(angles.argmax()),max_stretch_p99=float(stretches.max()),
                stretch_frame=int(stretches.argmax()))
        report[clip]['sleeves']={}
        for j,side in enumerate(('left','right')):
            det,gap=np.asarray(sleeve_samples)[:,j].T
            report[clip]['sleeves'][side]=dict(elbow_min_det=float(det.min()),elbow_frame=int(det.argmin()),
                max_cuff_gap_p95_cm=float(gap.max()),gap_frame=int(gap.argmax()),limit_cm=sleeves[j][-1])
        if wrists:
            summary={}
            for j,side in enumerate(('left','right')):
                t,vol,c=np.asarray(samples)[:,j].T
                summary[side]=dict(max_twist_deg=float(t.max()),twist_frame=int(t.argmax()),
                                   min_volume_ratio=float(vol.min()),volume_frame=int(vol.argmin()),
                                   max_cuff_contacts=int(c.max()))
            report[clip]['wrists']=summary
        print('QA',clip,round(peak,2),len(findings),findings[:1])
def sheet(data, frames, chosen, path, clouds=None):
    import bpy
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
    inv = np.linalg.inv(np.array(list(map(mat,data["ref"]))))
    size = 0.
    objects = []
    for i in chosen:
        if clouds is not None:
            xyz = clouds[i]
        else:
            bones = np.array(list(map(mat,frames[i])))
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


def audit_young_wolf(data=None,clip="AN_LoboJovem_Run"):
    """Simula o pivô da vitrine e o pior enquadramento ao girar o LOD0."""
    if data is None:
        data=json.loads((root/'LoboJovem.json').read_text())
    names=data['names']
    pelvis=names.index('pelvis')
    bind=np.array(list(map(mat,data['ref'])))
    inv=np.linalg.inv(bind)
    n=len(data['weights'])
    v=np.column_stack((data['verts'][:n],np.ones(n)))
    weights=np.zeros((n,len(names)))
    for i,row in enumerate(data['weights']):
        for name,value in row.items():
            weights[i,names.index(name)]=value
    center,extent=np.array(data['bounds'])
    radius=np.linalg.norm(extent[:2]+np.abs(center[:2]))
    tangent=np.tan(np.deg2rad(19))
    distance=max(100,max(extent[2],radius)*1.18/tangent+radius*.25)
    pitch=np.arctan2(extent[2]*.04,distance)
    c,s=np.cos(pitch),np.sin(pitch)
    def projected(points):
        xyz=points-center
        r=np.linalg.norm(xyz[:,:2],axis=1)
        z=xyz[:,2]
        # Profundidade relativa à câmera. Extremos verticais em +/-r.
        depth=distance/c-z*s
        if np.any(depth<=r*c):
            raise ValueError('Jovem Lobo atrás da câmera')
        horizontal=r/np.sqrt(depth**2-(r*c)**2)
        vertical=[np.abs(z*c+y*s)/(depth+y*c) for y in (r,-r)]
        return float(np.max([horizontal,*vertical])/tangent)
    peak=projected(v[:,:3])
    drift=0.
    frames=data['clips'][clip][1]
    for frame in frames:
        bones=np.array(list(map(mat,frame)))
        transforms=weights@((bones@inv)[:,:3].reshape(len(names),12))
        xyz=np.einsum('nij,nj->ni',transforms.reshape(-1,3,4),v)
        offset=bones[pelvis,:2,3]-bind[pelvis,:2,3]
        drift=max(drift,float(np.linalg.norm(offset)))
        xyz[:,:2]-=offset
        peak=max(peak,projected(xyz))
    report[clip]=dict(frames=len(frames),peak=drift,
        margin_px=(1-peak)*256,warnings=['Risco de corte no Atlas'] if peak>=1 else [])

report={}
if __name__ == '__main__':
    audit_young_wolf()
    audit_young_wolf(clip="AN_LoboJovem_Run_Ombro")
    for t in ['GibV02','JackkySmart']:audit(t)
    (root/'malha.json').write_text(json.dumps(report,indent=2))
    if any(r['warnings'] for r in report.values()): raise RuntimeError('Rever malha.json')
