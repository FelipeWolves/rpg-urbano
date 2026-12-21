"""Valida os assets do Atlas e amostra as animações no Unreal Editor."""
from pathlib import Path
import re

import unreal as ue


ELENCO = "/Game/Characters/Elenco/"
library = ue.EditorAssetLibrary
animation = ue.AnimationLibrary
poses = ue.AnimPoseExtensions


def asset(path, kind):
    result = library.load_asset(path)
    if not isinstance(result, kind):
        raise RuntimeError(f"Asset ausente ou de tipo incorreto: {path}")
    return result


def mesh_and_clips(folder, mesh_name, clip_paths):
    mesh = asset(f"{ELENCO}{folder}/{mesh_name}", ue.SkeletalMesh)
    skeleton = mesh.get_editor_property("skeleton")
    clips = [asset(ELENCO + path, ue.AnimSequence) for path in clip_paths]
    for clip in clips:
        if clip.get_editor_property("skeleton") != skeleton:
            raise RuntimeError(f"Esqueleto incompatível: {clip.get_name()} / {mesh_name}")
    return mesh, clips


def sample(mesh, clip, count):
    options = ue.AnimPoseEvaluationOptions()
    options.set_editor_property("optional_skeletal_mesh", mesh)
    options.set_editor_property("should_retarget", False)
    for index in range(count):
        yield poses.get_anim_pose_at_time(clip, clip.get_play_length() * index / (count - 1), options)


def check_jackky():
    mesh, clips = mesh_and_clips(
        "JackkySmart", "SK_JackkySmart", ["Movimentos/AN_Jackky_Agree", "Movimentos/AN_Jackky_Bow"]
    )
    for clip in clips:
        for pose in sample(mesh, clip, 17):
            root = poses.get_bone_pose(pose, "root", ue.AnimPoseSpaces.WORLD)
            bind = poses.get_ref_bone_pose(pose, "root", ue.AnimPoseSpaces.WORLD)
            if not 0.98 <= root.scale3d.x / bind.scale3d.x <= 1.02:
                raise RuntimeError(f"{clip.get_name()} encolhe ou amplia a malha ao tocar")
            if (root.translation - bind.translation).length() > mesh.get_bounds().box_extent.z * 0.35:
                raise RuntimeError(f"{clip.get_name()} desloca o modelo para fora da vitrine")
        ue.log(f"ATLAS_QA gesto enquadrado {clip.get_name()}")


def check_gib():
    mesh, (clip,) = mesh_and_clips("GibV02", "SK_GibV02", ["GibV02/AN_GibV02_Run"])
    pares = []
    wrists = {"left": [], "right": []}
    elbows = {"left": [], "right": []}
    shoulders = []
    knees = {"left": [], "right": []}
    supports = {"left": [], "right": []}
    endpoints = []
    for index, pose in enumerate(sample(mesh, clip, 33)):
        def y(bone):
            return poses.get_bone_pose(pose, bone, ue.AnimPoseSpaces.WORLD).translation.y

        balance = (y("lefthand") - y("leftarm")) - (y("righthand") - y("rightarm"))
        # Check both sides independently. Alternation alone can pass with rigid shoulders.
        if index in (0, 16, 32):
            endpoints.append([poses.get_bone_pose(pose, bone, ue.AnimPoseSpaces.WORLD).translation
                              for bone in ("hips", "leftfoot", "rightfoot", "lefthand", "righthand")])
        for side in wrists:
            def position(part):
                return poses.get_bone_pose(pose, side + part, ue.AnimPoseSpaces.WORLD).translation

            knees[side].append(position("leg").x)
            foot = position("foot")
            toe = position("toebase")
            # Measure turnout only near support. The toe points down during recovery.
            if foot.z < 18 and toe.z < 9:
                direction = toe - foot
                if direction.y <= 0 or abs(direction.x) > .27 * direction.y:
                    raise RuntimeError(f"Gib V2 com pé aberto no apoio em {side}, pose {index}")
                supports[side].append(index)
            shoulder = y(side + "arm")
            wrists[side].append(y(side + "hand") - shoulder)
            elbows[side].append(y(side + "forearm") - shoulder)
        shoulders.append(y("leftarm") - y("rightarm"))
        leading_knee = y("leftleg") - y("rightleg")
        pares.append((balance, leading_knee))

    scale = mesh.get_bounds().box_extent.z
    for endpoint in endpoints[1:]:
        if any((a - b).length() > .5 for a, b in zip(endpoints[0], endpoint)):
            raise RuntimeError("Gib V2 com descontinuidade entre as passadas")
    for side, offsets in wrists.items():
        lateral = max(knees[side]) - min(knees[side])
        if len(supports[side]) < 3 or lateral > 8:
            raise RuntimeError(f"Gib V2 em {side} com {len(supports[side])} apoios e oscilação do joelho de {lateral:.1f} cm")
        ue.log(f"ATLAS_QA Gib {side} · {len(supports[side])} poses de apoio, excursão lateral do joelho {lateral:.1f} cm")
        reach = max(elbows[side]) - min(elbows[side])
        if min(offsets) > -scale * .15 or max(offsets) < scale * .25 or reach < scale * .28:
            raise RuntimeError(f"Gib V2 com passada presa no lado {side}")
        ue.log(f"ATLAS_QA Gib {side} · pulso {min(offsets):.1f} a {max(offsets):.1f} cm, cotovelo {reach:.1f} cm")
    if max(shoulders) - min(shoulders) < scale * .21:
        raise RuntimeError("Gib V2 com ombros rígidos")
    arms = [pair[0] for pair in pares]
    if min(arms) > -scale * 0.08 or max(arms) < scale * 0.08:
        raise RuntimeError("Gib v2 não alterna os braços ao correr")
    arm_mean = sum(arms) / len(arms)
    knee_mean = sum(pair[1] for pair in pares) / len(pares)
    covariance = sum((arm - arm_mean) * (knee - knee_mean) for arm, knee in pares)
    if covariance >= 0:
        raise RuntimeError("Os braços do Gib precisam acompanhar a perna oposta")
    ue.log(f"ATLAS_QA balanço Gib v2 confirmado ({min(arms):.1f} a {max(arms):.1f} cm)")


