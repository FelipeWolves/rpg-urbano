"""Reorganizar em uma cópia isolada. Não modificar o laboratório nem os originais."""
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if root.parent != Path(__file__).resolve().parents[2]/'build/qa-p2/pve08' or not root.name.startswith('integrar-'):
    raise RuntimeError('Exige cópia de trabalho isolada')
api = u.EditorAssetLibrary
src = '/Game/Characters/Elenco/JackkySmart/'
dst = '/Game/Characters/Elenco/JackkyP208/'
clips = ['AN_Jackky_'+k for k in ('Idle','Start','Run','Stop','WalkStart','Walk','WalkStop')]
names = ['SK_JackkySmart_Skeleton','M_JackkySmart','SK_Jackky_Ensaio'] + clips
if '-preparar' in u.SystemLibrary.get_command_line().split():
    objects = [u.load_asset((src if i < 2 else '/Game/Ensaio/')+n) for i,n in enumerate(names)]
    if not all(objects):
        raise RuntimeError('Faltam arquivos')
    for obj, name in zip(objects, names):
        if not api.rename_loaded_asset(obj, dst+name):
            raise RuntimeError('Falha ao mover '+name)
    for obj in objects:
        if not api.save_loaded_asset(obj,False):
            raise RuntimeError('Falha ao gravar '+obj.get_name())
else:
    skeleton, material, mesh, *animations = [u.load_asset(dst+n) for n in names]
    assert mesh.get_editor_property('skeleton') == skeleton
    assert mesh.get_editor_property('materials')[0].material_interface == material
    for morph in mesh.get_all_morph_target_names():
        assert u.AnimationLibrary.get_curve_meta_data_morph_target(skeleton,morph)
    assert len(mesh.get_all_morph_target_names()) >= 6
    for clip in animations:
        assert clip.get_editor_property('skeleton') == skeleton and clip.get_play_length()>0
    registry = u.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    for n in names:
        for dep in registry.get_dependencies(dst+n,u.AssetRegistryDependencyOptions()):
            path=str(dep)
            if path.startswith('/Game/') and not (path.startswith(dst) or path == src+'T_JackkySmart_Cor'):
                raise RuntimeError(n+' -> '+path)
print('P208_OK')
