"""P2-08G. Transferência offline de corrida, eixos +Y frontal e +Z vertical."""
import hashlib
import importlib.util
import json
from pathlib import Path
import sys

import numpy as np
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
import anatomia_corrida as anatomy
import contatos_malha as contacts
import movimento as motion

spec = importlib.util.spec_from_file_location("skin", here/"validar-malhas-atlas.py")
skin = importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
out = motion.out/"gib-jovem"
clip = "AN_Ensaio_Gib_Jovem"


# Perfil calibrado para versões internas exatas. Rever o perfil ao reexportar.
assets = {
    "Elenco/GibV02/AN_GibV02_Run": "20091acaad948d2fa384412aaf6b837b580303a92c893a46bc7aa8249c1a5110",
    "Elenco/GibV02/SK_GibV02": "d48d14c04d0e12d6ea76884dbc936459c487781c019b1e15d7a4122a2f481a7c",
    "Lobo/Jovem/SK_LoboJovem": "dec7f37b57eda026cc017d26ebf11370c3af8501ac82e9621adac069cecc78f6",
}
exports = {
    "GibV02": "c59e8abd6d3f1ec4f3c8c34757b36d321bee4c62e720f62212e53c0f6c95d32a",
    "LoboJovem": "a15e23d3cbe6e72b3000dda2e5341e9af6f6e12402f5ea784b5677f959bf6f85",
}


def align(a, b):
    if min(np.linalg.norm(a), np.linalg.norm(b)) < 1e-6:
        raise ValueError("Segmento sem comprimento")
    return np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())


def basis(axis, lateral):
    z = axis / np.linalg.norm(axis)
    y = np.cross(z, lateral)
    if np.linalg.norm(y) < 1e-5:
        raise ValueError("Plano articular indefinido")
    y /= np.linalg.norm(y)
    return np.column_stack((np.cross(y, z), y, z))


def transfer(src, dst, parents, opening):
    seconds, samples = src["clips"]["AN_GibV02_Run"]
    if len(samples) != 33 or seconds <= 0:
        raise ValueError("Rever amostragem da corrida")
    names = dst["names"]
    ref = dict(zip(names, map(skin.mat, dst["ref"]), strict=True))
    bind = {k: m[:3, 3] for k, m in ref.items()}
    frames = []
    peak = 0.
    for frame in samples:
        p = dict(zip(src["names"], (np.array(v[0]) for v in frame), strict=True))
        # Transferir os planos anatômicos, sem copiar escalas ou eixos locais.
        rot = {"root": np.eye(3)}
        rot["pelvis"] = align(bind["thigh_l"]-bind["thigh_r"], p["LeftUpLeg"]-p["RightUpLeg"])
        torso = basis(p["Head"]-p["Hips"], p["LeftArm"]-p["RightArm"])
        rest = basis(bind["head"]-bind["pelvis"], bind["upperarm_l"]-bind["upperarm_r"])
        rot["spine_01"] = torso @ rest.T
        for side, prefix in (("_l", "Left"), ("_r", "Right")):
            for a, b, u, v in (("thigh","calf","UpLeg","Leg"),
                                ("calf","foot","Leg","Foot"), ("foot","ball","Foot","ToeBase")):
                rot[a+side] = align(bind[b+side]-bind[a+side], p[prefix+v]-p[prefix+u])
            arm = p[prefix+"ForeArm"]-p[prefix+"Arm"]
            fore = p[prefix+"Hand"]-p[prefix+"ForeArm"]
            upper = bind["lowerarm"+side]-bind["upperarm"+side]
            lower = bind["hand"+side]-bind["lowerarm"+side]
            # Preservar a flexão do cotovelo e o lado do polegar.
            axis = np.cross(arm, fore)
            rest_axis = np.cross(upper, lower)
            rot["upperarm"+side] = basis(arm, axis) @ basis(upper, rest_axis).T
            rot["lowerarm"+side] = basis(fore, axis) @ basis(lower, rest_axis).T

            if side == "_l":
                # Abrir no ombro e levar o antebraço junto, preservando o cotovelo.
                spread = np.array(Matrix.Rotation(np.deg2rad(-opening), 3, 'Y'))
                for bone in ("upperarm_l","lowerarm_l"):
                    rot[bone] = spread @ rot[bone]
        pose = {}
        packed = []
        for k in names:
            parent = parents[k]
            if "_twist_" in k:
                rot[k] = rot[k.split("_twist_")[0]+"_"+k[-1]]
            m = ref[k].copy()
            if k != "root":
                delta = bind[k]-bind[parent]
                m[:3, 3] = pose[parent][:3, 3]+rot[parent] @ delta
                rot.setdefault(k, rot[parent])
                if k == "pelvis":
                    m[2, 3] = p["Hips"][2]
                else:
                    length = np.linalg.norm(m[:3, 3]-pose[parent][:3, 3])
                    peak = max(peak, abs(length-np.linalg.norm(delta)))
            m[:3, :3] = rot[k] @ m[:3, :3]
            pose[k] = m
            t, q, s = Matrix(m).decompose()
            quat = [q.x, q.y, q.z, q.w]
            if frames and np.dot(quat, frames[-1][len(packed)][1]) < 0:
                quat = [-v for v in quat]
            packed.append([list(t), quat, list(s)])
        frames.append(packed)
    if peak > .001:
        raise ValueError("Comprimentos alterados")
    dst["clips"] = {clip: [seconds, frames]}
    return float(peak)


