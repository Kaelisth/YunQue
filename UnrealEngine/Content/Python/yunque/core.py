"""Shared, project-local operations. The source library is immutable."""

from pathlib import Path
import re
import json
import time
import unreal as ue

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "SourceArt"
DST = "/Game/YunQue"
EAL = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
REPORT = ROOT / "Saved" / "YunQue_Build.json"
STATE = dict(engine="", warnings=[], completed=[], imported={}, maps=[], diagnostics={})


def log(text):
    ue.log("[YunQue] " + str(text))


def warn(text):
    STATE["warnings"].append(str(text))
    ue.log_warning("[YunQue] " + str(text))


def checkpoint(text=""):
    if text:
        log(text)
        STATE["completed"].append(text)
    REPORT.parent.mkdir(exist_ok=True, parents=True)
    STATE["last_update"] = time.strftime("%Y-%m-%d %H:%M:%S")
    temp = REPORT.with_suffix(".tmp")
    temp.write_text(json.dumps(STATE, indent=2, ensure_ascii=False), encoding="utf-8")
    temp.replace(REPORT)


def read(label):
    return json.loads((SRC / "Scene" / (label + ".json")).read_text(encoding="utf-8"))


def folder(path):
    if not EAL.does_directory_exist(path) and not EAL.make_directory(path):
        raise RuntimeError("Unable to create " + path)
    return path


def load(path):
    return EAL.load_asset(path) if EAL.does_asset_exist(path) else None


def save(asset):
    if not EAL.save_loaded_asset(asset, False):
        raise RuntimeError("Unable to save " + asset.get_path_name())
    return asset


def props(o, **entries):
    for k, v in entries.items():
        o.set_editor_property(k, v)
    return o


def optional(o, k, v):
    try:
        o.set_editor_property(k, v)
        return True
    except Exception as exc:
        msg = f"Skipped optional property {o.__class__.__name__}.{k}"
        if not any(x.startswith(msg) for x in STATE["warnings"]):
            warn(msg + "   " + str(exc))
        return False


def new_import(file, destination, tag, factory=None, settings=None):
    if not file.is_file():
        raise FileNotFoundError(file)
    task = props(
        ue.AssetImportTask(),
        automated=True,
        destination_path=destination,
        destination_name=tag,
        filename=str(file),
        replace_existing=False,
        replace_existing_settings=False,
        save=False,
    )
    if settings is not None:
        props(task, options=settings)
    if factory is not None:
        props(task, factory=factory)
    return task


def imported(task):
    by_path = {}

    def add(asset):
        if asset:
            key = str(asset.get_path_name()).split(".", 1)[0].casefold()
            by_path[key] = asset

    for asset in task.get_objects():
        add(asset)
    for path in task.get_editor_property("imported_object_paths"):
        key = str(path).split(".", 1)[0].casefold()
        if key not in by_path:
            add(EAL.load_asset(str(path)))
    return list(by_path.values())


def fetch_single(task, cls):
    TOOLS.import_asset_tasks([task])
    choices = [x for x in imported(task) if isinstance(x, cls)]
    if len(choices) != 1:
        raise RuntimeError(
            f"{task.get_editor_property('filename')} produced {len(choices)} {cls.__name__} assets"
        )
    return choices[0]


def vector(p):
    return ue.Vector(x=p[0], y=p[1], z=p[2])


def rot(r):
    return ue.Rotator(pitch=r[0], yaw=r[1], roll=r[2])


def linear(r, g, b, a=1.0):
    return ue.LinearColor(r=float(r), g=float(g), b=float(b), a=float(a))


def rgb8(values):
    return ue.Color(
        r=round(min(1.0, values[0]) ** 0.454545 * 255),
        g=round(min(1.0, values[1]) ** 0.454545 * 255),
        b=round(min(1.0, values[2]) ** 0.454545 * 255),
        a=255,
    )


def clean_id(name):
    return re.sub(r"[^A-Za-z0-9]+", "_", str(name)).strip("_")


def same_project():
    here = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    if not here.samefile(ROOT) or not (ROOT / "YunQue.uproject").is_file():
        raise RuntimeError("Please run this script inside the supplied YunQue.uproject.")
    STATE["engine"] = ue.SystemLibrary.get_engine_version()


