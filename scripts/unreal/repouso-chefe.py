"""P2-05C. Gera uma cópia editável e mede o ciclo no Blender, sem exportar."""
import hashlib
import json
from math import cos, sin, radians, tau
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[2]
PROFILE = json.loads(Path(__file__).with_name("chefes").joinpath("Kouryshuu.json").read_text("utf8"))
FOLDER = (ROOT / "entregas" / PROFILE["pasta"]).parent / "Rig"
SOURCE = FOLDER / "Kouryshuu_Rig_v01.blend"
SHA = "0f1163b86df48e2ae69216a04bbf05d935959155d0506b3c5d32126ef6dfc170"
OUTPUT = FOLDER / "Kouryshuu_Repouso_v01.blend"
N = 120


def check(ok, message):
    if not ok:
        raise RuntimeError(message)


def animate(scene, rig):
    scene.render.fps = 30
    scene.render.fps_base = 1
    scene.frame_start, scene.frame_end = 1, N
    bones = rig.pose.bones

    def rotate(name, axis, angle):
        b = bones[name]
        b.rotation_mode = "XYZ"
        # Eixos da cena convertidos para os eixos próprios de cada articulação.
        direction = b.bone.matrix_local.to_3x3().transposed() @ Vector(axis).normalized()
        b.rotation_euler = direction * radians(angle)
        b.keyframe_insert(data_path="rotation_euler", frame=frame, group=name)

    for frame in range(1, N + 2, 5):
        t = tau * ((frame-1) % N) / N
        breath = -cos(t) + .12*sin(2*t)
        chest = bones["torso"]
        chest.location = chest.bone.matrix_local.to_3x3().transposed() @ Vector((0,0,.006*breath))
        chest.keyframe_insert(data_path="location", frame=frame, group="torso")
        rotate("torso", (1,1,0), .85*breath)
        rotate("cabeca", (1,1,0), 1.55*cos(t-.52))
        for side, sign in [("E",1),("D",-1)]:
            rotate("asa_"+side, (-1,1,0), sign*2.5*cos(t-.35))
            rotate("ponta_"+side, (-1,1,0), sign*1.7*cos(t-.92))
        rotate("cauda_4", bones["cauda_4"].bone.matrix_local.to_3x3().col[0], -3+.45*sin(t))
        for i in (5,6,7):
            rotate(f"cauda_{i}", (0,0,1), (i-4)*.58*sin(t-.65*(i-4)))
    action = rig.animation_data.action
    action.name = "Kouryshuu_Repouso_01"
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    curve.modifiers.new("CYCLES")


def validate(scene, rig, count=N, peak=61):
    objects = {p:bpy.data.objects["Kouryshuu_"+p] for p in PROFILE["partes"]}
    faces = {p:[f.vertices[:] for f in o.data.polygons] for p,o in objects.items()}
    edges = {p:np.array([e.vertices[:] for e in o.data.edges]) for p,o in objects.items()}

    def evaluate():
        dg = bpy.context.evaluated_depsgraph_get()
        result = {}
        for p,obj in objects.items():
            mesh = obj.evaluated_get(dg)
            v = np.empty(len(mesh.data.vertices)*3, dtype=np.float32)
            mesh.data.vertices.foreach_get("co", v)
            m = np.array(mesh.matrix_world)
            result[p] = v.reshape(-1,3) @ m[:3,:3].T + m[:3,3]
        return result

    def lengths(p, v):
        a,b = edges[p].T
        return np.linalg.norm(v[a]-v[b],axis=1)

    rig.data.pose_position = "REST"
    bpy.context.view_layer.update()
    rest = evaluate()
    rig.data.pose_position = "POSE"
    feet = rest["Corpo"][:,2]<.1
    base = {p:lengths(p,v) for p,v in rest.items()}
    low = {i for i,f in enumerate(faces["Cauda"]) if rest["Cauda"][list(f),2].min()<.35}
    poses = {}
    min_ratio, max_ratio, drift = 1.,1.,0.
    contacts = []
    reach = []
    if count!=N:
        body_obj = objects["Corpo"]
        hand = body_obj.vertex_groups["garra_E"].index
        ids = [v.index for v in body_obj.data.vertices if any(g.group==hand and g.weight>.9 for g in v.groups)]
        check(len(ids)>0, "Garra sem influência")
        palm = set(ids)
        hand_faces = [f for f in faces["Corpo"] if palm.intersection(f)]
        trunk = [f for f in faces["Corpo"] if not palm.intersection(f)
                 and all(rest["Corpo"][i,0]+rest["Corpo"][i,1]<.18 for i in f)]
    for frame in range(1,count+2):
        scene.frame_set(frame)
        current = evaluate()
        if count!=N:
            x,y,_ = current["Corpo"][ids].mean(axis=0)
            reach.append((x-y)/2**.5)
            pts = current["Corpo"].tolist()
            claw = BVHTree.FromPolygons(pts,hand_faces)
            check(not claw.overlap(BVHTree.FromPolygons(pts,trunk)),
                  f"Garra interceptou a região central no quadro {frame}")
        if frame in (1,2,peak,count,count+1):
            poses[frame] = np.vstack(list(current.values()))
        drift = max(drift, float(abs(current["Corpo"][feet]-rest["Corpo"][feet]).max()))
        for p,v in current.items():
            valid = base[p]>1e-5
            ratio = lengths(p,v)[valid]/base[p][valid]
            min_ratio = min(min_ratio,float(ratio.min()))
            max_ratio = max(max_ratio,float(ratio.max()))
        body, tail = [BVHTree.FromPolygons(current[p].tolist(),faces[p]) for p in ("Corpo","Cauda")]
        if any(j in low for _,j in body.overlap(tail)):
            contacts.append(frame)
    seam = abs(poses[1]-poses[count+1]).max()
    jerk = abs(poses[2]+poses[count]-2*poses[1]).max()
    print(f"contatos={len(contacts)} {contacts[:4]} pés={drift:.7f} arestas={min_ratio:.3f}..{max_ratio:.3f} emenda={seam:.7f} variação={jerk:.7f}")
    if reach:
        print("Pico",np.argmax(reach)+1, "avanço",round(float(max(reach)-reach[0]),4))
    check(not contacts and drift<1e-6, "Rever cauda ou base")
    check(min_ratio>.7 and max_ratio<1.3, "Rever deformação")
    check(seam<1e-6 and abs(poses[1]-poses[peak]).max()>.01, "Rever retorno")
    if count==N:
        check(jerk<.001, "Rever ciclo")
    else:
        check(np.argmax(reach)+1==peak and reach[peak-1]-reach[0]>.16, "Rever alcance")
    scene.frame_set(1)


def main():
    args = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    check(args in ([],["gravar"]), "Use -- gravar ou omita para validar")
    if args:
        check(not OUTPUT.exists(), "Cópia já existente")
        check(hashlib.sha256(SOURCE.read_bytes()).hexdigest()==SHA, "Rever versão do rig")
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE if args else OUTPUT), load_ui=False, use_scripts=False)
    scene = bpy.context.scene
    rig = bpy.data.objects["Kouryshuu_Rig"]
    if args:
        animate(scene,rig)
    validate(scene,rig)
    if args:
        bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT),copy=True)
    print(OUTPUT.name, hashlib.sha256(OUTPUT.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
