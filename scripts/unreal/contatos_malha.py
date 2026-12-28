"""Triagem de interseções LOD0. Uma região por peso não identifica material."""
from mathutils.bvhtree import BVHTree
import numpy as np


def pairs(x,a,b):
    left = x[a]
    lo,hi = left.min((0,1)),left.max((0,1))
    right = x[b]
    keep = ((right.max(1)>=lo)&(right.min(1)<=hi)).all(1)
    if not keep.any():
        return []
    tree = lambda tri: BVHTree.FromPolygons(x,tri,all_triangles=True)
    indices=np.flatnonzero(keep)
    return [(i,int(indices[j])) for i,j in tree(a).overlap(tree(b[keep]))]


def overlap(x,a,b):
    return len(pairs(x,a,b))


def self_test():
    x=np.array([[0,0,0],[2,0,0],[0,2,0],[.5,.5,-1],[.5,.5,1],[1,1,1]],float)
    a,b=np.array([[0,1,2]]),np.array([[3,4,5]])
    if overlap(x,a,b)!=1:
        raise RuntimeError("Interseção não detectada")
    x[3:,0]+=5
    if overlap(x,a,b):
        raise RuntimeError("Falso contato")


def evaluate(data,frames,mat,tag,inspect=None):
    n=len(data["weights"])
    vertices=np.array(data["verts"])
    lut={tuple(x):i for i,x in enumerate(vertices[:n])}
    link=np.array(list(range(n))+[lut[tuple(x)] for x in vertices[n:]])
    tri=link[np.array(data["tris"])]
    v=vertices[:n]
    names=data["names"]
    weights=np.zeros((n,len(names)))
    for i,row in enumerate(data["weights"]):
        for k,w in row.items():
            weights[i,names.index(k)]=w
    groups={}
    joins={}
    def region(label,source,exclude):
        mask=weights[:,source].sum(1)>.5
        other=weights[:,exclude].sum(1)<.01
        a,b=tri[mask[tri].all(1)],tri[other[tri].all(1)]
        if not len(a) or not len(b):
            raise ValueError("Perfil sem superfície: "+label)
        # Excluir a manga do próprio braço e a raiz da cauda. Detectar
        # também pele soldada por triângulos ou pesos compartilhados.
        foreign=weights[:,~np.isin(np.arange(len(names)),exclude)].sum(1)
        bridges=mask[tri].any(1)&other[tri].any(1)
        mixed=(weights[:,source].sum(1)>.2)&(foreign>.2)
        joins[label]=dict(bridges=int(bridges.sum()),mixed=int(mixed.sum()),
                          vertices=np.flatnonzero(mixed)[:20].tolist())
        groups[label]=(a,b)
    if tag=="Kouryshuu":
        region("cauda_distal_corpo",[i for i,k in enumerate(names) if k.startswith("cauda_") and k!="cauda_0"],
               [i for i,k in enumerate(names) if k.startswith("cauda_")])
    else:
        for side,prefix in (("l","Left"),("r","Right")):
            if "Hips" in names:
                hand=[i for i,k in enumerate(names) if k.startswith(prefix+"Hand")]
                arm=hand+[names.index(prefix+k) for k in ("Arm","ForeArm")]
            else:
                hand=[i for i,k in enumerate(names) if k.endswith("_"+side) and
                      k.split("_")[0] in ("hand","thumb","pinky","ring","middle","index")]
                arm=hand+[i for i,k in enumerate(names) if k.endswith("_"+side) and "arm" in k]
            region("mao_corpo_"+side,hand,arm)
    inv=np.linalg.inv(np.array(list(map(mat,data["ref"]))))
    points=np.column_stack((v,np.ones(n)))
    def measure(x,label,frame):
        a,b=groups[label]
        hits=pairs(x,a,b)
        if inspect and hits:
            i,j=zip(*hits)
            inspect(label,frame,x,tri,weights,a[list(i)],b[list(j)])
        return len(hits)
    results={k:dict(reference=measure(v,k,None),hits={},**joins[k]) for k in groups}
    for i,frame in enumerate(frames):
        m=np.array(list(map(mat,frame)))@inv
        transforms=weights@m[:,:3].reshape(len(names),12)
        xyz=np.einsum("nij,nj->ni",transforms.reshape(-1,3,4),points)
        for label in groups:
            count=measure(xyz,label,i)
            if count:
                results[label]["hits"][i]=count
    return results
