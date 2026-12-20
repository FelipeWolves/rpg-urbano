"""Renderiza malhas do Atlas em cena transitória. Não salva o mapa."""
from pathlib import Path
import unreal as u

out = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).parents[2] / 'build/qa-p1/capturas'
out.mkdir(parents=True, exist_ok=True)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
v = u.Vector
for index, (folder, name) in enumerate([
    ('Elenco/GibV02', 'GibV02'), ('Elenco/JackkySmart', 'JackkySmart'),
    ('Elenco/IgorMestico', 'IgorMestico'), ('Lobo/Jovem', 'LoboJovem')
]):
    model = 'IgorLivre' if name == 'IgorMestico' else name
    mesh = u.load_asset('/Game/Characters/' + folder + '/SK_' + model)
    origin = v(56000, index * 3000, 1200)
    actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(), transient=True)
    visual = actor.get_component_by_class(u.SkeletalMeshComponent)
    visual.set_skeletal_mesh_asset(mesh)
    visual.set_forced_lod(1)
    bounds = mesh.get_bounds()
    center = origin + bounds.origin
    eye = center + v(0, max(100, bounds.box_extent.z * 3.55), bounds.box_extent.z * .04)
    camera = actors.spawn_actor_from_class(u.SceneCapture2D, eye, u.MathLibrary.find_look_at_rotation(eye, center), transient=True)
    cc = camera.get_component_by_class(u.SceneCaptureComponent2D)
    cc.set_editor_property('capture_every_frame', False)
    cc.set_editor_property('capture_on_movement', False)
    cc.set_editor_property('fov_angle', 38.)
    cc.set_editor_property('primitive_render_mode', u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
    cc.show_only_actor_components(actor)
    for offset in (v(170,240,170),v(-165,150,65),v(-30,-230,180)):
        light = actors.spawn_actor_from_class(u.PointLight,center+offset,u.Rotator(),transient=True)
        component = light.get_component_by_class(u.PointLightComponent)
        component.set_editor_property('intensity', 85.)
        component.set_editor_property('attenuation_radius', 800.)
    u.SystemLibrary.execute_console_command(world, 'Editor.AsyncAssetCompilationFinishAll')
    for suffix, mode in [('cor',u.SceneCaptureSource.SCS_BASE_COLOR),('luz',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)]:
        target = u.RenderingLibrary.create_render_target2d(world,512,512,u.TextureRenderTargetFormat.RTF_RGBA8)
        cc.set_editor_property('texture_target',target)
        cc.set_editor_property('capture_source',mode)
        cc.capture_scene()
        filename = name+'-'+suffix+'.png'
        u.RenderingLibrary.export_render_target(world,target,str(out),filename)
        if not (out/filename).is_file():
            raise RuntimeError(filename)
        print('QA captura', filename)

print('QA concluido')
