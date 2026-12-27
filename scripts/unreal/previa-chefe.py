"""Prévia interna de ataque, sem salvar iluminação ou câmeras no editável."""
import bpy
from mathutils import Vector


def preview(scene, rig, folder):
    render = scene.render
    render.engine = "BLENDER_WORKBENCH"
    scene.display.render_aa = '5'
    shading = scene.display.shading
    shading.color_type = 'TEXTURE'
    shading.show_cavity = True
    shading.cavity_type = 'WORLD'
    shading.light = 'STUDIO'
    for mat in bpy.data.materials:
        if mat.node_tree:
            for node in mat.node_tree.nodes:
                if node.type == 'TEX_IMAGE':
                    mat.node_tree.nodes.active = node
                    break
    folder.mkdir(parents=True,exist_ok=True)
    render.resolution_percentage = 100
    render.resolution_x, render.resolution_y = 1080, 720
    render.film_transparent = False
    anim = rig.animation_data
    action = anim.action
    anim.action = None
    track = anim.nla_tracks.new()
    for frame,position,scale in [(1,(1.25,-3.6,1.16),1), (54,(3.35,2.60,1.19),2)]:
        strip = track.strips.new("Garra",frame,action)
        strip.extrapolation = "HOLD_FORWARD"
        strip.scale = scale
        camera = bpy.data.cameras.new("Ensaio")
        camera.type = 'ORTHO'
        camera.ortho_scale = 1.85 if scale==1 else 1.76
        obj = bpy.data.objects.new("Ensaio",camera)
        scene.collection.objects.link(obj)
        obj.location = position
        obj.rotation_euler = (Vector((.03,-.10,.50))-obj.location).to_track_quat('-Z','Y').to_euler()
        scene.timeline_markers.new("Vista",frame=frame).camera = obj
        if frame==1:
            scene.camera = obj
    scene.frame_end = 138
    for frame in (13,78):
        scene.frame_set(frame)
        render.filepath = str(folder/f"garra-{frame}.png")
        bpy.ops.render.render(write_still=True)
    render.image_settings.media_type = 'VIDEO'
    render.image_settings.file_format = 'FFMPEG'
    render.ffmpeg.format = 'MPEG4'
    render.ffmpeg.codec = 'H264'
    render.filepath = str(folder/"Kouryshuu-Garra.mp4")
    bpy.ops.render.render(animation=True)