def do_materials(mesh, model, table, *, reuse=False):
    # Slot names survive arbitrary section ordering. Some importers strip prefixes or insert namespace IDs.
    slots = model["slots"]
    static = isinstance(mesh, ue.StaticMesh)
    propset = "static_materials" if static else "materials"
    descriptors = mesh.get_editor_property(propset)
    lookup = {clean_id(x).casefold(): x for x in slots}
    assigned, repaired = [], []
    for index, info in enumerate(descriptors):
        choices = []
        for prop in ("imported_material_slot_name", "material_slot_name"):
            try:
                choices.append(clean_id(info.get_editor_property(prop)).casefold())
            except Exception:
                pass
        index_key = None
        for key in choices:
            if key in lookup:
                index_key = lookup[key]
                break
            possible = [k for k in lookup if key.endswith("_" + k)]
            if len(possible) == 1:
                index_key = lookup[possible[0]]
                break
        if not index_key and index < len(slots) and len(slots) == len(descriptors):
            index_key = slots[index]
            STATE["diagnostics"].setdefault("ordered_slot_fallback", []).append([model["id"], index])
        if not index_key or index_key not in table:
            raise RuntimeError(f"Cannot bind {model['id']} slot {index} ({choices})")
        assigned.append(index_key)
        if reuse:
            live = mesh.get_material(index) if static else info.get_editor_property("material_interface")
            # Preserve all user assignments. A deleted package can leave a
            # null reference on a mesh even after that package is recreated.
            if live:
                continue
            repaired.append(index_key)
        if static:
            mesh.set_material(index, table[index_key])
        else:
            props(info, material_interface=table[index_key])
            descriptors[index] = info
    if not assigned or set(assigned) != set(slots) or len(assigned) != len(slots):
        raise RuntimeError(f"{model['id']} mismatched sections. Expected {slots}, found {assigned}")
    if not static and (not reuse or repaired):
        props(mesh, materials=descriptors)
    # Read the assigned references back, including cached meshes. For
    # Xuanyi the names of the three material groups drive camera visibility.
    current = mesh.get_editor_property(propset)
    for index, key in enumerate(assigned):
        value = mesh.get_material(index) if static else current[index].get_editor_property("material_interface")
        if not value:
            raise RuntimeError(f"{model['id']} has no material on slot {index} ({key})")
        if model["id"] == "SK_Xuanyi":
            part = next((p for p in ("_Head_", "_Torso_", "_Body_") if p in key), None)
            if not part or part not in value.get_name():
                raise RuntimeError(f"{model['id']} needs its {part} material group on slot {index} ({key})")
            params = ue.MaterialEditingLibrary.get_scalar_parameter_names(value)
            if "visibility" not in {str(p).casefold() for p in params}:
                raise RuntimeError(f"Missing Visibility parameter on {value.get_path_name()}")
    if repaired:
        save(mesh)
        STATE["diagnostics"].setdefault("restored_empty_slots", {})[model["id"]] = repaired
        log(f"Restored {len(repaired)} missing material references on {model['id']}")
    STATE["imported"].setdefault(model["id"], {})["slots"] = assigned


def configure_fbx(skeletal, nanite=False):
    ui = ue.FbxImportUI()
    target = ue.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else ue.FBXImportType.FBXIT_STATIC_MESH
    props(
        ui,
        automated_import_should_detect_type=False,
        import_as_skeletal=skeletal,
        mesh_type_to_import=target,
        import_mesh=True,
        import_materials=False,
        import_textures=False,
        import_animations=False,
        create_physics_asset=False,
        override_full_name=True,
    )
    settings = ui.get_editor_property(
        "skeletal_mesh_import_data" if skeletal else "static_mesh_import_data"
    )
    props(
        settings,
        convert_scene=False,
        convert_scene_unit=False,
        force_front_x_axis=False,
        import_uniform_scale=1.0,
        transform_vertex_to_absolute=True,
        bake_pivot_in_vertex=False,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
        reorder_material_to_fbx_order=True,
    )
    if hasattr(ue, "CoordinateSystemPolicy"):
        optional(settings, "coordinate_system_policy", ue.CoordinateSystemPolicy.KEEP_XYZ_AXES)
    if not skeletal:
        props(
            settings,
            combine_meshes=True,
            auto_generate_collision=False,
            generate_lightmap_u_vs=False,
            remove_degenerates=True,
            build_nanite=nanite,
        )
    else:
        props(settings, import_morph_targets=False, import_meshes_in_bone_hierarchy=True)
    return ui


def identified(asset, directory, name, asset_type):
    """Runtime references are long package paths. Never bake an importer-specific suffix into them."""
    package = directory + "/" + name
    if not isinstance(asset, asset_type):
        raise RuntimeError(f"{package} must be a {asset_type.__name__}")
    if str(asset.get_path_name()).split(".", 1)[0].casefold() != package.casefold():
        old = str(asset.get_path_name())
        if EAL.does_asset_exist(package) or not EAL.rename_asset(old, package):
            raise RuntimeError(f"Cannot move {old} to {package}. Check for a name collision.")
        asset = load(package)
        if not isinstance(asset, asset_type):
            raise RuntimeError(f"Asset missing after import rename {package}")
    return asset
