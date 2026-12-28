"""P2-08N. Perfil da malha Smart validada por hash em repouso.py."""
import copy
import numpy as np
from mathutils import Matrix, Vector, Quaternion


def sleeve(h, clips):
    # Vértice da dobra anterior do cotovelo direito na malha de referência.
    p=h.points
    w=h.weights
    idx=h.names.index
    arm,fore,twist=[idx(k+"_r") for k in ("upperarm","lowerarm","lowerarm_twist_02")]
    total=w[:,arm]+w[:,fore]+w[:,twist]
    inside=(total>.90)&(np.linalg.norm(p[:,:3]-p[5390,:3],axis=1)<6.)
    area=h.faces(np.flatnonzero(inside))
    if len(area)!=1530:
        raise ValueError("Remapear a manga direita")
    edges=np.unique(np.sort(np.concatenate([area[:,[0,1]],area[:,[1,2]],area[:,[2,0]]]),1),axis=0)
    degree=np.bincount(edges.ravel(),minlength=len(w))
    ids=np.flatnonzero((total>.97)&(degree>0))
    before=w.copy()
    # Atenuar a influência do auxiliar na dobra, mantendo a soma por vértice.
    shift=.70*w[ids,twist]
    w[ids,fore]+=shift
    w[ids,twist]-=shift
    for _ in range(16):
        x=w[:,arm]
        average=np.bincount(edges.ravel(),weights=x[edges[:,::-1]].ravel(),minlength=len(w))
        dx=np.clip(.6*(average[ids]/degree[ids]-x[ids]),-x[ids],w[ids,fore])
        w[ids,arm]+=dx
        w[ids,fore]-=dx
    for i in ids:
        row={h.names[j]:float(w[i,j]) for j in np.flatnonzero(w[i]>0)}
        if len(row)>8 or abs(sum(row.values())-1)>.0001:
            raise ValueError("Pesos da manga fora dos limites")
        h.data["weights"][i]=row

    # Sinal local da normal em relação à orientação esperada pela pele.
    sel=np.unique(area)
    faces=np.searchsorted(sel,area)
    def normals(points):
        x,y,z=points[faces].transpose(1,0,2)
        return np.cross(y-x,z-x)
    ref=normals(p[sel,:3])
    def measure(weights,m):
        t=(weights[sel]@m).reshape(len(sel),3,4)
        xyz=np.einsum("vij,vj->vi",t,p[sel])
        predicted=np.einsum("vij,vj->vi",t[faces,:,:3].mean(1),ref)
        return int((np.sum(normals(xyz)*predicted,axis=1)<0).sum())
    stats={}
    for label,(_,frames) in clips.items():
        values=[]
        for frame in frames:
            m=np.array(list(map(h.skin.mat,frame)))@h.inv
            m=m[:,:3].reshape(len(h.names),12)
            values.append([measure(weights,m) for weights in (before,w)])
        stats[label]=dict(peak=np.max(values,0).tolist(),total=np.sum(values,0).tolist())
    return stats


def fingers(h,clips):
    # Flexão leve para dentro a partir da linha dos nós dos dedos.
    # Preservar pulso, polegar e bases. As poses de fronteira podem ser compartilhadas.
    for label,(dt,frames) in clips.items():
        if label=="Idle":
            continue
        for i,src in enumerate(frames):
            t=i/(len(frames)-1)
            x=t if label.endswith("Start") else 1-t if label.endswith("Stop") else 1.
            amount=x*x*(3-2*x)*(.32 if label.startswith("Walk") else 1.)
            frame=frames[i]=copy.deepcopy(src)
            for side,sign in (("_r",-1),("_l",1)):
                def joint(k):
                    return frame[h.names.index(k+side)]
                axis=Vector(joint("index_01")[0])-Vector(joint("pinky_01")[0])
                for name,curl in zip(("index","middle","ring","pinky"),(14,19,22,24)):
                    joints=[joint(name+"_0"+str(j)) for j in (1,2,3)]
                    for j,angle in enumerate((curl,curl*.85,curl*.35)):
                        rot=Matrix.Rotation(np.deg2rad(sign*amount*angle),3,axis)
                        pivot=Vector(joints[j][0])
                        for bone in joints[j:]:
                            bone[0]=list(pivot+rot@(Vector(bone[0])-pivot))
                            q=rot.to_quaternion()@Quaternion((bone[1][3],*bone[1][:3]))
                            bone[1]=[q.x,q.y,q.z,q.w]
                    if amount>.01:
                        # Deslocamento da falange distal em direção à face interna.
                        palm=Vector(joint("middle_01")[0])-Vector(joint("hand")[0])
                        delta=Vector(joints[2][0])-Vector(src[h.names.index(name+"_03"+side)][0])
                        if sign*axis.cross(palm).normalized().dot(delta)<=0:
                            raise ValueError("Flexão para fora em "+label+" "+name+side)
