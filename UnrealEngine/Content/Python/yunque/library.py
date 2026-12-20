"""Create world-space meshes, material slots, texture settings and poseable skeletal assets."""

from .core import *
import math


def textures():
    dst = folder(DST + "/Textures")
    answer = {}
    for name, definition in read("textures").items():
        image = load(dst + "/" + name)
        normal = definition["kind"] == "Normal"
        packed = definition["kind"] == "Mask"
        dome = definition["sky"]
        if not image:
            log("Importing texture " + name)
            task = new_import(SRC / "Textures" / definition["file"], dst, name)
            image = identified(fetch_single(task, ue.Texture2D), dst, name, ue.Texture2D)
            tc = ue.TextureCompressionSettings
            tg = ue.TextureGroup
            props(
                image,
                compression_settings=(
                    tc.TC_NORMALMAP
                    if normal
                    else tc.TC_MASKS
                    if packed
                    else tc.TC_BC7
                    if dome
                    else tc.TC_DEFAULT
                ),
                srgb=not (normal or packed),
                lod_group=(
                    tg.TEXTUREGROUP_SKYBOX
                    if dome
                    else tg.TEXTUREGROUP_WORLD_NORMAL_MAP
                    if normal
                    else tg.TEXTUREGROUP_WORLD
                ),
                virtual_texture_streaming=False,
            )
            if normal:
                props(image, flip_green_channel=True)
            if dome:
                props(image, max_texture_size=8192)
                if definition["label"].startswith(("gold", "bank", "Veil", "wreath", "DuskBeyond", "TideBeyond")):
                    optional(image, "address_x", ue.TextureAddress.TA_CLAMP)
                    optional(image, "address_y", ue.TextureAddress.TA_CLAMP)
            save(image)
        answer[name] = identified(image, dst, name, ue.Texture2D)
    checkpoint(f"{len(answer)} texture maps")
    return answer


def measure(mesh, definition):
    # With the right-handed source matrix kept intact, Unreal negates local Y once.
    a, b = definition["bounds_cm"]
    desired = [[a[0], -b[1], a[2]], [b[0], -a[1], b[2]]]
    box = mesh.get_bounding_box()
    got = [[p.x, p.y, p.z] for p in [box.min, box.max]]
    largest = max(max(b[i] - a[i] for i in range(3)), 1.0)
    delta = max(abs(e - r) for p, q in zip(desired, got) for e, r in zip(p, q))
    key = definition["id"]
    STATE["imported"].setdefault(key, {}).update(
        bounds_error_cm=round(delta, 5),
        bounds_reference=desired,
        bounds_imported=got,
        triangles=int(mesh.get_num_triangles(0)),
        uv_layers=int(mesh.get_num_tex_coords(0)),
    )
    if not mesh.get_num_tex_coords(0) and not definition["nanite"]:
        raise RuntimeError("No primary UV coordinates in " + key)
    # A Nanite proxy can have slightly different extents after simplification.
    if delta > max(largest * 0.022, 0.44):
        warn(
            f"{key} has a large bounding box error ({delta:.3f} cm). Check mesh import axes and units before use."
        )
        if delta > largest * 0.12:
            raise RuntimeError(
                f"Large scale or axis error on {key}. Import with Keep XYZ axes and a scale factor of 1."
            )


