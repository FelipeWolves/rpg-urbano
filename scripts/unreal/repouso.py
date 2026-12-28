"""P2-08H. Corrida e desaceleração do Jackky em cópia de ensaio."""
from pathlib import Path
import hashlib
import importlib.util
import json
import sys
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("transfer", here/"transferir-corrida.py")
tr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tr)
skin = tr.skin
motion = tr.motion
out = motion.out/"jackky-repouso"
out.mkdir(exist_ok=True)


def load(path, expected):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != expected:
        raise ValueError("Rever perfil do Jackky: "+str(path))
    return json.loads(raw)


data = load(motion.out/"JackkySmart.json","d5512851bb435ad7e97516ecc301ab941cc0565f98ef388a4612faed7ce2fecd")
original = load(skin.root/"JackkySmart.json","38e00e73ab635a321c7576fab7fbf1b74c53d58e314881eef6cbd78cae5cca6f")
names = data["names"]
parents = motion.read(motion.out/"rigs.json")["rigs"]["/Game/Characters/Elenco/JackkySmart/SK_JackkySmart"]["bones"]
if names != original["names"] or set(names) != set(parents):
    raise ValueError("Hierarquia divergente")
rest = original["clips"]["AN_Jackky_Agree"][1][0]
clip = "AN_Jackky_Run_Test"
seconds, old = data["clips"][clip]
before = motion.analyze(data, clip, 1)


def blend(a,b,t):
    return tr.interpolate(names,parents,[a,b],[t*t*(3-2*t)])[0]


# Usar uma passada completa. Cruzar as duas repetições no apoio esquerdo.
def cycle(i):
    j = (i-6)%16+6
    if j <= 10:
        return blend(old[j+16],old[j],(j-6)/4)
    return json.loads(json.dumps(old[j]))


# Reconstruir a pele para medir a sola e as superfícies do casaco na cópia.
n = len(data["weights"])
verts = np.array(data["verts"])
lut = {tuple(x):i for i,x in enumerate(verts[:n])}
tri = np.array(list(range(n))+[lut[tuple(x)] for x in verts[n:]])[np.array(data["tris"])]
points = np.column_stack((verts[:n],np.ones(n)))
weights = np.array([[row.get(k,0) for k in names] for row in data["weights"]])
inv = np.linalg.inv(np.array(list(map(skin.mat,data["ref"]))))
feet = [weights[:,[names.index(k+"_"+s) for k in ("foot","ball")]].sum(1)>.5 for s in "lr"]
adj = [set() for _ in range(n)]
for a,b,c in tri:
    adj[a].update((b,c))
    adj[b].update((a,c))
    adj[c].update((a,b))


def island(i,z=50):
    seen = {i}
    todo = [i]
    while todo:
        for j in adj[todo.pop()]:
            if j not in seen and points[j,2]<=z:
                seen.add(j)
                todo.append(j)
    return list(seen)


def faces(ids):
    return tri[np.isin(tri,ids).all(1)]


hem = island(0)
tail = island(2864,60)
if len(hem)!=564 or len(tail)!=485:
    raise ValueError("Remapear casaco")
cloth = faces(hem)
regions = {"pernas":faces(sum([island(i) for i in [580,143,8497,16,8498]],[])),
           "cauda":faces(tail)}
hits = {}
support = []


def ground(frame, lift):
    bones = np.array(list(map(skin.mat,frame)))
    transforms = weights @ (bones@inv)[:,:3].reshape(len(names),12)
    xyz = np.einsum("nij,nj->ni",transforms.reshape(-1,3,4),points)
    soles = np.array([xyz[mask,2].min() for mask in feet])
    offset = float(lift-soles.min())
    for p in frame:
        p[0][2] += offset
    tree = BVHTree.FromPolygons(xyz,cloth,all_triangles=True)
    for label, surface in regions.items():
        count = len(tree.overlap(BVHTree.FromPolygons(xyz,surface,all_triangles=True)))
        if count:
            hits.setdefault(label,{})[len(support)] = count
    support.append((soles+offset).tolist())


run = [cycle(i) for i in range(33)]
for i,f in enumerate(run):
    # Curva curta de voo entre apoios, em centímetros.
    lift = {2:1.3,3:3.3,4:4,5:3.3,6:1.3}.get(i%8,0)
    ground(f,lift)
