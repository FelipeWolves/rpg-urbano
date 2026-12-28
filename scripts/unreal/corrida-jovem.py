import unreal as u
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parents[2]
out=root/'build/qa-p2/pve08'
base='/Game/Characters/Lobo/Jovem/'
src=base+'AN_LoboJovem_Run'
seq=u.load_asset(src)
lib=u.AnimationLibrary
import math,json
from exportar_poses import exportar
name='AN_LoboJovem_Run_Ombro'
target=base+name
mesh=u.load_asset(base+'SK_LoboJovem')
assets=u.EditorAssetLibrary
poses=u.AnimPoseExtensions
opt=u.AnimPoseEvaluationOptions()
opt.set_editor_property('optional_skeletal_mesh',mesh)
opt.set_editor_property('should_retarget',False)
def xyz(v):return (v.x,v.y,v.z)
def product(a,b):
    x,y,z,w=a
    i,j,k,l=b
    return (w*i+x*l+y*k-z*j,w*j-x*k+y*l+z*i,w*k+x*j-y*i+z*l,w*l-x*i-y*j-z*k)
def quat(q):return (*xyz(q),q.w)
n=lib.get_num_keys(seq)
assert n==31 and abs(seq.get_play_length()-1.25)<1e-5
joint='upperarm_r'
existing=assets.does_asset_exist(target)
if not existing:
    pos=[];rot=[];scale=[]
    for i in range(n):
        t=i/(n-1)
        sample=poses.get_anim_pose_at_time(seq,t*seq.get_play_length(),opt)
        local=poses.get_bone_pose(sample,joint,u.AnimPoseSpaces.LOCAL)
        parent=poses.get_bone_pose(sample,'clavicle_r',u.AnimPoseSpaces.WORLD)
        x,y,z,w=quat(parent.rotation)
        d=min(t,1-t)*32
        theta=math.radians(6.5)*.25*(1+math.cos(math.pi*d/3)) if d<3 else 0
        d=abs(t-.245)*32
        if d<2.5:
            theta+=math.radians(3)*.25*(1+math.cos(math.pi*d/2.5))
        turn=product(product((-x,-y,-z,w),(0,math.sin(theta),0,math.cos(theta))),(x,y,z,w))
        pos.append(u.Vector(*xyz(local.translation)))
        rot.append(u.Quat(*product(turn,quat(local.rotation))))
        scale.append(u.Vector(*xyz(local.scale3d)))
    clone=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,base.rstrip('/'),seq)
    assert clone and clone!=seq
    controller=clone.controller
    print('OMBRO',controller.set_bone_track_keys.__doc__.splitlines()[0])
    if joint not in [str(k).lower() for k in lib.get_animation_track_names(clone)]:
        controller.add_bone_curve(joint,False)
    assert controller.set_bone_track_keys(joint,pos,rot,scale,False)
    assert assets.save_loaded_asset(clone)
else:
    clone=u.load_asset(target)
assert seq.get_editor_property('skeleton')==clone.get_editor_property('skeleton')
dest=out/'ombro'
dest.mkdir(exist_ok=True)
exportar(dest,'LoboJovem',mesh,base,[name])
d=json.loads((dest/'LoboJovem.json').read_text())
d['clips']['AN_LoboJovem_Run']=d['clips'].pop(name)
for i in range(257):
    sample=poses.get_anim_pose_at_time(clone,i*seq.get_play_length()/256,opt)
    if i==0:frames=[]
    frame=[]
    for bone in d['names']:
        p=poses.get_bone_pose(sample,bone,u.AnimPoseSpaces.WORLD)
        frame.append([xyz(p.translation),quat(p.rotation),xyz(p.scale3d)])
    frames.append(frame)
d['clips']['AN_LoboJovem_Run'][1]=frames
(dest/'LoboJovem.json').write_text(json.dumps(d))
print('OMBRO_OK',existing,n,len(frames))
