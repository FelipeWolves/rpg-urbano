"""Blender 5.3 · derivado de teste interno do Igor Mestiço para o Atlas.
Executar com --factory-startup -b --python-exit-code 1 --python neste arquivo.
Preserva o FBX de origem. Gera o editável e o FBX da saudação em Mestico-integracao.
"""
import math
from pathlib import Path
import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

root = Path(__file__).resolve().parents[2]
folder = root / 'entregas/07-cenarios3d-personagens-animacoes/Personagens/Igor/Mestico-integracao'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=str(folder/'SK_IgorMestico.fbx'), use_anim=False)
ob = next(o for o in bpy.data.objects if o.type == 'MESH')
old = ob.parent
world = ob.matrix_world.copy()
ob.parent = None
ob.modifiers.clear()
ob.vertex_groups.clear()
ob.data.transform(world)
ob.matrix_world = Matrix.Identity(4)
bpy.data.objects.remove(old, do_unlink=True)
ob.name = 'Igor_Atlas'
sc = bpy.context.scene
img = next(n.image for n in ob.active_material.node_tree.nodes if n.type == 'TEX_IMAGE')
img.filepath = str(folder/'IgorMestico_BaseColor.jpg')
img.reload()
img.pack()
pixels = np.empty(img.size[1]*img.size[0]*4,dtype=np.float32)
img.pixels.foreach_get(pixels)
pixels = pixels.reshape(img.size[1],img.size[0],4)
me = ob.data
assert len(me.vertices) == 21902 and img.size[0] == 4096, 'Revisar o molde de origem'
v = np.array([p.co[:] for p in me.vertices])
uv = np.array([p.uv[:] for p in me.uv_layers.active.data])
idx = np.array([i.vertex_index for i in me.loops])
xy = (uv*img.size[:]).astype(int)%img.size[:]
color = np.zeros_like(v)
color[idx] = pixels[xy[:,1],xy[:,0],:3]
x,y,z = v.T
red,green,blue = color.T
# Usar trechos internos da própria textura para o pelo, tecido e detalhes.
def swatch(rgb):
    diff = np.linalg.norm(color-rgb,axis=1)
    for i in np.argsort(diff)[:1500]:
        a,b = xy[np.nonzero(idx==i)[0][-1]]
        if a<20 or b<20: continue
        patch = pixels[b-16:b+17,a-16:a+17,:3]
        if np.max(np.abs(patch-rgb)) < .105:
            return Vector((a/4096,b/4096))
    return Vector(uv[np.nonzero(idx==diff.argmin())[0][-1]])
fur = swatch((.735,.455,.145))
tan = swatch((.645,.38,.12))
cloth = swatch((.145,.125,.177))
ink = swatch((.065,.06,.085))
trim = swatch((.55,.12,.16))
# Isolar a ilha do corpo, preservando alças e mochila.
bm = bmesh.new()
bm.from_mesh(me)
bm.verts.ensure_lookup_table()
layer = bm.loops.layers.uv.active
seed = bm.verts[int(z.argmin())]
def island(seed):
    todo = [seed]
    seen = {seed}
    while todo:
        a = todo.pop()
        for edge in a.link_edges:
            b = edge.other_vert(a)
            if b not in seen:
                seen.add(b)
                todo.append(b)
    return seen
body = island(seed)
if len(body) != 14448:
    body = island(bm.verts[int(x.argmax())])
assert len(body)==14448
skin = (red>.32)&(green>.175)&(blue<red*.64)
watch = (x>.156)&(y<-.038)&(y>-.184)&(z>.46)&(z<.536)
cut = (z<.588)&(z>.411)&(abs(x)>.085)&(y<.075)&(skin|watch)
remove = [a for a in body if cut[a.index]]
bmesh.ops.delete(bm,geom=remove,context='VERTS')
anchor = next(a for a in body if a.is_valid and a.co.z<.1)
keep = island(anchor)
bmesh.ops.delete(bm,geom=[a for a in body if a.is_valid and a not in keep],context='VERTS')
# Fechar as antigas aberturas dos bolsos e as bases dos cotovelos.
border = [e for e in bm.edges if e.is_boundary and e.verts[0] in keep and .37<e.verts[0].co.z<.63]
caps = bmesh.ops.holes_fill(bm,edges=border,sides=0)['faces']
for f in caps:
    for loop in f.loops:
        loop[layer].uv = fur if f.calc_center_median().z>.56 else cloth
    f.smooth=True
