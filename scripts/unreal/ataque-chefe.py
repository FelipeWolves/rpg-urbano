"""P2-05D · ensaio interno de golpe com a garra livre. Não resolve dano."""
import hashlib
from math import radians
from pathlib import Path
import runpy
import sys

import bpy
from mathutils import Euler, Matrix, Vector
import numpy as np

idle = runpy.run_path(str(Path(__file__).with_name("repouso-chefe.py")))
check = idle["check"]
SOURCE = idle["OUTPUT"]
SHA = "bf6cfee4529b44dbed0b1bf1b85794b7f18d9a186e968613a1c4d2a7eabd1dca"
OUT = SOURCE.with_name("Kouryshuu_Ataque_v01.blend")
BASIS = Matrix.Rotation(radians(45), 3, 'Z')
ARM = ("braco_E", "antebraco_E", "garra_E")
IMPACT = 13
END = 43


def bind_arm(rig, obj):
    points = [(.075,-.080,.678), (.156,-.068,.586), (.222,-.136,.478), (.225,-.17,.38)]
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    parent = rig.data.edit_bones["torso"]
    for name,a,b in zip(ARM,points,points[1:]):
        bone = rig.data.edit_bones.new(name)
        bone.head, bone.tail = BASIS @ Vector(a), BASIS @ Vector(b)
        bone.parent = parent
        parent = bone
    bpy.ops.object.mode_set(mode="OBJECT")
    groups = [obj.vertex_groups.new(name=n) for n in ARM]

    def ramp(v):
        t = max(0.,min(1.,v))
        return t*t*(3-2*t)

    for v in obj.data.vertices:
        x,y,z = BASIS.transposed() @ (obj.matrix_world @ v.co)
        if z<.36 or x<.025:
            continue
        shoulder = ramp((x-.027)/.12)*ramp((.79-z)/.095)
        if z<.56:
            shoulder = ramp((x-.125)/.02)
        if not shoulder:
            continue
        elbow = ramp((.62-z+.45*(x-.156))/.078)
        wrist = ramp((.513-z)/.07)
        for index,weight in [(g.group,g.weight) for g in v.groups]:
            obj.vertex_groups[index].add([v.index], weight*(1-shoulder), 'REPLACE')
        for group,weight in zip(groups, (1-elbow,elbow*(1-wrist),elbow*wrist)):
            if weight:
                group.add([v.index], shoulder*weight, 'REPLACE')


def animate(scene, rig):
    scene.frame_set(1)
    bones = rig.pose.bones
    rest = {b.name:b.rotation_euler.copy() for b in bones}
    original = rig.animation_data.action
    for name in ARM:
        bones[name].rotation_mode = "XYZ"
        bones[name].keyframe_insert(data_path="rotation_euler",frame=1,group=name)
    original.use_fake_user = True
    rig.animation_data.action = None
    for b in bones:
        b.rotation_mode = "XYZ"
        b.rotation_euler = rest[b.name]
    scene.frame_end = END
    for frame,label in [(1,"Base"),(8,"Preparar"),(IMPACT,"Contato visual"),(17,"Continuação"),(END,"Repouso")]:
        scene.timeline_markers.new(label,frame=frame)

    # Rotações relativas na base anatômica. A garra fecha o arco depois do cotovelo.
    def pose(name, angles):
        b = bones[name]
        axes = b.bone.matrix_local.to_3x3().transposed() @ BASIS
        offset = Euler(tuple(map(radians,angles))).to_matrix()
        rot = axes @ offset @ axes.transposed() @ rest[name].to_matrix()
        b.rotation_euler = rot.to_euler('XYZ', b.rotation_euler)
        b.keyframe_insert(data_path="rotation_euler",frame=frame,group=name)

    # Quadro, braço, antebraço, pulso, tronco, cabeça, asa, ponta e cauda.
    keys = [
        (1, (0,0,0), 0,0,0,0,0,0,0),
        (5, (6,-15,7), -13,10,-.7,3,4,1,1),
        (8, (8,-26,9), -30,18,-1.6,6,8,5,3),
        (10, (-14,-31,0), -27,22,-.5,2,7,8,4),
        (12, (-42,-22,-16), -15,12,2,-5,-1,5,3),
        (IMPACT, (-52,-10,-22), -22,-4,3,-6,-4,2,2),
        (14, (-46,-3,-25), -18,-12,3.1,-6,-6,-1,1),
        (17, (-36,3,-33), -8,-16,2.3,-3,-8,-6,-3),
        (21, (-24,3,-26), -9,-8,1.6,-2,-5,-7,-5),
        (28, (-11,-6,-9), -9,2,.5,1,1,-2,-3),
        (35, (2,-3,0), -3,3,-.3,1,2,1,1),
        (END, (0,0,0), 0,0,0,0,0,0,0),
    ]
    for frame,arm,elbow,wrist,chest,head,wing,tip,tail in keys:
        pose(ARM[0],arm)
        pose(ARM[1],(elbow,0,0))
        pose(ARM[2],(wrist,0,0))
        pose("torso",(chest,0,-chest*.5))
        pose("cabeca",(-head*.65,0,-chest))
        for side,sign in (("E",1),("D",-1)):
            pose("asa_"+side,(0,-sign*wing,sign*wing*.4))
            pose("ponta_"+side,(0,-sign*tip,0))
        for i in (6,7):
            pose(f"cauda_{i}",(0,0,tail*(i-5)*.45))
    # Repetir explicitamente canais constantes para a troca de ação e a exportação.
    bones["torso"].keyframe_insert(data_path="location",frame=1,group="torso")
    for name in ("cauda_4","cauda_5"):
        bones[name].keyframe_insert(data_path="rotation_euler",frame=1,group=name)
    rig.animation_data.action.name = "Kouryshuu_Garra_01"
    scene.frame_set(1)


