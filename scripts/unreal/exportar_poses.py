import json
import unreal as u

def exportar(out, tag, m, base, anims):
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
