"""Unreal Editor. Verifica materiais e exporta a geometria de origem, pesos e poses."""
import json
import unreal as u
from pathlib import Path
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
for tag,anims in [('GibV02',['GibV02/AN_GibV02_Run']),('JackkySmart',['Movimentos/AN_Jackky_Agree','Movimentos/AN_Jackky_Bow']),('LoboJovem',['Lobo/Jovem/AN_LoboJovem_Run'])]:
    base='/Game/Characters/Elenco/'
    if tag=='LoboJovem':
        base='/Game/Characters/'
        m=u.load_asset(base+'Lobo/Jovem/SK_LoboJovem')
    else:
        m=u.load_asset(base+tag+'/SK_'+tag)
    sw=u.SkinWeightModifier()
    sw.set_skeletal_mesh(m)
    names=list(map(str,sw.get_all_bone_names()))
    dyn=u.DynamicMesh()

    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(m,dyn,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())

    def vec(v):return [v.x,v.y,v.z]
    def pose(t):return [vec(t.translation),vec(t.rotation)+[t.rotation.w],vec(t.scale3d)]
    p=u.AnimPoseExtensions
    clips={}
    for a in anims:
        seq=u.load_asset(base+a)
        opt=u.AnimPoseEvaluationOptions()
        opt.set_editor_property('optional_skeletal_mesh',m)
        opt.set_editor_property('should_retarget',False)
        frames=[]
        count=max(33,u.AnimationLibrary.get_num_keys(seq))
        for i in range(count):
            sample=p.get_anim_pose_at_time(seq,seq.get_play_length()*i/(count-1),opt)
            if i==0:ref=[pose(p.get_ref_bone_pose(sample,b,u.AnimPoseSpaces.WORLD)) for b in names]
            frames.append([pose(p.get_bone_pose(sample,b,u.AnimPoseSpaces.WORLD)) for b in names])
        clips[a.split('/')[-1]]=[seq.get_play_length(),frames]

    verts=[vec(dyn.get_vertex_position(i)[0]) for i in range(dyn.get_vertex_count())]
    tris=[vec(dyn.get_triangle_indices(i)[0]) for i in range(dyn.get_triangle_count())]
    weights=[{str(n):w for n,w in sw.get_vertex_weights(i).items()} for i in range(sw.get_num_vertices())]
    (out/(tag+'.json')).write_text(json.dumps(dict(bounds=[vec(m.get_bounds().origin),vec(m.get_bounds().box_extent)],names=names,ref=ref,clips=clips,verts=verts,tris=tris,weights=weights)))
    print('QA',tag,'OK')
print('QA concluido')
