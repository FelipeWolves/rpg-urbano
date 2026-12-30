"""UE 5.9 commandlet. Refine the existing plaza graphs without replacing their texture inputs."""
import unreal as ue

lib = ue.MaterialEditingLibrary
root = '/Game/Hub/SceneArt/'

# The sky is an angular approximation. Lamp positions are local to the plaza in cm.
film = """
float3 v = normalize(ViewDir);
float2 p = Position.xy - float2(18000., 0.);
float2 grain = StoneNormal.xy;
float grazing = 1. - saturate(v.z + dot(grain, v.xy)*.19);
float sheen = grazing*grazing;
float3 light = Sky * (.06 + .73*sheen*sheen);
if (Lamps > .001 && Wet > .01) {
    float2 lamp = Position.z < -100. ? float2(-420.,886.) :
        (p.y > 0. ? float2(386.,562.) :
         (p.x < -200. ? float2(-710.,-555.) : float2(305.,-1020.)));
    float2 delta = p - lamp;
    float dist = max(length(delta),1.);
    float2 dir = delta / dist;
    float crossView = dot(float2(-dir.y,dir.x),v.xy) + grain.x*.16;
    float vertical = v.z - 200.*rsqrt(dist*dist+40000.) + grain.y*.12;
    float lobe = rcp(1.+crossView*crossView*490.+vertical*vertical*9.);
    float reach = saturate(dot(v.xy,dir)) * (1.-smoothstep(160.,740.,dist));
    light += float3(.63,.32,.105)*Lamps*reach*lobe*lobe;
}
return light*Wet*smoothstep(.52,.96,SurfaceNormal.z);
"""
wear = """
float tint = lerp(.86,1.16,Variation);
float mineral = dot(DryColor.rgb,float3(.30,.52,.18));
float polish = smoothstep(.12,.47,mineral);
float3 chalk = float3(1.07,1.04,.97);
float3 color = DryColor.rgb*tint*lerp(float3(.88,.94,1.01),chalk,polish);
color += polish*float3(.04,.035,.024)*(.45+.55*Variation);
return saturate(color*lerp(float3(1.13,1.15,1.19),float3(.43,.56,.69),Wet));
"""
basin = """
float2 p = (WorldPoint.xy-ObjectPoint.xy)*.01;
float blueGreen = min(FountainColor.g,FountainColor.b)-FountainColor.r;
float water = smoothstep(.008,.063,blueGreen)*smoothstep(.025,.13,FountainColor.g);
water *= smoothstep(.16,.69,SurfaceNormal.z)*(1.-smoothstep(55.,75.,WorldPoint.z-ObjectPoint.z));
float phase = length(p)*20.-MotionSeconds*4.;
float wave = sin(dot(p,float2(10.,-13.))+MotionSeconds*2.5);
float ripple = sin(phase+.55*wave);
float rain = Wet*sin(dot(p,float2(37.,21.))-MotionSeconds*7.);
float3 n = normalize(SurfaceNormal + float3(.105*ripple+.034*rain,.085*wave-.05*rain,0.));
float edge = 1.-saturate(dot(normalize(ViewDir),n));
float3 r = reflect(-normalize(ViewDir),n);
float band = smoothstep(.15,.83,.5+.5*r.z+.22*wave);
float glint = pow(saturate(.50+.36*ripple+.17*wave+.08*rain),7.);
float3 skyLight = Sky*(.22+1.6*edge*edge)*band;
float3 crest = float3(.155,.52,.64)*(.04+glint*.82);
return (skyLight+crest)*water;
"""


def update(name, stone):
    mat = ue.load_asset(root+name)
    if not mat:
        raise RuntimeError(name)
    nodes = [x for x in ue.ObjectIterator(ue.MaterialExpression) if x.get_outer()==mat]

    def find(kind, suffix=0):
        return next(x for x in nodes if x.get_name()==f'MaterialExpression{kind}_{suffix}')

    def ensure(kind, x, y, param=None):
        cls = getattr(ue,'MaterialExpression'+kind)
        for node in nodes:
            if isinstance(node,cls) and (not param or str(node.get_editor_property('parameter_name'))==param):
                return node
        node = lib.create_material_expression(mat,cls,x,y)
        if param:
            node.set_editor_property('parameter_name',param)
        return node

    def extend(node, code, label, sources):
        inputs = list(node.get_editor_property('inputs'))
        names = [str(i.get_editor_property('input_name')) for i in inputs]
        for key in sources:
            if key not in names:
                slot = ue.CustomInput()
                slot.set_editor_property('input_name',key)
                inputs.append(slot)
        node.set_editor_property('inputs',inputs)
        node.set_editor_property('code',code)
        node.set_editor_property('description',label)
        for key,(src,out) in sources.items():
            if not lib.connect_material_expressions(src,out,node,key):
                raise RuntimeError(f'{name} {key}')

    sky = ensure('VectorParameter',-1300,720,'PlazaSky')
    sky.set_editor_property('default_value',ue.LinearColor(.16,.245,.34,0.))
    view = ensure('CameraVectorWS',-1300,910)
    common = {'Sky':(sky,''),'ViewDir':(view,'')}
    if stone:
        wet = find('Custom')
        base = find('Custom',1)
        if 'wetRim' not in wet.get_editor_property('code') or 'Variation' not in base.get_editor_property('code'):
            raise RuntimeError('Unexpected stone graph')
        # Keep the drain, basin rim and shelter mask from the base material.
        wet.set_editor_property('code',wet.get_editor_property('code').replace(
            'Amount * (0.53 + 0.4 * max(wetRun, wetRim))',
            '(Amount * 1.26) * (0.62 + 0.35 * max(wetRun, wetRim))'))
        base.set_editor_property('code',wear)
        find('Constant').set_editor_property('r',.81)
        find('Constant',1).set_editor_property('r',.19)
        label = 'Plaza wet stone reflections'
        glow = next((x for x in nodes if isinstance(x,ue.MaterialExpressionCustom)
                     and x.get_editor_property('description')==label),None)
        if not glow:
            glow = lib.create_material_expression(mat,ue.MaterialExpressionCustom,-540,740)
            glow.set_editor_property('inputs',[])
        extend(glow,film,label,dict(common,Lamps=(sky,'A'),Wet=(wet,''),
            Position=(find('WorldPosition'),''),StoneNormal=(find('TextureSample',1),'RGB'),
            SurfaceNormal=(ensure('PixelNormalWS',-1300,1080),'')))
        if not lib.connect_material_property(glow,'',ue.MaterialProperty.MP_EMISSIVE_COLOR):
            raise RuntimeError('Missing stone emission')
    else:
        glow = find('Custom')
        if 'blueGreen' not in glow.get_editor_property('code'):
            raise RuntimeError('Unexpected fountain graph')
        extend(glow,basin,'Rippled sky on basin only',dict(common,
            Wet=(ensure('ScalarParameter',-1300,1120,'Umidade'),'')))
    # Rendering and compilation are checked independently by Comparar-Hub.ps1.
    return mat


materials = [update('M_HubPedraPraca',True),update('M_HubFountain_Water',False)]
for material in materials:
    if not ue.get_editor_subsystem(ue.EditorAssetSubsystem).save_loaded_asset(material,False):
        raise RuntimeError(material.get_name())
    ue.log('MAT09 saved '+material.get_name())