def interpolate(names, parents, frames, fractions=(.25,.5,.75)):
    # Três pontos intermediários por intervalo em espaço local do osso.
    def unpack(frame):
        world = {k: Matrix(skin.mat(p)) for k,p in zip(names,frame)}
        return [(world[parents[k]].inverted() @ m if k != "root" else m).decompose()
                for k,m in world.items()]

    local = [unpack(frame) for frame in frames]
    mid = []
    for a,b in zip(local,local[1:]):
        for f in fractions:
            world, pose = {}, []
            for k, (t,q,s), (u,r,w) in zip(names,a,b):
                m = Matrix.LocRotScale(t.lerp(u,f),q.slerp(r,f),s.lerp(w,f))
                world[k] = m if k == "root" else world[parents[k]] @ m
                pt,rot,scale = world[k].decompose()
                pose.append([list(pt),[rot.x,rot.y,rot.z,rot.w],list(scale)])
            mid.append(pose)
    return mid


def main():
    anatomy.self_test()
    motion.controls()
    contacts.self_test()
    out.mkdir(parents=True, exist_ok=True)
    catalog = motion.read(motion.out/"rigs.json")["rigs"]
    characters = motion.base/"experiments/unreal/RpgEngineProbe/Content/Characters"
    for key, expected in assets.items():
        path = characters/(key+".uasset")
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError("Rever a versão de teste e a entrada REG-IA-09: "+key)
    inputs = {}
    data = []
    for folder, tag, count in [("Elenco/GibV02","GibV02",65), ("Lobo/Jovem","LoboJovem",80)]:
        path = skin.root/(tag+".json")
        raw = path.read_bytes()
        inputs[tag] = hashlib.sha256(raw).hexdigest()
        if inputs[tag] != exports[tag]:
            raise ValueError("Exportação diferente. Rever calibração de "+tag)
        d = json.loads(raw)
        parents = catalog[f"/Game/Characters/{folder}/SK_{tag}"]["bones"]
        if len(parents) != count or set(parents) != {k.lower() for k in d["names"]}:
            raise ValueError("Rever hierarquia "+tag)
        data.append(d)
    src, dst = data
    dst.pop("clips")  # Descartar a corrida existente antes do ensaio.
    transfer(src, dst, parents, 0)
    before = contacts.evaluate(dst, dst["clips"][clip][1], skin.mat, "LoboJovem")
    length = transfer(src, dst, parents, 5)
    frames = dst["clips"][clip][1]
    floor = motion.analyze(dst, clip, 1)["support"]["floor_cm"]
    for frame in frames:
        for k, joint in zip(dst["names"], frame):
            if k != "root":
                joint[0][2] -= floor
    movement = motion.analyze(dst, clip, 1)
    anatomy_result = anatomy.check_run(dst["names"], frames)

    regions = contacts.evaluate(dst, frames, skin.mat, "LoboJovem")
    dense = interpolate(dst["names"], parents, frames)
    between = contacts.evaluate(dst, dense, skin.mat, "LoboJovem")

    skin.audit_young_wolf(dst, clip)
    atlas = skin.report[clip]

    review = bool(movement["issues"] or atlas["warnings"] or
                  any(side["issues"] for side in anatomy_result.values()) or
                  any(r["hits"] or r["mixed"] or r["bridges"] or r["reference"] for r in [*regions.values(), *between.values()]))
    result = dict(assets=assets, before=before, between=between, between_samples=len(dense),
                  floor_offset_cm=floor, status="REVER" if review else "Sem alerta", inputs=inputs, length_error_cm=length,
                  anatomy=anatomy_result, movement=movement, regions=regions, atlas=atlas)
    skin.sheet(dst, frames, [0, 4, 7, 12], out/"poses.png")
    for name, obj in [("poses",dict(names=dst["names"], clips=dst["clips"])), ("relatorio",result)]:
        (out/(name+".json")).write_text(json.dumps(obj, allow_nan=False, ensure_ascii=False, indent=2),
                                          encoding="utf8")
    print("TRANSFERENCIA_OK", result["status"], flush=True)


if __name__ == "__main__":
    main()
