"""P2-08L. Somente no projeto de laboratório criado em build/qa-p2/pve08."""
from pathlib import Path
import json
import hashlib
import unreal as u

lab=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
base=lab.parent
if not (lab/"JackkyLab.uproject").is_file() or base!=(Path(__file__).resolve().parents[2]/"build/qa-p2/pve08") or not lab.name.startswith("lab-"):
    raise RuntimeError("Use o laboratório isolado do Jackky")
packet=json.loads((base/"jackky-clipes/clipes.json").read_text(encoding="utf8"))
raw=(base/"jackky-passos/JackkySmart.json").read_bytes()
if hashlib.sha256(raw).hexdigest()!=packet["mesh_sha256"]:
    raise ValueError("Regerar clipes para a prévia atual")
mesh_data=json.loads(raw)
names=mesh_data["names"]
if names!=packet["names"] or set(packet["clips"])!={"Idle","Start","Run","Stop","WalkStart","Walk","WalkStop"}:
    raise ValueError("Mapeamento incompatível")
folder="/Game/Characters/Elenco/"
model=folder+"JackkySmart/SK_JackkySmart"
source=folder+"Movimentos/AN_Jackky_Agree"
target="/Game/Ensaio"
asset=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.AnimationLibrary
checkpoints=lab/"origem.sha256"
digest=hashlib.sha256((base/"jackky-clipes/clipes.json").read_bytes()).hexdigest()
morphs=["BarraBase"]+["Barra%02d"%i for i in range(len(packet["morphs"]))]
def save(obj):
    if not asset.save_loaded_asset(obj,False):
        raise RuntimeError("Falha ao gravar "+str(obj))

def seq_name(label):
    return "AN_Jackky_"+label

def create(label,c):
    seq=tools.duplicate_asset(seq_name(label),target,u.load_asset(source))
    ctrl=seq.controller
    frames=c["samples"]
    # Manter a taxa nativa do modelo para não arredondar quadros no reamostrador.
    rate=seq.get_editor_property("platform_target_frame_rate").get_editor_property("default")
    dt=rate.denominator/rate.numerator
    seq.set_editor_property("rate_scale",dt*(len(frames)-1)/c["seconds"])
    ctrl.open_bracket(u.Text("Jackky "+label),False)
    try:
        ctrl.remove_all_bone_tracks(False)
        ctrl.remove_all_curves_of_type(u.RawCurveTrackTypes.RCT_FLOAT,False)
        ctrl.set_number_of_frames(u.FrameNumber(len(frames)-1),False)
        for i,bone in enumerate(names):
            row=[f["local"][i] for f in frames]
            ctrl.add_bone_curve(bone,False)
            if not ctrl.set_bone_track_keys(bone,[u.Vector(*p) for p,q,s in row],
                    [u.Quat(*q) for p,q,s in row],[u.Vector(*s) for p,q,s in row],False):
                raise ValueError("Falha na trilha "+bone)

    finally:
        ctrl.close_bracket(False)
    for j,name in enumerate(morphs):
        lib.add_curve(seq,name,u.RawCurveTrackTypes.RCT_FLOAT,False)
        lib.add_float_curve_keys(seq,name,[i*dt for i in range(len(frames))],
                                 [([1.]+f["cloth"])[j] for f in frames])
    seq.set_preview_skeletal_mesh(m)
    save(seq)


def check(ok,msg):
    if not ok:
        raise ValueError(msg)

def vec(v):
    return [v.x,v.y,v.z]

def weights(m):
    sw=u.SkinWeightModifier()
    sw.set_skeletal_mesh(m)
    check(list(map(str,sw.get_all_bone_names()))==names,"Ordem de ossos")
    check(sw.get_num_vertices()==len(mesh_data["weights"]),"Contagem de pesos")
    return sw

def row_at(sw,i):
    return {str(k):v for k,v in sw.get_vertex_weights(i).items()}

def diff(a,b):
    return max(abs(a.get(k,0)-b.get(k,0)) for k in a.keys()|b.keys())