def meshes(mats):
    settings = read("meshes")
    answer = {}
    subsystem = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    for item in settings.values():
        key = item["id"]
        dst = folder(DST + "/Meshes")
        asset = load(dst + "/" + key)
        fresh = not asset
        if fresh:
            options = configure_fbx(False, item["nanite"])
            job = new_import(SRC / "Meshes" / (key + ".fbx"), dst, key, ue.FbxFactory(), options)
            asset = identified(fetch_single(job, ue.StaticMesh), dst, key, ue.StaticMesh)
            do_materials(asset, item, mats)
            if item["category"] == "Sky" or key in (
                "SM_Bronze_edging", "SM_Pavement_black_marble_coursing"
            ):
                # Half UVs visibly quantise fine marble veins and the seams on the two 8K horizons.
                build = subsystem.get_lod_build_settings(asset, 0)
                props(build, use_full_precision_u_vs=True, use_high_precision_tangent_basis=True)
                if item["category"] == "Sky":
                    props(build, distance_field_resolution_scale=0.0)
                subsystem.set_lod_build_settings(asset, 0, build)
            if item["nanite"]:
                config = subsystem.get_nanite_settings(asset)
                if not config.get_editor_property("enabled"):
                    props(config, enabled=True)
                    subsystem.set_nanite_settings(asset, config, True)
            save(asset)
        else:
            asset = identified(asset, dst, key, ue.StaticMesh)
            do_materials(asset, item, mats, reuse=True)
        measure(asset, item)
        answer[key] = asset
        log(f"{key}  {asset.get_num_vertices(0):,} vertices")
    checkpoint(f"{len(answer)} mesh assets")
    return answer


def verify_rig(mesh, spec):
    """Compare component-space pivots in centimetres, with the same tolerance as the native deformer."""
    key = spec["id"]
    if not mesh.get_editor_property("skeleton"):
        raise RuntimeError(f"Missing Skeleton for {key}")
    ed = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    info = {str(x.name): x for x in ed.list_bones(mesh)}
    missing = set(spec["bones"]) - set(info)
    if missing:
        raise RuntimeError(f"{key} is missing {sorted(missing)}")
    error = {}
    for name, data in spec["bones"].items():
        bone = info[name]
        if data["parent"] and str(bone.parent_name) != data["parent"]:
            raise RuntimeError(f"Wrong parent for {key} / {name} ({bone.parent_name}).")
        t = bone.component_transform.translation
        error[name] = math.dist((t.x, t.y, t.z), data["anchor"])
    worst = max(error, key=error.get)
    if error[worst] > .90 or any(not math.isfinite(x) for x in error.values()):
        raise RuntimeError(
            f"{key} rest pose is off by {error[worst]:.4f} cm at {worst}. Check the FBX axis policy."
        )
    STATE["imported"].setdefault(key, {}).update(
        bones=len(info), worst_joint=worst, maximum_pivot_error_cm=error[worst]
    )
    log(f"{key}  {len(info)} bones  max bind error {error[worst]:.5f} cm")


def skins(mats):
    dst = folder(DST + "/Actors")
    answer = {}
    for key, item in read("skins").items():
        asset = load(dst + "/" + key)
        if not asset:
            log("Importing skeleton and mesh " + key)
            fbx = configure_fbx(True)
            job = new_import(SRC / "Meshes" / (key + ".fbx"), dst, key, ue.FbxFactory(), fbx)
            asset = identified(fetch_single(job, ue.SkeletalMesh), dst, key, ue.SkeletalMesh)
            do_materials(asset, item, mats)
            props(
                asset,
                negative_bounds_extension=vector(item["negative_cm"]),
                positive_bounds_extension=vector(item["positive_cm"]),
            )
            verify_rig(asset, item)
            save(asset.get_editor_property("skeleton"))
            save(asset)
        else:
            asset = identified(asset, dst, key, ue.SkeletalMesh)
            verify_rig(asset, item)
            do_materials(asset, item, mats, reuse=True)
        answer[key] = asset
    checkpoint(f"{len(answer)} skeletal meshes and reference poses")
    return answer


def sounds():
    dst = folder(DST + "/Sound")
    answer = {}
    for key, info in read("sounds").items():
        asset = load(dst + "/" + key)
        if not asset:
            task = new_import(SRC / "Sound" / info["file"], dst, key)
            asset = identified(fetch_single(task, ue.SoundWave), dst, key, ue.SoundWave)
            props(asset, looping=info["loop"])
            save(asset)
        asset = identified(asset, dst, key, ue.SoundWave)
        actual = int(asset.get_editor_property("num_channels"))
        if actual != info["channels"]:
            raise RuntimeError(f"{key} - expected {info['channels']} audio channel(s), got {actual}")
        answer[key] = asset
    checkpoint(f"{len(answer)} sound waves")
    return answer
