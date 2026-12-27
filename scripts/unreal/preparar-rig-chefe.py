"""Blender em segundo plano. Ensaio interno da P2-05B, sem alterar a cena fonte."""
import sys
import hashlib
from mathutils.bvhtree import BVHTree
import json
from pathlib import Path

import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
PROFILE = json.loads(Path(__file__).with_name("chefes").joinpath("Kouryshuu.json").read_text("utf8"))
SOURCE = ROOT / "entregas" / PROFILE["pasta"] / (PROFILE["base"] + ".blend")
SHA = "9f2df832cdee652a6a8bf98eb03d0c760aecd7da3ee27d3bf3908f5059d8f504"
# Eixos locais da anatomia, alinhados à diagonal da cena.
M = np.array([[1, -1, 0], [1, 1, 0], [0, 0, 2**.5]]) / 2**.5
TAIL = [(-.08,-.08,.51), (0,.08,.41), (.01,.28,.34), (-.08,.37,.29),
        (-.23,.32,.22), (-.36,.12,.15), (-.37,-.09,.15), (-.31,-.20,.18), (-.16,-.25,.23)]


def check(ok, message):
    if not ok:
        raise RuntimeError(message)


def vertices(obj):
    mesh = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    return np.array([mesh.matrix_world @ v.co for v in mesh.data.vertices])


def skeleton():
    bpy.ops.object.select_all(action="DESELECT")
    data = bpy.data.armatures.new("Kouryshuu")
    rig = bpy.data.objects.new("Kouryshuu_Rig", data)
    bpy.context.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")

    def bone(name, start, end, parent=None):
        b = data.edit_bones.new(name)
        b.head, b.tail = np.array(start) @ M.T, np.array(end) @ M.T
        if parent:
            b.parent = data.edit_bones[parent]

    bone("root", (-.07,-.11,0), (-.07,-.11,.45))
    bone("torso", (-.07,-.11,.45), (-.07,-.11,.78), "root")
    bone("cabeca", (-.07,-.11,.78), (-.07,-.12,.95), "torso")
    for side, sign in [("E",1), ("D",-1)]:
        joint = (-.07+sign*.20, .01, .88)
        bone("asa_"+side, (-.07+sign*.13,-.04,.65), joint, "torso")
        bone("ponta_"+side, joint, (-.07+sign*.74,0,.60), "asa_"+side)
    for i, (a,b) in enumerate(zip(TAIL, TAIL[1:])):
        bone(f"cauda_{i}", a, b, f"cauda_{i-1}" if i else "root")
    bpy.ops.object.mode_set(mode="OBJECT")
    return rig


def bind(obj, rig, xyz):
    x, y, z = xyz.T
    weights = {}
    if obj.name.endswith("Corpo"):
        chest = np.clip((z-.52)/.17, 0, 1)
        head = np.clip((z-.77)/.055, 0, 1)
        weights = dict(root=1-chest, torso=chest-head, cabeca=head)
    elif obj.name.endswith("Cauda"):
        # Distância ao longo da curva para não misturar os dois lados da volta.
        starts = np.array(TAIL[:-1])
        delta = np.diff(TAIL, axis=0)
        rel = xyz[:,None,:] - starts
        t = np.clip((rel*delta).sum(2)/(delta**2).sum(1),0,1)
        nearest = np.linalg.norm(rel-t[:,:,None]*delta, axis=2).argmin(1)
        s = nearest + t[np.arange(len(x)),nearest] - .5
        s = np.clip(s,0,len(starts)-1)
        for i in range(len(starts)):
            weights[f"cauda_{i}"] = np.maximum(0,1-abs(s-i))
    else:
        side = obj.name[-1]
        tip = np.clip((abs(x+.07)-.22)/.25,0,1)
        weights = {"asa_"+side:1-tip, "ponta_"+side:tip}
    check(np.allclose(sum(weights.values()),1), "Pesos incompletos")
    for name, values in weights.items():
        check(name not in obj.vertex_groups, "Grupo preexistente "+name)
        group = obj.vertex_groups.new(name=name)
        for i in np.flatnonzero(values):
            group.add([int(i)], float(values[i]), "REPLACE")
    obj.modifiers.new("Rig", "ARMATURE").object = rig