assert not any(e.is_boundary for e in border), 'Revisar abertura no corte'
bmesh.ops.triangulate(bm,faces=caps)
# Recolher o antigo corte para dentro da articulação arredondada.
for a in keep:
    px,py,pz = a.co
    if .135<px<.157 and -.12<py<.02 and .534<pz<.624:
        a.co.x = min(px,.139)
        continue
    if abs(px)>.132 and .55<pz<.641 and py<.086:
        center = Vector((-.207,-.085,.606) if px<0 else (.222,-.036,.606))
        delta = a.co-center
        if delta.length<.106:
            factor = min(1, max(0,(.641-pz)/.044))
            a.co = a.co.lerp(center+delta.normalized()*min(.039,delta.length),factor)
bm.to_mesh(me)
bm.free()
me.update()
if me.has_custom_normals:
    bpy.context.view_layer.objects.active = ob
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
# Rig local da vitrine. Preserva o esqueleto de produção na fonte.
bpy.ops.object.armature_add(enter_editmode=True)
arm = bpy.context.object
arm.name = 'Armature'
bones = arm.data.edit_bones
bones.remove(bones[0])
def bone(name, a, b, parent='root'):
    j = bones.new(name)
    j.head, j.tail = a,b
    if parent: j.parent = bones[parent]
bone('root',(0,0,0),(0,0,.48),None)
bone('head',(.019,-.042,.826),(.019,-.05,.94))
sides = [('r',-1,Vector((-.207,-.085,.606))),('l',1,Vector((.222,-.036,.606)))]
def wrist(elbow,s):
    return elbow+Vector((s*.039,-.053,-.148))
for side,s,e in sides:
    w = wrist(e,s)
    bone('lowerarm_'+side,e,w)
    bone('hand_'+side,w,w+Vector((0,-.014,-.076)),'lowerarm_'+side)
bpy.ops.object.mode_set(mode='OBJECT')
ob.parent=arm
ob.modifiers.new('Atlas','ARMATURE').object=arm
groups = {b.name:ob.vertex_groups.new(name=b.name) for b in arm.data.bones}
for a in me.vertices:
    h = max(0,min(1,(a.co.z-.828)/.044))
    if h: groups['head'].add([a.index],h,'REPLACE')
    if h<1: groups['root'].add([a.index],1-h,'REPLACE')
bm=bmesh.new()
bm.from_mesh(me)
layer=bm.loops.layers.uv.active
weights=bm.verts.layers.deform.verify()
# Perfis horizontais fechados, do topo à base. Cada peça recebe UV e pesos.
def loft(center, profile, joint, tone, steps=16):
    rows=[]
    for dx,dy,dz,rx,ry in profile:
        ring=[]
        for i in range(steps):
            t=math.tau*i/steps
            p=bm.verts.new(center+Vector((dx+rx*math.cos(t),dy+ry*math.sin(t),dz)))
            p[weights][groups[joint].index]=1
            ring.append(p)
        rows.append(ring)
    def face(points):
        f=bm.faces.new(points)
        f.smooth=True
        for l in f.loops:
            dv=l.vert.co-center
            l[layer].uv=tone+Vector((dv.x*.031,dv.z*.014))
    face(rows[0])
    for a,b in zip(rows,rows[1:]):
        for i in range(steps):
            face([a[i-1],b[i-1],b[i],a[i]])
    face(rows[-1][::-1])