def check_igor():
    mesh, (clip,) = mesh_and_clips("IgorMestico", "SK_IgorLivre", ["IgorMestico/AN_Igor_Saudacao"])
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    source = (project / "Source/RpgEngineProbe/ProbeCastModels.h").read_text(encoding="utf-8-sig")
    expected = rf'TEXT\("{re.escape(mesh.get_path_name())}"\),\s*TEXT\(""\),\s*TEXT\("{re.escape(clip.get_path_name())}"\)'
    if not re.search(expected, source):
        raise RuntimeError("O gesto do Igor precisa estar associado à variante Mestiço no Atlas")
    material = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
    if material != asset(ELENCO + "IgorMestico/M_IgorMestico", ue.MaterialInterface):
        raise RuntimeError("Material do Igor divergente após reimportação")
    settings = ue.SkeletalMeshEditorSubsystem.get_lod_build_settings(mesh, 0)
    if not settings.get_editor_property("use_full_precision_u_vs"):
        raise RuntimeError("Igor sem UV de alta precisão")
    height = 2 * mesh.get_bounds().box_extent.z
    peak = 0
    for frame, pose in enumerate(sample(mesh, clip, 61)):
        for bone in ("root", "head", "lowerarm_r", "lowerarm_l", "hand_r", "hand_l"):
            current = poses.get_bone_pose(pose, bone, ue.AnimPoseSpaces.WORLD)
            rest = poses.get_ref_bone_pose(pose, bone, ue.AnimPoseSpaces.WORLD)
            delta = current.translation - rest.translation
            if bone == "hand_r":
                peak = max(peak, delta.z)
            if bone == "root" or frame in (0, 60):
                if delta.length() > .005 * height or (current.scale3d - rest.scale3d).length() > .02:
                    raise RuntimeError(f"Igor fora do repouso em {bone}, quadro {frame}")
                a, b = current.rotation, rest.rotation
                if abs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w) < .9999:
                    raise RuntimeError(f"Rotação residual em {bone}, quadro {frame}")
    if peak < .20 * height:
        raise RuntimeError("Saudação do Igor sem elevação da mão direita")
    ue.log(f"ATLAS_QA Igor Mestiço · subida do pulso {peak:.1f} cm, raiz e retorno verificados")


def check_catalogue():
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    catalogue = project / "Source/RpgEngineProbe/ProbeCastModels.h"
    paths = set(re.findall(r'TEXT\("(/Game/Characters/[^"]+/SK_[^"]+)"\)', catalogue.read_text(encoding="utf-8-sig")))
    for path in sorted(paths):
        mesh = asset(path, ue.SkeletalMesh)
        slots = mesh.get_editor_property("materials")
        if not any(slot.get_editor_property("material_interface") for slot in slots):
            if mesh.get_name() == "SK_Lobo_Piloto":
                ue.log_warning("ATLAS_QA Piloto histórico usa o material padrão da Unreal")
                continue
            raise RuntimeError(f"Modelo sem material: {path}")
    asset("/Game/UI/T_Atlas_Jackky_HD", ue.Texture2D)
    ue.log(f"ATLAS_QA catálogo com {len(paths)} malhas e referência HD")


check_catalogue()
check_jackky()
check_gib()
check_igor()
ue.log("ATLAS_QA_OK")