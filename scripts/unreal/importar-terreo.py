"""Isolated editor study. Never cooked. Only imports the reviewed ground-floor set."""
import unreal as u
from pathlib import Path
import json, csv, hashlib
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parents[2]
base=root/'build/qa-p2/ter/terreo'
specs=json.loads((base/'medidas.json').read_text())
original=root/'entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios/TER_PARTES'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
with (root/'docs/regulatorio/ter-partes.csv').open(encoding='utf-8-sig') as f:
    for row in csv.DictReader(f):
        p=original/row['Modulo']/row['Copia']
        if hashlib.sha256(p.read_bytes()).hexdigest()!=row['SHA256'].lower(): raise ValueError(p)

def load(file, name, cls, options=None):
    if lib.does_asset_exist(dst+'/'+name):
        return u.load_asset(dst+'/'+name)
    t=u.AssetImportTask()
    t.filename=str(file)
    t.destination_path=dst
    t.destination_name=name
    t.automated=True
    t.save=False
    if options: t.options=options
    tools.import_asset_tasks([t])
    return next(o for o in t.get_objects() if isinstance(o,cls))

opt=u.FbxImportUI()
opt.automated_import_should_detect_type=False
opt.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
opt.import_mesh=True
opt.import_as_skeletal=False
opt.import_materials=False
opt.import_textures=False
data=opt.static_mesh_import_data
data.combine_meshes=True
data.import_uniform_scale=1.0
data.remove_degenerates=False
data.auto_generate_collision=False
data.set_editor_property('generate_lightmap_u_vs',False)
data.build_nanite=False

for prefix in ('fachada','atrio','onibus'):
    src=original/prefix
    path=base/(prefix+'.fbx')
    version=hashlib.sha256(path.read_bytes()).hexdigest()
    dst='/Game/Hub/TerHD/Mod01/'+prefix
    name='SM_'+prefix
    if lib.does_asset_exist(dst+'/'+name) and lib.get_metadata_tag(u.load_asset(dst+'/'+name),'LoboSource')!=version:
        raise ValueError('Revisar fonte alterada antes de reimportar '+prefix)
    mesh=load(path,name,u.StaticMesh,opt)
    if mesh.get_name()!=name: raise ValueError(mesh.get_path_name())
    box=mesh.get_bounding_box()
    dims=box.max-box.min
    spec=specs[prefix]
    u.log('LOBO_MOD '+prefix+' '+str(box)+' size='+str(dims))
    if any(abs(x-100*(h-l))>2 for x,h,l in zip((dims.x,dims.y,dims.z),spec['hi'],spec['lo'])): raise ValueError(dims)
    lib.set_metadata_tag(mesh,'LoboSource',version)
    mat=u.load_asset(dst+f'/M_{prefix}HD') if lib.does_asset_exist(dst+f'/M_{prefix}HD') else tools.create_asset(f'M_{prefix}HD',dst,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    for i,(key,pin) in enumerate([('basecolor','BASE_COLOR'),('normal','NORMAL'),('roughness','ROUGHNESS'),('metallic','METALLIC')]):
        tex=load(src/(key+'.jpg'),f'T_{prefix}_'+key,u.Texture2D)
        linear=i>=2
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if linear else u.TextureCompressionSettings.TC_NORMALMAP if i==1 else u.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property('srgb',i==0)
        lib.save_loaded_asset(tex,only_if_is_dirty=False)
        node=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-450,i*300)
        node.set_editor_property('texture',tex)
        node.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS if linear else u.MaterialSamplerType.SAMPLERTYPE_NORMAL if i else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if not edit.connect_material_property(node,'R' if linear else 'RGB',getattr(u.MaterialProperty,'MP_'+pin)): raise ValueError(pin)
    mat.set_editor_property('two_sided',True)
    edit.recompile_material(mat)
    mesh.set_material(0,mat)
    for asset in (mat,mesh):
        if not lib.save_loaded_asset(asset,only_if_is_dirty=False): raise ValueError(asset.get_name())
u.log('MOD_HD_READY')
