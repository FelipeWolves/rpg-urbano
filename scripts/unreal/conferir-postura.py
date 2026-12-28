"""Reabre a prévia sem scripts e confere a geometria avaliada, em lote."""
import bpy, numpy as np
from pathlib import Path
folder=Path(__file__).resolve().parents[2]/'build/qa-p2/pve08/jackky-passos'
bpy.ops.wm.open_mainfile(filepath=str(folder/'Jackky-Postura.blend'),load_ui=False,use_scripts=False)
scene=bpy.context.scene
obj=next(iter(scene.objects))
def cloud(i):
    scene.frame_set(i)
    ev=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    a=np.empty(3*len(ev.data.vertices),dtype=np.float32)
    ev.data.vertices.foreach_get("co",a)
    return a.reshape(-1,3)
ref=cloud(1)
for frame in [27,75,83,139,187,213,285,297,381,453,479]:
    x=cloud(frame)
    delta=np.linalg.norm(x-ref,axis=1).max()
    print(frame,round(float(delta),4))
    valid = delta<.01 if frame in [27,187,213,453,479] else delta>3
    if not valid:
        raise ValueError(f'Prévia divergente no quadro {frame}')
print('PREVIA_OK',scene.frame_end,len(obj.data.shape_keys.key_blocks))
