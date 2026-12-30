"""UE 5.9. Build the Hub's unlit water film from code, without external textures."""
import unreal as ue

path = '/Game/Hub/SceneArt'
name = 'M_HubPoca'
lib = ue.MaterialEditingLibrary
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
if assets.does_asset_exist(path+'/'+name):
    raise RuntimeError('Preserve the existing graph. This script only creates the initial material.')

# World-space breakup keeps the shore anchored as a pool fills. UV falloff
# leaves a clear margin all around the quad, including at maximum distortion.
shore = """
float2 xy = Point.xy - float2(18000.,0.);
float2 q = UV * 2. - 1.;
float2 bend = sin(xy * float2(.097,.142) + xy.yx * float2(.051,-.032));
float2 grain = sin(xy * float2(.38,.32) + xy.yx * float2(.21,-.24));
float2 offset = q + bend.yx * .135 + grain * .033;
float dist = length(offset) + .065 * bend.x * grain.y;
float film = 1. - smoothstep(.48,.745,dist);
float rim = film*(1.-film);
float view = 1. - saturate(Eye.z + dot(grain,Eye.xy)*.028);
float glancing = view*view;
float3 reflected = lerp(float3(.004,.007,.011),float3(.056,.096,.154),glancing);
reflected += float3(.014,.025,.04)*rim + grain.x*grain.y*.002;
return float4(reflected,film*(.31+.20*glancing));
"""
mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name,path,ue.Material,ue.MaterialFactoryNew())
mat.set_editor_property('blend_mode',ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('shading_model',ue.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('used_with_instanced_static_meshes',True)
node = lib.create_material_expression(mat,ue.MaterialExpressionCustom,-540,0)
node.set_editor_property('description','Plaza puddle shoreline')
node.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT4)
node.set_editor_property('code',shore)
sources = {'UV':ue.MaterialExpressionTextureCoordinate,'Point':ue.MaterialExpressionWorldPosition,
           'Eye':ue.MaterialExpressionCameraVectorWS}
inputs = []
for key in sources:
    pin = ue.CustomInput()
    pin.set_editor_property('input_name',key)
    inputs.append(pin)
node.set_editor_property('inputs',inputs)
for i,(key,kind) in enumerate(sources.items()):
    source = lib.create_material_expression(mat,kind,-910,150*i)
    if not lib.connect_material_expressions(source,'',node,key):
        raise RuntimeError(key)
for prop,rgb in [(ue.MaterialProperty.MP_EMISSIVE_COLOR,True),(ue.MaterialProperty.MP_OPACITY,False)]:
    mask = lib.create_material_expression(mat,ue.MaterialExpressionComponentMask,-270,0 if rgb else 240)
    for component in 'rgba':
        mask.set_editor_property(component,rgb if component!='a' else not rgb)
    if not lib.connect_material_expressions(node,'',mask,'') or not lib.connect_material_property(mask,'',prop):
        raise RuntimeError(str(prop))
if not assets.save_loaded_asset(mat,False):
    raise RuntimeError(name)
ue.log('MAT09 saved '+name)