def verify(rig, meshes, rest):
    def sample():
        bpy.context.view_layer.update()
        return {k:vertices(o) for k,o in meshes.items()}

    def error(a,b):
        return float(np.max(np.linalg.norm(a-b,axis=1)))

    def neutral():
        current = sample()
        check(all(error(rest[k],v)<1e-6 for k,v in current.items()), "Base deslocada")

    neutral()
    def surface(k, coords):
        return BVHTree.FromPolygons(coords.tolist(), [p.vertices[:] for p in meshes[k].data.polygons])
    body = surface("Corpo", rest["Corpo"])

    def contacts(coords):
        # Região abaixo da inserção da cauda, junto da pata e da espada.
        return {j for _,j in body.overlap(surface("Cauda", coords))
                if coords[list(meshes["Cauda"].data.polygons[j].vertices),2].min() < .35}

    baseline = contacts(rest["Cauda"])
    print("Contato inferior em repouso (faces):",len(baseline))
    feet = rest["Corpo"][:,2] < .1
    for name, part in [("cabeca","Corpo"), ("asa_E","Asa_E"), ("asa_D","Asa_D"),
                       ("ponta_E","Asa_E"), ("ponta_D","Asa_D"), ("cauda_0","Cauda"),
                       ("cauda_4","Cauda"), ("cauda_7","Cauda")]:
        b = rig.pose.bones[name]
        b.rotation_mode = "XYZ"
        b.rotation_euler.x = np.deg2rad(-2) if name in ("cauda_0","cauda_4") else .08
        pose = sample()
        if part == "Cauda":
            remaining = contacts(pose[part])
            check(not (remaining-baseline), "Novo contato "+name)
            if name != "cauda_7":
                check(not remaining, "Contato inferior em "+name)
        check(error(rest[part],pose[part])>.001, "Sem resposta em "+name)
        check(error(rest["Corpo"][feet],pose["Corpo"][feet])<1e-6, "Pés deslocados")
        check(all(error(rest[k],v)<1e-6 for k,v in pose.items() if k!=part), "Influência cruzada")
        edges = np.array([e.vertices[:] for e in meshes[part].data.edges])
        def lengths(v):
            return np.linalg.norm(v[edges[:,0]]-v[edges[:,1]],axis=1)
        before = lengths(rest[part])
        valid = before>1e-5
        ratio = lengths(pose[part])[valid]/before[valid]
        print(name, round(ratio.min(),3), round(ratio.max(),3))
        check(ratio.min()>.7 and ratio.max()<1.3, "Rever deformação em "+name)
        b.rotation_euler.x = 0
        neutral()


def main():
    check(hashlib.sha256(SOURCE.read_bytes()).hexdigest()==SHA, "Rever versão e permissão")
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE), load_ui=False, use_scripts=False)
    meshes = {k:bpy.data.objects["Kouryshuu_"+k] for k in PROFILE["partes"]}
    for obj in meshes.values():
        print(obj.name, list(obj.vertex_groups.keys())[:4], list(obj.modifiers.keys()))
        check(not obj.find_armature(), "Malha já articulada")
    rest = {k:vertices(o) for k,o in meshes.items()}
    folder = SOURCE.parent.parent / "Rig"
    if "--" in sys.argv:
        arg = sys.argv[sys.argv.index("--")+1:]
        check(len(arg)==1 and arg[0].isdigit(), "Informe a versão numérica do rig")
        out = folder/f"Kouryshuu_Rig_v{int(arg[0]):02d}.blend"
        bpy.ops.wm.open_mainfile(filepath=str(out), load_ui=False, use_scripts=False)
        meshes = {k:bpy.data.objects["Kouryshuu_"+k] for k in PROFILE["partes"]}
        verify(bpy.data.objects["Kouryshuu_Rig"],meshes,rest)
        print("Conferido",out.name)
        return
    rig = skeleton()
    for k,o in meshes.items():
        bind(o,rig,rest[k] @ M)
    verify(rig,meshes,rest)
    for name in PROFILE["texturas"]:
        img = next(i for i in bpy.data.images if Path(bpy.path.abspath(i.filepath)).name==name)
        if not img.packed_file:
            img.pack()
        check(img.packed_file, "Textura ausente")
    rig["uso"] = "Somente teste interno"
    folder.mkdir(exist_ok=True)
    out = next(folder/f"Kouryshuu_Rig_v{i:02d}.blend" for i in range(1,100)
               if not (folder/f"Kouryshuu_Rig_v{i:02d}.blend").exists())
    bpy.ops.wm.save_as_mainfile(filepath=str(out), copy=True)
    bpy.ops.wm.open_mainfile(filepath=str(out), load_ui=False, use_scripts=False)
    check(all(error < 1e-6 for error in (np.abs(vertices(bpy.data.objects["Kouryshuu_"+k])-v).max()
                                        for k,v in rest.items())), "Falha na releitura")
    print(out.name, hashlib.sha256(out.read_bytes()).hexdigest())


main()
