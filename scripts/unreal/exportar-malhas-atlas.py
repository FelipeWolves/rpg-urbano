"""Unreal Editor. Verifica materiais e exporta a geometria de origem, pesos e poses."""
import sys
sys.dont_write_bytecode=True
import unreal as u
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from exportar_poses import exportar
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).parents[2]/'build/qa-p1'
out.mkdir(parents=True,exist_ok=True)
for folder,name,tex in [('Elenco/GibV02','GibV02','GibV02_Mobile_Cor'),('Elenco/JackkySmart','JackkySmart','JackkySmart_Cor'),('Elenco/IgorMestico','IgorLivre','IgorMestico_Cor'),('Lobo/Jovem','LoboJovem','LoboJovem_Cor')]:
    path='/Game/Characters/'+folder+'/'
    mesh=u.load_asset(path+'SK_'+name)
    color=u.load_asset(path+'T_'+tex)
    mat=mesh.get_editor_property('materials')[0].get_editor_property('material_interface')
    settings=u.SkeletalMeshEditorSubsystem.get_lod_build_settings(mesh,0)
    registry=u.AssetRegistryHelpers.get_asset_registry()
    deps=registry.get_dependencies(mat.get_path_name().split('.')[0],u.AssetRegistryDependencyOptions(include_hard_package_references=True))
    if (color.get_path_name().split('.')[0] not in list(map(str,deps)) or not color.get_editor_property('never_stream')
                    or color.get_editor_property('mip_gen_settings') != u.TextureMipGenSettings.TMGS_NO_MIPMAPS
                    or not settings.get_editor_property('use_full_precision_u_vs') or color.blueprint_get_size_x()<2048):
        raise RuntimeError('Textura ou UV divergente '+name)
    print('QA textura',name,color.blueprint_get_size_x())
for tag,anims in [('GibV02',['GibV02/AN_GibV02_Run']),('JackkySmart',['Movimentos/AN_Jackky_Agree','Movimentos/AN_Jackky_Bow']),('LoboJovem',['Lobo/Jovem/AN_LoboJovem_Run','Lobo/Jovem/AN_LoboJovem_Run_Ombro'])]:
    base='/Game/Characters/Elenco/'
    if tag=='LoboJovem':
        base='/Game/Characters/'
        m=u.load_asset(base+'Lobo/Jovem/SK_LoboJovem')
    else:
        m=u.load_asset(base+tag+'/SK_'+tag)
    exportar(out,tag,m,base,anims)
print('QA concluido')