for side,s,e in sides:
    w=wrist(e,s)
    fore='lowerarm_'+side
    hand='hand_'+side
    loft(e,[(s*d,y,h,rx,ry) for d,y,h,rx,ry in [
        (0,0,.049,.016,.025),(0,0,.03,.043,.05),(.002,0,.006,.055,.058),
        (.005,-.004,-.018,.056,.058),(.012,-.01,-.038,.055,.058),
        (.021,-.019,-.06,.052,.055),(.028,-.032,-.083,.042,.046),
        (.034,-.045,-.113,.032,.036),(.039,-.053,-.148,.029,.033),
        (.04,-.055,-.157,.024,.026)]],fore,fur,24)
    # Munhequeira com frisos e relógio no braço esquerdo.
    for h,t,r,d in [(.016,ink,.035,.017),(.024,trim,.036,.002),(.006,cloth,.036,.002)]:
        loft(w,[(-.004*s,.005,h+d,r-.001,r+.001),(-.003*s,.004,h,r+.001,r+.003),
                (-.001*s,.002,h-d,r-.001,r+.001)],fore,t)
    if side=='l':
        loft(w,[(.031,-.002,h,.009,r) for h,r in [(.033,.012),(.028,.02),(.004,.02),(-.001,.011)]],fore,cloth)
    loft(w,[(0,0,.008,.024,.026),(.002*s,-.004,-.01,.028,.034),
            (.004*s,-.009,-.031,.026,.04),(.005*s,-.014,-.052,.021,.04),
            (.004*s,-.014,-.061,.015,.033)],hand,fur)
    for i,length in enumerate([.048,.054,.05,.041]):
        j=i-1.5
        d=.0106-.0005*max(0,i-1)
        loft(w,[((.006-dx)*s,-.014+j*(.018+.002*u)-.006*u,-.049-length*u,d*r,d*r*.89)
                for u,dx,r in [(0,0,.84),(.17,0,1),(.47,.003,.96),(.71,.008,.86),(.92,.014,.74),(1,.017,.38)]],hand,fur,10)
    loft(w,[(s*dx,dy,dz,r,r) for dx,dy,dz,r in [
        (-.003,-.019,-.007,.01),(-.009,-.031,-.023,.017),(-.013,-.048,-.037,.015),
        (-.019,-.062,-.052,.012),(-.021,-.068,-.061,.009),(-.022,-.069,-.064,.005)]],hand,tan,12)
bm.to_mesh(me)
bm.free()
me.update()
sc.render.fps=30
sc.frame_start,sc.frame_end=1,61
# Saudação de dois segundos. O primeiro e o último quadros são a pose de repouso.
def rot(axis,a):
    return Matrix.Rotation(math.radians(a),4,axis)
for frame,lift,swing,twist,nod in [
        (1,0,0,0,0),(5,4,3,0,2),(12,65,9,15,5),(20,132,5,55,-2),
        (26,140,-7,68,-4),(33,135,9,61,1),(40,137,-5,64,3),
        (47,109,6,49,1),(55,24,5,8,-2),(59,2,0,0,0),(61,0,0,0,0)]:
    for name,R in [('lowerarm_r',rot('Y',-swing)@rot('X',-lift)),
                   ('hand_r',rot('X',-twist*.43)@rot(Vector((-.039,-.053,-.148)),-twist)),
                   ('head',rot('X',nod)),('lowerarm_l',rot('X',-.04*lift))]:
        b=arm.pose.bones[name]
        rest=b.bone.matrix_local.to_3x3()
        q=(rest.inverted()@R.to_3x3()@rest).to_quaternion()
        q.make_compatible(b.rotation_quaternion)
        b.rotation_quaternion=q
        b.keyframe_insert(data_path='rotation_quaternion',frame=frame)
arm.animation_data.action.name='Saudacao'
sc.frame_set(1)
bpy.ops.object.select_all(action='DESELECT')
ob.select_set(True)
arm.select_set(True)
bpy.context.view_layer.objects.active=arm
# Medir contatos em cada quadro, inclusive no retorno e nas duas mãos.
from mathutils.bvhtree import BVHTree
faces = {key:[] for key in groups}
owner = [ob.vertex_groups[max(v.groups,key=lambda w:w.weight).group].name for v in me.vertices]
for f in me.polygons:
    faces[owner[f.vertices[0]]].append(tuple(f.vertices))
hand_ids = {i for f in faces['hand_r'] for i in f}
positions=[]
for frame in range(1,62):
    sc.frame_set(frame)
    evaluated=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    coords=[v.co.copy() for v in evaluated.vertices]
    if frame==1:
        static=BVHTree.FromPolygons(coords,faces['root'])
        start=coords
    for key in ['hand_r','hand_l']:
        hand=BVHTree.FromPolygons(coords,faces[key])
        assert not static.overlap(hand), (frame,key,'contato no corpo')
    positions.append(max(coords[i].z for i in hand_ids))
assert max(positions)-positions[0]>.30
assert max((a-b).length for a,b in zip(start,coords))<.0001
sc.frame_set(1)
print('IGOR 61 quadros, mãos livres e retorno confirmado')
sc.frame_set(1)

img.filepath='//IgorMestico_BaseColor.jpg'
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'IgorLivre.blend'),compress=True,relative_remap=False)
bpy.ops.export_scene.fbx(filepath=str(folder/'SK_IgorLivre.fbx'),use_selection=True,
    object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=True,
    bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,
    path_mode='STRIP')
