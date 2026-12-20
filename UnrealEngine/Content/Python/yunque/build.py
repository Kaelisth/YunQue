"""Build the generated UE packages for this source distribution. No network access."""
import math
import struct
import traceback
from .core import *
from . import library, materials, layout

READY = REPORT.parent / "YunQue_Ready.txt"


def commit(file, text):
    # Both files share a directory and volume. An interrupted write can never
    # leave a partly populated final marker.
    tmp = file.with_suffix(".tmp")
    tmp.write_text(text, encoding="utf-8")
    tmp.replace(file)


def check_motion(bones):
    file = ROOT / "Content" / "YunQueMotion" / "Chizun.yqm"
    data = file.read_bytes()
    header = struct.unpack_from("<4sIII", data)
    start = 16 + len(bones) * 36
    if header != (b"YQM1", 59, 601, 30) or len(data) != start + 601 * len(bones) * 28:
        raise RuntimeError("Damaged guardian animation. Restore " + str(file))
    found = set()
    for index, (raw, *pivot) in enumerate(struct.iter_unpack("<24sfff", data[16:start])):
        key = raw.partition(bytes(1))[0].decode("ascii")
        if len(key) >= 24 or raw != key.encode("ascii").ljust(24, bytes(1)):
            raise RuntimeError(f"Invalid bone name padding in motion record {index}")
        if index in (0, 1) and key != ("Root", "Head")[index]:
            raise RuntimeError(f"Motion and skeleton disagree at palette index {index}")
        if key not in bones or not math.dist(pivot, bones[key]["anchor"]) < .01:
            raise RuntimeError("Motion and skeleton disagree at " + repr(key))
        found.add(key)
    if found != set(bones):
        raise RuntimeError("Incomplete bone palette in " + str(file))
    for index, key in enumerate(struct.iter_unpack("<7f", data[start:])):
        if not .999 <= sum(q*q for q in key[3:]) <= 1.001 or not sum(v*v for v in key[:3]) <= 2.5e9:
            raise RuntimeError(f"Invalid motion key {index} in {file}")
    STATE["diagnostics"]["motion_keys"] = 601 * len(bones)


def preflight():
    layout.native_types()
    static, skinned = read("meshes"), read("skins")
    textures, sfx = read("textures"), read("sounds")
    swatches = read("materials")
    files = [SRC / "Textures" / x["file"] for x in textures.values()]
    files += [SRC / "Sound" / x["file"] for x in sfx.values()]
    files += [SRC / "Meshes" / (k + ".fbx") for k in (*static, *skinned)]
    files += [ROOT / "Content" / "YunQueMotion" / "Chizun.yqm"]
    for item in [*static.values(), *skinned.values()]:
        if not set(item["slots"]).issubset(swatches):
            raise RuntimeError("Missing material on " + item["id"])
    for tag, specs in swatches.items():
        for attr in ("albedo", "normal", "orm", "rough_tex", "pattern", "texture", "detail"):
            if attr not in specs:
                continue
            if specs[attr] not in textures:
                raise RuntimeError("Missing " + attr + " on " + tag)
            expected = "Normal" if attr == "normal" else "Mask" if attr in ("orm", "rough_tex", "detail") else "Color"
            if textures[specs[attr]]["kind"] != expected:
                raise RuntimeError(f"Wrong sampler type for {specs[attr]} on {tag} (expected {expected})")
    missing = [str(f) for f in files if not f.is_file() or f.stat().st_size < 128]
    if missing:
        raise FileNotFoundError("Fully extract the archive. Missing " + ", ".join(missing))
    check_motion(skinned["SK_Chizun"]["bones"])


def check_packages(characters):
    files = set()
    groups = dict(
        Textures="textures", Materials="materials", Meshes="meshes", Actors="skins", Sound="sounds"
    )
    for section, label in groups.items():
        data = read(label)
        for tag in data:
            path = DST + "/" + section + "/" + tag
            files.add(path.removeprefix("/Game/") + ".uasset")
            if not EAL.does_asset_exist(path):
                raise RuntimeError("Unresolved package " + path)
        STATE["diagnostics"][section] = len(data)
    for mesh in characters.values():
        bone_path = mesh.get_editor_property("skeleton").get_path_name().split(".", 1)[0]
        if not re.fullmatch(r"/Game/YunQue/Actors/[a-zA-Z0-9_]+", bone_path):
            raise RuntimeError("Expected a local skeleton under /Game/YunQue/Actors, found " + bone_path)
        if not EAL.does_asset_exist(bone_path):
            raise RuntimeError("Skeleton has not been saved. Check " + bone_path)
        files.add(bone_path.removeprefix("/Game/") + ".uasset")
    result = sorted(files) + [layout.MAP.removeprefix("/Game/") + ".umap"]
    if len(result) != 171 or len({x.casefold() for x in result}) != len(result):
        raise RuntimeError("Expected 171 distinct game packages, including two skeletons and the level.")
    return result


def run():
    STATE.clear()
    STATE.update(engine="", warnings=[], completed=[], imported={}, maps=[], diagnostics={}, status="building")
    try:
        same_project()
        READY.unlink(missing_ok=True)
        checkpoint("YunQue    " + STATE["engine"])
        layout.check_clean()
        preflight()
        tex = library.textures()
        surfaces = materials.materials(tex)
        library.meshes(surfaces)
        characters = library.skins(surfaces)
        library.sounds()
        packages = check_packages(characters)
        layout.create()
        # The fast launch path checks every package, even a missing material or
        # wave, before it can skip the editor. Write the completion marker last.
        inventory = READY.with_name("YunQue_Packages.txt")
        commit(inventory, "\n".join(packages) + "\n")
        STATE["diagnostics"]["required_packages"] = len(packages)
        STATE["status"] = "complete"
        checkpoint("Loaded and checked game content")
        commit(READY, "YunQue-Explore-2.0.1-Ready\n")
        log("Ready   " + str(REPORT))
    except Exception:
        STATE["error"] = traceback.format_exc()
        STATE["status"] = "stopped"
        checkpoint()
        ue.log_error("[YunQue] " + STATE["error"])
        raise
