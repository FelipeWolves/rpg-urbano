"""P2-08M. Captura em cópia de ensaio, sem salvar mapa."""
import json
from pathlib import Path
import unreal as u

lab=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if lab.parent!=Path(__file__).resolve().parents[2]/'build/qa-p2/pve08' or not lab.name.startswith('lab-'):
    raise RuntimeError('Use o laboratório isolado')
report=json.loads((lab/'retorno.json').read_bytes())
if report['failed'] or report['sha256']!=(lab/'origem.sha256').read_text():
    raise ValueError('Rever a conferência L')
complete = '-LoboMarchaCompleta' in u.SystemLibrary.get_command_line().split()
out=lab/('marcha-completa' if complete else 'marcha')
out.mkdir(exist_ok=True)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
v=u.Vector
origin=v(56000,0,1200)
mesh=u.load_asset('/Game/Ensaio/SK_Jackky_Ensaio')
actor=actors.spawn_actor_from_class(u.SkeletalMeshActor,origin,u.Rotator(),transient=True)
visual=actor.get_component_by_class(u.SkeletalMeshComponent)
visual.set_skeletal_mesh_asset(mesh)
visual.set_forced_lod(1)
visual.set_update_animation_in_editor(True)
mat=u.load_asset('/Game/Characters/Elenco/JackkySmart/M_JackkySmart')
if not mat.get_editor_property('used_with_morph_targets'):
    mat.set_editor_property('used_with_morph_targets',True)
    u.MaterialEditingLibrary.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError('Material da cópia')
visual.set_material(0,mat)
bounds=mesh.get_bounds()
center=origin+bounds.origin
for offset in (v(170,240,170),v(-165,150,65),v(-30,-230,180)):
    light=actors.spawn_actor_from_class(u.PointLight,center+offset,u.Rotator(),transient=True)
    component=light.get_component_by_class(u.PointLightComponent)
    component.set_editor_property('intensity',85.)
    component.set_editor_property('attenuation_radius',800.)
target=u.RenderingLibrary.create_render_target2d(world,640,640,u.TextureRenderTargetFormat.RTF_RGBA8)
cams=[]
for delta in [v(0,1,.04),v(1,.15,.04),v(-1,.15,.04)]:
    eye=center+delta*(bounds.box_extent.z*3.9)
    cam=actors.spawn_actor_from_class(u.SceneCapture2D,eye,u.MathLibrary.find_look_at_rotation(eye,center),transient=True)
    cc=cam.get_component_by_class(u.SceneCaptureComponent2D)
    for key,val in dict(capture_every_frame=False,capture_on_movement=False,fov_angle=38.,
        primitive_render_mode=u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST,
        texture_target=target,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR).items():
        cc.set_editor_property(key,val)
    cc.show_only_actor_components(actor)
    cams.append(cc)
u.SystemLibrary.execute_console_command(world,'Editor.AsyncAssetCompilationFinishAll')
for label,c in report['clips'].items():
    seq=u.load_asset('/Game/Ensaio/AN_Jackky_'+label)
    poses=set()
    count = c['poses'] if complete else (1 if label=='Idle' else 9)
    for i in range(count):
        visual.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
        visual.override_animation_data(seq,False,False,seq.get_play_length()*i/max(1,count-1),1.)
        poses.add(tuple(round(a,1) for bone in ['hand_l','hand_r','foot_l','foot_r']
                        for a in (visual.get_socket_location(bone)-origin).to_tuple()))
        visual.set_editor_property("cast_shadow",False)
        for view,cc in enumerate(cams):
            cc.capture_scene()
            name=f'{label}-{i}-{view}.png'
            u.RenderingLibrary.export_render_target(world,target,str(out),name)
    if label=='Idle':
        front=cams[0]
        for key,mode in [('cor',u.SceneCaptureSource.SCS_BASE_COLOR),('normal',u.SceneCaptureSource.SCS_NORMAL)]:
            front.set_editor_property('capture_source',mode)
            front.capture_scene()
            u.RenderingLibrary.export_render_target(world,target,str(out),'manga-'+key+'.png')
        front.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    if label!='Idle' and len(poses)<3:
        raise RuntimeError('Pose travada '+label)
print('MARCHA_OK')
