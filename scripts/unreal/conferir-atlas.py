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
    for pose in sample(mesh, clip, 33):
        def y(bone):
            return poses.get_bone_pose(pose, bone, ue.AnimPoseSpaces.WORLD).translation.y

        balance = (y("lefthand") - y("leftarm")) - (y("righthand") - y("rightarm"))
        leading_knee = y("leftleg") - y("rightleg")
        pares.append((balance, leading_knee))

    scale = mesh.get_bounds().box_extent.z
    arms = [pair[0] for pair in pares]
    if min(arms) > -scale * 0.08 or max(arms) < scale * 0.08:
        raise RuntimeError("Gib v2 não alterna os braços ao correr")
    arm_mean = sum(arms) / len(arms)
    knee_mean = sum(pair[1] for pair in pares) / len(pares)
    covariance = sum((arm - arm_mean) * (knee - knee_mean) for arm, knee in pares)
    if covariance >= 0:
        raise RuntimeError("Os braços do Gib precisam acompanhar a perna oposta")
    ue.log(f"ATLAS_QA balanço Gib v2 confirmado ({min(arms):.1f} a {max(arms):.1f} cm)")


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
ue.log("ATLAS_QA_OK")