"""Sinais de postura bípede para repouso neutro, marcha e corrida. Não usar em gestos."""
import numpy as np


def unit(v):
    n = np.linalg.norm(v,axis=-1,keepdims=True)
    if not np.isfinite(n).all() or np.any(n<1e-6):
        raise ValueError("Eixo anatômico degenerado")
    return v/n


def dot(a,b):
    return np.sum(unit(a)*unit(b),axis=-1)


def angle(a,b):
    return np.degrees(np.arccos(dot(a,b).clip(-1,1)))


def check(names,frames,mode,dt):
    if mode not in ("repouso","andar","correr","transicao") or not frames or dt<=0:
        raise ValueError("Perfil ou duração inválidos")
    mix = "Hips" in names
    def at(k):
        i = names.index(k)
        return np.array([f[i][0] for f in frames],dtype=float)
    up = unit(at("Head" if mix else "head")-at("Hips" if mix else "pelvis"))
    lateral = at("LeftArm" if mix else "upperarm_l")-at("RightArm" if mix else "upperarm_r")
    front = unit(np.cross(up,lateral))
    left = unit(np.cross(front,up))
    report = {}
    for side,sign,prefix in (("l",1,"Left"),("r",-1,"Right")):
        def bone(a,b):
            return at(prefix+b if mix else a+"_"+side)
        shoulder = bone("upperarm","Arm")
        elbow = bone("lowerarm","ForeArm")
        wrist = bone("hand","Hand")
        arm, fore = elbow-shoulder, wrist-elbow
        palm = bone("middle_01","HandMiddle1")-wrist
        pinky = bone("pinky_01","HandPinky1")
        edge = bone("index_01","HandIndex1")-pinky
        thumb = bone("thumb_02","HandThumb2")-pinky
        thigh = bone("thigh","UpLeg")
        knee = bone("calf","Leg")
        calf = bone("foot","Foot")-knee
        # A borda radial segue a flexão, mesmo quando o antebraço sobe.
        radial = unit(np.cross(left,fore))
        metrics = dict(indicador=dot(edge,radial),polegar=dot(thumb,radial),
                       palma=dot(np.cross(palm,edge),left),pulso=angle(fore,palm),
                       cotovelo=angle(arm,fore),abertura=angle(arm,-up),
                       joelho=angle(knee-thigh,calf))
        issues = {}
        def flag(label,mask,offset=0):
            if np.any(mask):
                issues[label]=(np.flatnonzero(mask)+offset).tolist()
        # Limites de triagem, específicos para braços livres em locomoção.
        for k in ("indicador","polegar","palma"):
            flag(k,metrics[k] <= (0.22 if mode=="repouso" else 0))
        flag("pulso",metrics["pulso"]>38)
        flag("cotovelo",metrics["cotovelo"]>150)
        flag("joelho",metrics["joelho"]>155)
        flag("flexao_invertida",(dot(arm,radial)>.12)&(metrics["cotovelo"]>15))
        flag("joelho_invertido",(dot(calf,np.cross(left,knee-thigh))>.15)&(metrics["joelho"]>18))
        if mode=="repouso":
            flag("braco_aberto",metrics["abertura"]>28)
            flag("braco_dobrado",metrics["cotovelo"]>35)
            flag("mao_afastada",dot(fore,sign*left)>.4)
        if len(frames)>1:
            metrics["giro_s"]=angle(edge[1:],edge[:-1])/dt
            flag("giro_brusco",metrics["giro_s"]>720,1)
            for label,v in (("braco",arm),("antebraco",fore),("coxa",knee-thigh),("perna",calf)):
                lengths=np.linalg.norm(v,axis=1)
                flag("comprimento_"+label,abs(lengths/np.median(lengths)-1)>.02)
        if mode in ("andar","correr"):
            swing=dot(arm,front)
            stride=dot(knee-thigh,front)
            if min(np.ptp(swing),np.ptp(stride))<.12:
                issues["membro_preso"]=[0]
            elif np.corrcoef(swing,stride)[0,1]>-.6:
                issues["oposicao"]=[0]
        report[side]=dict(issues=issues,ranges={k:[round(float(v.min()),3),round(float(v.max()),3)]
                                                 for k,v in metrics.items()})
    return report


def controls(names,rest):
    """Injetar erros independentes para impedir que uma pose ruim vire o padrão."""
    from copy import deepcopy
    if any(r["issues"] for r in check(names,[rest],"repouso",.04).values()):
        raise RuntimeError("Controle de repouso inválido")
    for s in "lr":
        def vec(k):
            return np.array(rest[names.index(k+"_"+s)][0])
        base=vec("hand")
        axis=unit(base-vec("lowerarm"))
        inverted=deepcopy(rest)
        for k,p in zip(names,inverted):
            if k.endswith("_"+s) and k.startswith(("thumb","index","middle","pinky","ring")):
                x=p[0]-base
                p[0]=(base+2*axis*np.dot(axis,x)-x).tolist()
        if "palma" not in check(names,[inverted],"repouso",.04)[s]["issues"]:
            raise RuntimeError("Palma invertida ignorada")
        bad=check(names,[rest,inverted,rest],"transicao",.04)[s]["issues"]
        if "giro_brusco" not in bad:
            raise RuntimeError("Giro instantâneo ignorado")
        if "membro_preso" not in check(names,[rest,rest],"andar",.04)[s]["issues"]:
            raise RuntimeError("Postura congelada ignorada")
        bent=deepcopy(rest)
        bent[names.index("middle_01_"+s)][0]=(base+np.cross(axis,[1,0,0])).tolist()
        if "pulso" not in check(names,[bent],"transicao",.04)[s]["issues"]:
            raise RuntimeError("Desvio de punho ignorado")
    rotated=deepcopy(rest)
    for p in rotated:
        x,y,z=p[0]
        p[0]=[-y+14,x-8,z+5]
    if any(r["issues"] for r in check(names,[rotated],"repouso",.04).values()):
        raise RuntimeError("Postura dependente da orientação na arena")
