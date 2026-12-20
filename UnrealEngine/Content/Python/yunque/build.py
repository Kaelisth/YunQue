"""Build the generated UE packages for this source distribution. No network access."""
import traceback
from .core import *
from . import library, materials, layout

READY = REPORT.parent / "YunQue_Ready.txt"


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
            if attr in specs and specs[attr] not in textures:
                raise RuntimeError("Missing " + attr + " on " + tag)
    missing = [str(f) for f in files if not f.is_file() or f.stat().st_size < 128]
    if missing:
        raise FileNotFoundError("Fully extract the archive. Missing " + ", ".join(missing))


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
        if bone_path.startswith("/Game/"):
            files.add(bone_path.removeprefix("/Game/") + ".uasset")
    return sorted(files) + [layout.MAP.removeprefix("/Game/") + ".umap"]


def run():
    same_project()
    layout.check_clean()
    READY.unlink(missing_ok=True)
    STATE.update(warnings=[], completed=[], imported={}, maps=[], diagnostics={}, status="building")
    STATE.pop("error", None)
    checkpoint("YunQue    " + STATE["engine"])
    try:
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
        inventory.write_text("\n".join(packages) + "\n", encoding="utf-8")
        STATE["diagnostics"]["required_packages"] = len(packages)
        STATE["status"] = "complete"
        checkpoint("Loaded and checked game content")
        READY.write_text("YunQue Explore\n" + layout.MAP + "\n", encoding="utf-8")
        log("Ready   " + str(REPORT))
    except Exception:
        STATE["error"] = traceback.format_exc()
        STATE["status"] = "stopped"
        checkpoint()
        ue.log_error("[YunQue] " + STATE["error"])
        raise

