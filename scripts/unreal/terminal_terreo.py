"""TER-MOD-01. Blender 5.3. Ground study in metres, plaza at Y=0, buses beyond Y=110."""
from pathlib import Path
import csv, hashlib, json, sys
import bpy
import numpy as np
from mathutils import Matrix

root = Path(__file__).resolve().parents[2]
base = root / "build/qa-p2/ter"
source = base / sys.argv[-1]
dest = base / "terreo"
dest.mkdir(exist_ok=True)
with (root/"docs/regulatorio/ter-partes.csv").open(encoding="utf-8-sig") as f:
    for row in csv.DictReader(f):
        p = source / row["Modulo"] / row["Copia"]
        if hashlib.sha256(p.read_bytes()).hexdigest() != row["SHA256"].lower():
            raise ValueError(p)

# Scale by storeys rather than matching overall width. Remove the blind
# rear box of the facade. The bus station faces the back of the hall.
parts = {"fachada": (63., 0., .019, 1), "atrio": (92.5, 17.5, .024, 1),
         "onibus": (74., 110., .012, -1)}
result = {}
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system='METRIC'

def field(collection, attr, n, dtype='f'):
    arr = np.empty(len(collection)*n, dtype=dtype)
    collection.foreach_get(attr,arr)
    return arr.reshape(-1,n)

def build(key, scale, start, floor, sign):
    with bpy.data.libraries.load(str(source/key/"teste.blend"), link=False) as (lib, data):
        data.objects = lib.objects
    obj, = [o for o in data.objects if o.type == 'MESH']
    scene.collection.objects.link(obj)
    bpy.context.view_layer.update()
    original = obj.data
    mat = np.asarray(obj.matrix_world)
    v = field(original.vertices,'co',3) @ mat[:3,:3].T + mat[:3,3]
    v[:,:2] *= sign
    v[:,0] -= (v[:,0].min()+v[:,0].max())*.5
    v[:,1] -= v[:,1].min()
    v[:,2] -= floor
    v *= scale
    v[:,1] += start
    triangles = field(original.loop_triangles,'vertices',3,'i')
    # Conservative swept box. Rebuild the pavement separately in the preview.
    low = v[triangles].min(axis=1)
    high = v[triangles].max(axis=1)
    crossing = (low[:,0]<6.5) & (high[:,0]>-6.5) & (low[:,2]<5.8) & (high[:,2]>-.25)
    if key=='onibus':
        crossing &= low[:,1]<123.
    keep = ~crossing
    if key=='fachada':
        keep &= low[:,1]<17.5
        v[:,1]=np.minimum(v[:,1],17.5)
    # Drop zero-area faces of the trimmed reveal. Preserve per-corner UVs.
    a,b,c = v[triangles].transpose(1,0,2)
    keep &= np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-9
    corners = field(original.loop_triangles,'loops',3,'i')[keep].ravel()
    uv = field(original.uv_layers.active.data,'uv',2)[corners]
    indexes, inverse = np.unique(triangles[keep].ravel(),return_inverse=True)
    xyz = v[indexes].astype('f')
    mesh = bpy.data.meshes.new(key)
    mesh.vertices.add(len(xyz))
    mesh.vertices.foreach_set('co',xyz.ravel())
    mesh.loops.add(len(inverse))
    mesh.loops.foreach_set('vertex_index',inverse.astype('i').ravel())
    mesh.polygons.add(len(inverse)//3)
    mesh.polygons.foreach_set('loop_start',np.arange(0,len(inverse),3,dtype='i'))
    mesh.update(calc_edges=True)
    mesh.uv_layers.new().data.foreach_set('uv',uv.ravel())
    if mesh.validate():
        raise ValueError("Geometry changed: "+key)
    mesh.materials.append(original.materials[0])
    mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),dtype=bool))
    obj.data=mesh
    obj.parent=None
    obj.matrix_world=Matrix.Identity(4)
    obj.name=key
    bpy.data.meshes.remove(original)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.context.view_layer.update()
    # Export local vertices (+Y towards buses) with their common pivot.
    bpy.ops.export_scene.fbx(filepath=str(dest/(key+'.fbx')),use_selection=True,
        object_types={'MESH'},use_mesh_modifiers=False,axis_forward='-Y',axis_up='Z',
        bake_anim=False,apply_unit_scale=True,path_mode='STRIP')
    result[key]=dict(lo=xyz.min(axis=0).tolist(),hi=xyz.max(axis=0).tolist(),
        triangles=len(mesh.polygons),cut=int(crossing.sum()))
    print(key,result[key],flush=True)

for key,args in parts.items():
    build(key,*args)
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.mesh.primitive_cube_add(size=1,location=(61,0,0))
path=bpy.context.object
path.name="Passagem central"
path.location=(0,61,-.124)
path.dimensions=(13.2,124,.25)
scene.render.fps=30
for im in bpy.data.images:
    if im.users and im.source=='FILE' and not im.packed_file:
        im.filepath=bpy.path.abspath(im.filepath,library=im.library)
        if not Path(im.filepath).is_file(): raise ValueError(im.filepath)
bpy.ops.wm.save_as_mainfile(filepath=str(dest/'Terreo.blend'))
(dest/'medidas.json').write_text(json.dumps(result,indent=2))