def refine(scene, rig, obj):
    # Ajuste de pesos por aresta na região móvel. Limita a distorção nas poses
    # amostradas sem mover vértices da malha de referência nem gerar shape keys.
    xyz = np.array([obj.matrix_world @ v.co for v in obj.data.vertices])
    x,_,z = (xyz @ np.array(BASIS)).T
    mobile = ((x>-.03)&(z>.565)&(z<.795)) | ((x>.136)&(z>.36)&(z<=.565))
    pairs = np.array([e.vertices[:] for e in obj.data.edges])
    ids,idx = np.unique(pairs[mobile[pairs].any(axis=1)],return_inverse=True)
    a,b = idx.reshape(-1,2).T
    length = np.linalg.norm(xyz[ids[a]]-xyz[ids[b]],axis=1)
    check(length.min()>1e-6,"Aresta degenerada")
    names = [g.name for g in obj.vertex_groups]
    weights = np.zeros((len(ids),len(names)))
    for row,index in enumerate(ids):
        for g in obj.data.vertices[int(index)].groups:
            weights[row,g.group] = g.weight
    frames = []
    for frame in (5,7,8,9,10,11,12,13,14,15,17,20,24):
        scene.frame_set(frame)
        mats = np.array([rig.pose.bones[n].matrix @ rig.data.bones[n].matrix_local.inverted() for n in names])
        frames.append(xyz[ids] @ mats[:,:3,:3].transpose(0,2,1)+mats[:,:3,3,None].transpose(0,2,1))
    positions = np.array(frames).transpose(0,2,1,3)
    # Projetar as correções nos pares de ossos adjacentes de cada articulação.
    # Relaxação simultânea com passo limitado pela derivada local.
    rows = np.arange(len(ids))
    joint = np.where(z[ids]<.515,2,np.where((z[ids]<.612)&(x[ids]>.14),1,0))
    chain = [names.index(n) for n in ("torso",*ARM)]
    left,right = np.array(chain)[joint],np.array(chain)[joint+1]
    neutral = np.einsum("fvbc,vb->fvc",positions,weights)
    direction = positions[:,rows,right]-positions[:,rows,left]
    direction[:,~mobile[ids]]=0
    delta = np.zeros(len(ids))
    lo,hi = -weights[rows,right],weights[rows,left]
    for _ in range(1050):
        v = neutral+direction*delta[None,:,None]
        edge = v[:,a]-v[:,b]
        size = np.linalg.norm(edge,axis=2)
        error = size-np.clip(size,.74*length,1.26*length)
        f,e = np.nonzero(error)
        if not len(e):
            break
        unit = edge[f,e]/size[f,e,None]
        u,w = a[e],b[e]
        du = (direction[f,u]*unit).sum(1)
        dw = -(direction[f,w]*unit).sum(1)
        deriv = np.r_[du,dw]
        indices = np.r_[u,w]
        scale = np.r_[length[e],length[e]]
        grad = np.bincount(indices,deriv*np.tile(error[f,e],2)/scale**2,minlength=len(ids))
        bound = np.bincount(indices,(deriv/scale)**2,minlength=len(ids))
        delta = np.clip(delta-np.clip(.36*grad/(bound+.05),-.002,.002),lo,hi)
    for i in np.flatnonzero(delta):
        for j,d in ((left[i],-delta[i]),(right[i],delta[i])):
            obj.vertex_groups[int(j)].add([int(ids[i])],float(weights[i,j]+d),"REPLACE")
    scene.frame_set(1)


def main():
    args = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    movie = args == ["previa"]
    if movie:
        args = []
    check(args in ([],["gravar"],["ensaio"]), "Use gravar, ensaio, previa ou omita para conferir")
    if args:
        check(hashlib.sha256(SOURCE.read_bytes()).hexdigest()==SHA, "Rever fonte")
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE if args else OUT), load_ui=False, use_scripts=False)
    rig = bpy.data.objects["Kouryshuu_Rig"]
    scene = bpy.context.scene
    if args:
        bind_arm(rig,bpy.data.objects["Kouryshuu_Corpo"])
        animate(scene,rig)
        refine(scene,rig,bpy.data.objects['Kouryshuu_Corpo'])
    idle["validate"](scene,rig,END-1,IMPACT)
    attack = rig.animation_data.action
    def vertices():
        obj = bpy.data.objects["Kouryshuu_Corpo"].evaluated_get(bpy.context.evaluated_depsgraph_get())
        return np.array([v.co for v in obj.data.vertices])
    start = vertices()
    scene.frame_set(IMPACT)
    rig.animation_data.action = bpy.data.actions["Kouryshuu_Repouso_01"]
    scene.frame_set(1)
    check(abs(vertices()-start).max()<1e-6,"Descontinuidade ao sair do repouso")
    idle["validate"](scene,rig)
    rig.animation_data.action = attack
    scene.frame_set(1)
    check(abs(vertices()-start).max()<1e-6,"Descontinuidade no retorno")
    if args==["gravar"]:
        check(not OUT.exists(),"Preservar versão anterior")
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT),copy=True)
    if args!=["ensaio"]:
        print(OUT.name,hashlib.sha256(OUT.read_bytes()).hexdigest())
    if movie:
        render = runpy.run_path(str(Path(__file__).with_name("previa-chefe.py")))
        render["preview"](scene,rig,idle["ROOT"] / "build/qa-p2/rig/ataque")


main()