def fabric():
    # O tecido escuro e o acabamento dourado compartilham o material Smart.
    # Atenuar o reflexo só nos tons escuros, sem outra leitura de textura.
    mat=u.load_asset(folder+"JackkySmart/M_JackkySmart")
    libmat=u.MaterialEditingLibrary
    props=u.MaterialProperty
    color=libmat.get_material_property_input_node(mat,props.MP_BASE_COLOR)
    rough=libmat.get_material_property_input_node(mat,props.MP_ROUGHNESS)
    check(isinstance(color,u.MaterialExpressionTextureSample) and isinstance(rough,u.MaterialExpressionConstant),
          "Rever material Smart")
    check(not libmat.get_material_property_input_node(mat,props.MP_SPECULAR),"Rever especular")
    def node(cls,x,y):
        return libmat.create_material_expression(mat,cls,x,y)
    def link(a,output,b,pin):
        check(libmat.connect_material_expressions(a,output,b,pin),"Conexão do tecido "+pin)
    mask=node(u.MaterialExpressionSmoothStep,-610,380)
    mask.set_editor_property("const_min",.026)
    mask.set_editor_property("const_max",.115)
    link(color,"R",mask,"Value")
    for prop,y,a,b in [(props.MP_SPECULAR,290,.065,.5),(props.MP_ROUGHNESS,520,.94,None)]:
        lerp=node(u.MaterialExpressionLinearInterpolate,-265,y)
        lerp.set_editor_property("const_a",a)
        if b is None:
            link(rough,"",lerp,"B")
        else:
            lerp.set_editor_property("const_b",b)
        link(mask,"",lerp,"Alpha")
        check(libmat.connect_material_property(lerp,"",prop),"Propriedade do tecido")
    mat.set_editor_property("used_with_morph_targets",True)
    libmat.recompile_material(mat)
    save(mat)

