"""Inspect the saved Blender assembly independently of the cut operation."""
import bpy, numpy as np
from pathlib import Path
base = Path(__file__).resolve().parents[2]/'build/qa-p2/ter/terreo'
bpy.ops.wm.open_mainfile(filepath=str(base/'Terreo.blend'),load_ui=False,use_scripts=False)
end=0.
for name in ('fachada','atrio','onibus'):
    obj=bpy.data.objects[name]
    mesh=obj.data
    assert mesh.uv_layers and mesh.materials
    v=np.empty((len(mesh.vertices),3),dtype='f')
    mesh.vertices.foreach_get('co',v.ravel())
    m=np.array(obj.matrix_world)
    v=v@m[:3,:3].T+m[:3,3]
    assert abs(end-v[:,1].min())<.005, name
    end=v[:,1].max()
    ids=np.empty((len(mesh.loop_triangles),3),dtype='i')
    mesh.loop_triangles.foreach_get('vertices',ids.ravel())
    for chunk in np.array_split(ids,16):
        low=v[chunk].min(axis=1)
        high=v[chunk].max(axis=1)
        blocked=(low[:,0]<6.49)&(high[:,0]>-6.49)&(low[:,2]<5.79)&(high[:,2]>.01)&(low[:,1]<122.99)
        if blocked.any(): raise ValueError((name,int(blocked.sum())))
    print('TER_CLEAR',name,round(float(end),3),len(ids))
assert abs(end-184)<.005
for im in bpy.data.images:
    if im.users and im.source=='FILE' and not im.packed_file:
        assert Path(bpy.path.abspath(im.filepath)).is_file(), im.filepath
print('TER_CLEAR ok')
