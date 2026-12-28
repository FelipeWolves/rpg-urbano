"""Triagem de corridas bípedes no referencial da Unreal (+Y à frente, +Z acima)."""
import numpy as np


def tracks(names, frames, side):
    prefix = "Left" if side == "l" else "Right"
    labels = dict(zip(("upperarm", "lowerarm", "hand", "index_01", "pinky_01",
                       "thumb_02", "thigh", "calf", "foot"),
                      ("Arm", "ForeArm", "Hand", "HandIndex1", "HandPinky1",
                       "HandThumb2", "UpLeg", "Leg", "Foot")))
    return {key: np.array([f[names.index(bone)][0] for f in frames], dtype=float)
            for key, label in labels.items()
            for bone in [prefix + label if "Hips" in names else key + "_" + side]}


def check_side(t):
    arm = t["lowerarm"] - t["upperarm"]
    fore = t["hand"] - t["lowerarm"]
    stride = (t["calf"] - t["thigh"])[:, 1]
    phase = float(np.corrcoef(stride, arm[:, 1])[0, 1]) if min(
        np.std(stride), np.std(arm[:, 1])) > 1e-6 else 0.
    checks = {
        "cotovelo": np.cross(arm, fore)[:, 0],
        "indicador": np.cross(fore, t["index_01"] - t["pinky_01"])[:, 0],
        "polegar": np.cross(fore, t["thumb_02"] - t["pinky_01"])[:, 0],
    }
    if not all(np.isfinite(x).all() for x in t.values()):
        raise ValueError("Pose não finita")
    issues = {k: np.flatnonzero(v <= 0).tolist() for k, v in checks.items() if np.any(v <= 0)}
    if phase >= -.7:
        issues["passada"] = [int(np.argmax(abs(stride)))]
    return dict(phase=phase, minimum={k: float(v.min()) for k,v in checks.items()}, issues=issues)


def check_run(names, frames):
    sides = {s: tracks(names, frames, s) for s in ("l", "r")}
    result = {s: check_side(t) for s,t in sides.items()}
    dz = sides["l"]["foot"][:,2] - sides["r"]["foot"][:,2]
    if not (dz.min() < 0 < dz.max()):
        result["l"]["issues"]["sem_alternancia"] = [int(np.argmax(abs(dz)))]
    return result


def self_test():
    # Ciclo independente do conteúdo, com falhas injetadas de um quadro.
    v = np.array([-1., 0., 1., 0.])
    zero = np.zeros((4,3))
    arm = np.column_stack((v*0, v, v*0-2))
    fore = zero + [0, 2, 0]
    t = dict(upperarm=zero, lowerarm=arm, hand=arm+fore, thigh=zero, calf=-arm,
             index_01=zero+[0,0,1], thumb_02=zero+[0,0,2], pinky_01=zero)
    if check_side(t)["issues"]:
        raise RuntimeError("Falso positivo no controle")
    for bone, issue in (("hand","cotovelo"),("thumb_02","polegar"),("index_01","indicador")):
        bad = {k: x.copy() for k,x in t.items()}
        bad[bone][2] = arm[2]-fore[2] if bone=="hand" else -bad[bone][2]
        if check_side(bad)["issues"].get(issue) != [2]:
            raise RuntimeError("Inversão ignorada: "+issue)
    if "passada" not in check_side(dict(t,calf=arm))["issues"]:
        raise RuntimeError("Passada invertida ignorada")
