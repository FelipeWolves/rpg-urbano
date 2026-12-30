import unreal as u
from pathlib import Path
import csv, hashlib
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parents[2]
terminal = '-LoboTerminalHD' in u.SystemLibrary.get_command_line()
prefix = 'Ter' if terminal else 'Bib'
src = root / 'entregas/07-cenarios3d-personagens-animacoes/recebidos/Edificios' / prefix.upper()
dst = f'/Game/Hub/{prefix}HD'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
with (root/f'docs/regulatorio/{prefix.lower()}-hd.csv').open(encoding='utf-8-sig') as f:
    files = [row for row in csv.DictReader(f)]
for row in files:
    path = src/row['Nome']
    if hashlib.sha256(path.read_bytes()).hexdigest().upper()!=row['SHA256']:
        raise ValueError(path)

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
data.import_uniform_scale=17500.0 if terminal else 1650.0
data.remove_degenerates=False
data.auto_generate_collision=False
data.set_editor_property('generate_lightmap_u_vs',False)
data.build_nanite=False
mesh=load(next(src/row['Nome'] for row in files if row['Nome'].endswith('.fbx')),f'SM_{prefix}HD_Full',u.StaticMesh,opt)
u.log(prefix.upper()+'_HD bounds='+str(mesh.get_bounding_box())+' name='+mesh.get_path_name())
if mesh.get_name()!=f'SM_{prefix}HD_Full': raise ValueError(mesh.get_path_name())
box=mesh.get_bounding_box()
size=box.max-box.min
expected = (17500,7766.32,4305.05) if terminal else (1650,965.4,745.7)
if any(abs(a-b)>2 for a,b in zip((size.x,size.y,size.z),expected)):
    raise ValueError(size)
if not lib.save_loaded_asset(mesh,only_if_is_dirty=False): raise ValueError('mesh')
mat=u.load_asset(dst+f'/M_{prefix}HD') if lib.does_asset_exist(dst+f'/M_{prefix}HD') else tools.create_asset(f'M_{prefix}HD',dst,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
for i,(key,pin) in enumerate([('basecolor','BASE_COLOR'),('normal','NORMAL'),('roughness','ROUGHNESS'),('metallic','METALLIC')]):
    tex=load(next(src/row['Nome'] for row in files if row['Nome'].endswith('_'+key+'.jpg')),f'T_{prefix}_'+key,u.Texture2D)
    linear=i>=2
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if linear else u.TextureCompressionSettings.TC_NORMALMAP if i==1 else u.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property('srgb',i==0)
    lib.save_loaded_asset(tex,only_if_is_dirty=False)
    node=edit.create_material_expression(mat,u.MaterialExpressionTextureSample,-450,i*300)
    node.set_editor_property('texture',tex)
    node.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS if linear else u.MaterialSamplerType.SAMPLERTYPE_NORMAL if i else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if not edit.connect_material_property(node,'R' if linear else 'RGB',getattr(u.MaterialProperty,'MP_'+pin)): raise ValueError(pin)
edit.recompile_material(mat)
mesh.set_material(0,mat)
for asset in (mat,mesh):
    if not lib.save_loaded_asset(asset,only_if_is_dirty=False): raise ValueError(asset.get_name())
u.log(prefix.upper()+'_HD_READY')
