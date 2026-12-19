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
def audit(tag):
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
    baseline=collisions(v)
    print("base",[len(s) for s in baseline])
    def deform(frame):
        m=np.array(list(map(mat,frame)))@inv
        result=np.zeros_like(v)
        for j in range(len(names)):
            i=w[:,j]>0
            result[i]+=(v[i]@m[j,:3,:3].T+m[j,:3,3])*w[i,j,None]
        return result
    for clip,(duration,frames) in d['clips'].items():
        peak=0.
        max_hits=[0,0]
        findings=[]
        samples=[]
        for i,frame in enumerate(frames):
            x=deform(frame)
            if not np.isfinite(x).all():raise ValueError('Coordenadas inválidas '+clip)
            delta=lengths(x)-rest
            edge=edges[delta.argmax()]
            peak=max(peak,float(delta.max()))
            hit=[len(a) for a in collisions(x)]
            max_hits=list(map(max,hit,max_hits))
            metrics=[wrist_metrics(frame,x,j) for j in range(len(wrists))]
            samples.append(metrics)
            if any(t>90 or volume<0.45 or volume>1.5 or contacts for t,volume,contacts in metrics):
                findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),wrists=metrics))
            if max(hit) or delta.max()>5.0:
                findings.append(dict(frame=i,seconds=duration*i/(len(frames)-1),pairs=hit,stretch=float(delta.max()),edge=edge.tolist(),region=[names[w[j].argmax()] for j in edge]))
        report[clip]=dict(peak=peak,contacts=max_hits,frames=len(frames),rest=[len(x) for x in baseline],warnings=findings)
        if wrists:
            summary={}
            for j,side in enumerate(('left','right')):
                t,vol,c=np.asarray(samples)[:,j].T
                summary[side]=dict(max_twist_deg=float(t.max()),twist_frame=int(t.argmax()),
                                   min_volume_ratio=float(vol.min()),volume_frame=int(vol.argmin()),
                                   max_cuff_contacts=int(c.max()))
            report[clip]['wrists']=summary
        print('QA',clip,round(peak,2),len(findings),findings[:1])
report={}
for t in ['GibV02','JackkySmart']:audit(t)
(root/'malha.json').write_text(json.dumps(report,indent=2))
if any(r['warnings'] for r in report.values()): raise RuntimeError('Rever malha.json')