data["clips"][clip] = [seconds,run]
movement = motion.analyze(data,clip,1)
print("APOIO",movement["issues"],movement["support"],flush=True)
def place(frame,side,dy,dz):
    # IK de dois segmentos. Manter o plano de flexão e a orientação da bota.
    idx = [names.index(k+"_"+side) for k in ("thigh","calf","foot")]
    hip,knee,ankle = [np.array(frame[j][0]) for j in idx]
    a,b = np.linalg.norm(knee-hip),np.linalg.norm(ankle-knee)
    target = ankle+[0,dy,dz]
    axis = target-hip
    length = min(np.linalg.norm(axis),a+b-.001)
    axis /= np.linalg.norm(axis)
    along = (a*a-b*b+length*length)/(2*length)
    bend = knee-hip-axis*np.dot(knee-hip,axis)
    bend /= np.linalg.norm(bend)
    new = hip+axis*along+bend*np.sqrt(max(0,a*a-along*along))
    end = hip+axis*length
    for k,p in zip(names,frame):
        if not k.endswith("_"+side):
            continue
        if k.startswith(("foot_","ball_")):
            p[0] = (p[0]+(end-ankle)).tolist()
        elif k.startswith(("thigh_","calf_")):
            if k.startswith("thigh_"):
                pivot,dest,rot = hip,hip,tr.align(knee-hip,new-hip)
            else:
                pivot,dest,rot = knee,new,tr.align(ankle-knee,end-new)
            q = Matrix(rot @ skin.mat(p)[:3,:3]).to_quaternion()
            p[0] = (dest+rot@(p[0]-pivot)).tolist()
            p[1] = [q.x,q.y,q.z,q.w]


# Frear antes de plantar os dois pés na pose aberta.
def brake(rest):
    stop = []
    for i in range(1,25):
        t = i/24
        phase = 24*(t-t*t/2)
        j = int(phase)
        pose = tr.interpolate(names,parents,run[j:j+2],[phase-j])[0]
        f = blend(pose,rest,t)
        if 8 <= i < 24:
            toe = names.index("ball_l")
            dy = rest[toe][0][1]+7.1*max(0,(15-i)/7)**2-f[toe][0][1]
            place(f,"l",dy,-2*np.sin(np.pi*(i-8)/16)**2)
            place(f,"r",0,3.8*np.sin(np.pi*(i-8)/16)**2)
        ground(f,{3:1.5,4:3.2,5:3.4,6:2.5,7:1}.get(i,0))
        stop.append(f)
    return stop


# Pé da corrida pode recuar em relação à pelve. Avançar com a sola
# ainda apoiada é suspeito mesmo se o clipe terminar em repouso.
def slide(frames,heights):
    result = {}
    for j,side in enumerate("lr"):
        toe = names.index("ball_"+side)
        y = np.array([f[toe][0][1] for f in frames])
        low = np.array(heights)[:,j] < 1.
        result[side] = float(np.maximum(0,np.diff(y)[low[:-1]&low[1:]]).sum())
    return result


if __name__ == "__main__":
    stop = brake(rest)
    advance = slide([run[-1]]+stop,support[32:])
    print("AVANCO",advance,flush=True)
    print("CASACO",hits,"FINAL",support[-1],flush=True)
    all_frames = run+stop
    regions_check = tr.contacts.evaluate(data,all_frames,skin.mat,"JackkySmart")
    print("MAOS",regions_check,flush=True)
    anatomy = tr.anatomy.check_run(names,run)
    data["clips"]["AN_Jackky_Stop_Test"] = [seconds*len(stop)/32,[run[-1]]+stop]
    (out/"JackkySmart.json").write_text(json.dumps(data,allow_nan=False))
    skin.root = out
    skin.audit("JackkySmart")
    review = bool(max(advance.values())>1 or hits or movement["issues"] or max(support[-1])>1 or
                  any(r["hits"] or r["mixed"] or r["bridges"] for r in regions_check.values()) or
                  any(r["issues"] for r in anatomy.values()) or any(r["warnings"] for r in skin.report.values()))
    result = dict(advance_cm=advance,status="REVER" if review else "Sem alerta",transition=len(stop),before=before,
                  movement=movement,skin=skin.report,anatomy=anatomy,contacts=regions_check,
                  clothes=hits,soles_cm=support)
    skin.sheet(data,all_frames,[4,8,32,40,48,56],out/"poses.png")
    (out/"relatorio.json").write_text(json.dumps(result,allow_nan=False,indent=2),encoding="utf8")
    (out/"poses.json").write_text(json.dumps(data["clips"],allow_nan=False),encoding="utf8")
    print("TRANSFERENCIA_OK",result["status"],flush=True)