def prepare(m):
    original=json.loads((base.parent.parent/"qa-p1/JackkySmart.json").read_bytes())
    sw=weights(m)
    check(original["tris"]==mesh_data["tris"],"Triangulação de origem")
    for i,row in enumerate(mesh_data["weights"]):
        old=row_at(sw,i)
        check(diff(old,original["weights"][i])<1e-5,"Pesos de origem")
        if diff(old,row)>1e-6:
            check(sw.set_vertex_weights(i,row,True),"Pesos "+str(i))
    check(sw.commit_weights_to_skeletal_mesh(),"Gravação dos pesos")
    editor=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    settings=editor.get_lod_build_settings(m,0)
    settings.set_editor_property("morph_threshold_position",.00001)
    editor.set_lod_build_settings(m,0,settings)
    dyn=u.DynamicMesh()
    api=u.GeometryScript_AssetUtils
    api.copy_mesh_from_skeletal_mesh(m,dyn,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
    src=original["verts"]
    check(dyn.get_vertex_count()==len(src) and dyn.get_triangle_count()==len(original["tris"]),"Topologia")
    for i,t in enumerate(original["tris"]):
        check(vec(dyn.get_triangle_indices(i)[0])==t,"Triângulo "+str(i))
    for i,v in enumerate(src):
        check(vec(dyn.get_vertex_position(i)[0])==v,"Ordem dos vértices "+str(i))
    n=len(mesh_data["weights"])
    from collections import Counter
    counts=Counter(map(tuple,src[:n]))
    cloth={v:j for j,v in enumerate(packet["vertices"])}
    changed={}
    for i,v in enumerate(src[:n]):
        if v!=mesh_data["verts"][i] or i in cloth:
            check(counts[tuple(v)]==1,"Costura ambígua "+str(i))
            changed[tuple(v)]=i
    # Os vértices adicionais do DynamicMesh duplicam costuras.
    edits=[(i,changed[tuple(v)]) for i,v in enumerate(src) if tuple(v) in changed]
    options=u.GeometryScriptCopyMorphTargetToAssetOptions()
    options.set_editor_property("copy_normals",False)
    skeleton=m.get_editor_property("skeleton")
    for k,name in enumerate(morphs):
        for index,i in edits:
            p=mesh_data["verts"][i] if k==0 else src[i]
            if i in cloth:
                delta=(packet["base_offset"] if k==0 else packet["morphs"][k-1])[cloth[i]]
                p=[a+b for a,b in zip(p,delta)]
            check(dyn.set_vertex_position(index,u.Vector(*p),True)[1],"Alteração do tecido")
        _,result=api.copy_morph_target_to_skeletal_mesh(dyn,m,name,options,u.GeometryScriptMeshWriteLOD())
        print("LAB forma",name,result)
        check(result==u.GeometryScriptOutcomePins.SUCCESS,"Forma "+name)
        lib.add_curve_meta_data(skeleton,name,False)
        lib.set_curve_meta_data_morph_target(skeleton,name,True)
    save(m)
    save(skeleton)


def verify(m):
    import math
    materials=m.get_editor_property("materials")
    mat=u.load_asset(folder+"JackkySmart/M_JackkySmart")
    tex=u.load_asset(folder+"JackkySmart/T_JackkySmart_Cor")
    check(mat and tex and any(slot.material_interface==mat for slot in materials),"Material da cópia")
    # NullRHI não compila o material. Conferir a dependência gravada no pacote.
    deps=asset.find_package_referencers_for_asset(tex.get_path_name(),True)
    check(mat.get_path_name().split(".")[0] in map(str,deps),"Referência à textura "+str(deps))
    sw=weights(m)
    errors={"weight":max(diff(row_at(sw,i),r) for i,r in enumerate(mesh_data["weights"]))}
    forms=m.get_all_morph_target_names()
    skeleton=m.get_editor_property("skeleton")
    check(set(morphs)<=set(forms),"Formas ausentes "+str(forms))
    check(all(lib.get_curve_meta_data_morph_target(skeleton,k) for k in morphs),"Vínculo do tecido")
    def peak(key,value):
        check(math.isfinite(value),key)
        errors[key]=max(errors.get(key,0.),value)
    def compare(t,ref,pre):
        p,q,s=ref
        peak(pre+"_cm",math.dist(vec(t.translation),p))
        peak(pre+"_scale",math.dist(vec(t.scale3d),s))
        r=vec(t.rotation)+[t.rotation.w]
        cosine=abs(sum(x*y for x,y in zip(q,r)))/(math.hypot(*q)*math.hypot(*r))
        peak(pre+"_deg",math.degrees(2*math.acos(min(1.,cosine))))
    opt=u.AnimPoseEvaluationOptions()
    opt.set_editor_property("optional_skeletal_mesh",m)
    opt.set_editor_property("should_retarget",False)
    opt.set_editor_property("evaluate_curves",True)
    api=u.AnimPoseExtensions
    result={}
    for label,c in packet["clips"].items():
        seq=u.load_asset(target+"/"+seq_name(label))
        check(seq.get_editor_property("skeleton")==skeleton,"Esqueleto "+label)
        samples=c["samples"]
        n=len(samples)
        length=seq.get_play_length()
        check(lib.get_num_keys(seq)==n and abs(length/seq.get_editor_property("rate_scale")-c["seconds"])<1e-6,"Duração "+label)
        for i in range(2*n-1):
            frame=api.get_anim_pose_at_time(seq,length*i/(2*n-2),opt)
            a,b=samples[i//2],samples[(i+1)//2]
            for key,x,y in zip(morphs,[1.]+a["cloth"],[1.]+b["cloth"]):
                peak("curve" if i%2==0 else "half_curve",abs(api.get_curve_weight(frame,key)-(x+y)*.5))
            if i%2==0:
                refs=mesh_data["clips"][label][1][i//2]
                for bone,ref in zip(names,refs,strict=True):
                    compare(api.get_bone_pose(frame,bone,u.AnimPoseSpaces.WORLD),ref,"pose")
            else:
                for bone,left,right in zip(names,a["local"],b["local"],strict=True):
                    middle=[[(x+y)*.5 for x,y in zip(l,r)] for l,r in zip(left,right)]
                    compare(api.get_bone_pose(frame,bone,u.AnimPoseSpaces.LOCAL),middle,"half")
        result[label]=dict(seconds=c["seconds"],raw_seconds=length,rate_scale=seq.get_editor_property("rate_scale"),poses=n,midpoints=n-1)
    print("LAB medidas",errors)
    limits={"weight":.00005,"curve":.0001,"half_curve":.0001,
            "pose_cm":.01,"pose_scale":.02,"pose_deg":.01,
            "half_cm":.001,"half_scale":.001,"half_deg":.01}
    failed=[k for k,limit in limits.items() if errors[k]>limit]
    report=dict(scope=packet["scope"],sha256=digest,clips=result,errors=errors,
                limits=limits,failed=failed,morphs=morphs,vertices=len(mesh_data["weights"]))
    (lab/"retorno.json").write_text(json.dumps(report,indent=2))
    check(not failed,"Rever desvios "+str(failed))


mesh_name="SK_Jackky_Ensaio"
path=target+"/"+mesh_name
if (lab/"conferir.flag").exists():
    check(checkpoints.read_text()==digest,"Clipes alterados entre as etapas")
    verify(u.load_asset(path))
    print("LAB_OK conferir")
else:
    check(not asset.does_asset_exist(path),"Use uma pasta nova")
    m=tools.duplicate_asset(mesh_name,target,u.load_asset(model))
    fabric()
    prepare(m)
    for label,c in packet["clips"].items():
        create(label,c)
    checkpoints.write_text(digest)
    print("LAB_OK importar")
