"""Assemble and validate one playable, editable, non-partitioned Unreal level."""

from .core import *


ACTORS = ue.get_editor_subsystem(ue.EditorActorSubsystem)
LEVELS = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
EDITOR = ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
DEFAULT_XF = [[0.0, 0.0, 0.0], [0.0, 0.0, 0.0], [1.0, 1.0, 1.0]]
MAP = DST + "/Maps/L_Promenade"
FILE = ROOT / "Content" / "YunQue" / "Maps" / "L_Promenade.umap"


def actor(cls, label, path, xf=None):
    loc, angles, scale = xf if xf is not None else DEFAULT_XF
    ob = ACTORS.spawn_actor_from_class(cls, vector(loc), rot(angles), False)
    if not ob:
        raise RuntimeError("Failed to place " + label)
    if any(abs(v - 1.0) > 0.0000001 for v in scale):
        ob.set_actor_scale3d(vector(scale))
    ob.set_actor_label(label, False)
    ob.set_folder_path("YunQue/" + path)
    return ob


def key_lights(look):
    result = {}
    for lamp in look["lights"]:
        name, kind, xf, color, energy = lamp[:5]
        is_sun = kind == "SUN"
        cls = ue.DirectionalLight if is_sun else ue.RectLight
        a = actor(cls, clean_id(name), "02_Lighting", xf)
        result[name] = a
        comp = a.get_editor_property("root_component")
        comp.set_mobility(ue.ComponentMobility.MOVABLE)
        comp.set_light_color(linear(*color), True)
        comp.set_cast_shadows(True)
        if is_sun:
            comp.set_intensity(energy * 1.28)
            comp.set_light_source_angle(lamp[5])
            comp.set_atmosphere_sun_light(False)
            props(comp, specular_scale=0.38)
        else:
            # Radiometric power in the source is distributed over a large rectangular aperture.
            optional(comp, "intensity_units", ue.LightUnits.CANDELAS)
            props(comp, attenuation_radius=15750.0)
            comp.set_source_width(lamp[5] * 100.0)
            comp.set_source_height(lamp[6] * 100.0)
            comp.set_intensity(energy * 0.36)
    a = actor(ue.SkyLight, "Ambient_Bounce", "02_Lighting")
    sky = a.get_editor_property("root_component")
    sky.set_mobility(ue.ComponentMobility.MOVABLE)
    props(
        sky,
        sky_distance_threshold=445000.0,
        cubemap_resolution=512,
        lower_hemisphere_is_black=True,
        lower_hemisphere_color=linear(0.047, 0.022, 0.015),
        real_time_capture=False,
    )
    sky.set_intensity(0.163)
    sky.recapture_sky()
    return result


def grade():
    volume = actor(ue.PostProcessVolume, "Dusk_Grade", "02_Lighting")
    prefs = volume.get_editor_property("settings")
    values = dict(
        auto_exposure_method=ue.AutoExposureMethod.AEM_MANUAL,
        auto_exposure_apply_physical_camera_exposure=False,
        auto_exposure_bias=0.14,
        bloom_intensity=0.26,
        vignette_intensity=0.221,
        motion_blur_amount=0.0,
        lumen_reflection_quality=2.0,
        lumen_reflections_screen_traces=True,
        lumen_max_roughness_to_trace_reflections=0.393,
        lumen_scene_detail=1.42,
        lumen_scene_view_distance=31200.0,
        lumen_max_trace_distance=25300.0,
        lumen_scene_lighting_quality=2.0,
        lumen_final_gather_quality=2.0,
    )
    for key, val in values.items():
        props(prefs, **{"override_" + key: True, key: val})
    props(volume, unbound=True, priority=1.0, settings=prefs)
    return volume


def check_clean():
    if LEVELS.is_in_play_in_editor():
        raise RuntimeError("Stop Play In Editor before launching YunQue.")
    if list(ue.EditorLoadingAndSavingUtils.get_dirty_map_packages()):
        raise RuntimeError(
            "Save modified levels before building YunQue. All unsaved work was left in place."
        )


def frame(look):
    loc, angles, _ = look["camera"]["xf"]
    ACTORS.set_selected_level_actors([])
    EDITOR.set_level_viewport_camera_info(vector(loc), rot(angles))
    LEVELS.editor_invalidate_viewports()


def native_types():
    for cls in ("YQGameMode", "YQPromenade", "YQHorizon", "YQExplorer"):
        if not hasattr(ue, cls):
            raise RuntimeError("Build the YunQueEditor target before importing art. Missing " + cls)


def inspect_level():
    actors = ACTORS.get_all_level_actors()

    def singular(cls):
        group = [a for a in actors if isinstance(a, cls)]
        if len(group) != 1:
            raise RuntimeError(f"{MAP} expected one {cls.__name__}, found {len(group)}")
        return group[0]

    court = singular(ue.YQPromenade)
    sky = singular(ue.YQHorizon)
    singular(ue.PlayerStart)
    world = EDITOR.get_editor_world()
    if not world:
        raise RuntimeError("The level editor did not supply a world for " + MAP)
    mode = world.get_world_settings().get_editor_property("default_game_mode")
    if mode and mode != ue.YQGameMode and mode != ue.YQGameMode.static_class():
        raise RuntimeError(
            "The current GameMode override cannot start the exploration test. "
            "In L_Promenade select YQGameMode in World Settings and save the level."
        )
    if not court.is_walkway_ready() or not sky.is_horizon_ready():
        raise RuntimeError(
            "Missing structure, sky or bounds. Check the log, then run Rebuild Walkway "
            "and Assemble Horizon on the two actors and save the map."
        )
    visible = int(court.get_visible_instance_count())
    blocking = int(court.get_collision_shape_count())
    if (visible, blocking) != (4623, 1730):
        raise RuntimeError(f"Incorrect level counts. Visible {visible}, collision {blocking}")
    STATE["diagnostics"]["level"] = dict(instances=visible, collision=blocking)


def create():
    # Build in memory and validate first. Never replace a map edited by the owner.
    check_clean()
    folder(DST + "/Maps")
    look = read("sunset")
    if FILE.is_file() or EAL.does_asset_exist(MAP):
        if not LEVELS.load_level(MAP):
            raise RuntimeError("Cannot load existing " + MAP)
        inspect_level()
        frame(look)
        checkpoint("Validated existing map without replacing it")
    else:
        world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
        if not world:
            raise RuntimeError("Cannot create a blank world")
        props(world.get_world_settings(), default_game_mode=ue.YQGameMode)
        court = actor(ue.YQPromenade, "01_Promenade", "01_Court")
        court.rebuild_walkway()
        sky = actor(ue.YQHorizon, "02_Horizon", "01_Court")
        sky.assemble_horizon()
        actor(
            ue.PlayerStart, "03_Xuanyi", "01_Court",
            [[-1808.607565, -1263.329906, 96.0], [0.0, -90.41793, 0.0], [1.0, 1.0, 1.0]],
        )
        key_lights(look)
        grade()
        inspect_level()
        frame(look)
        if not ue.EditorLoadingAndSavingUtils.save_map(world, MAP) or not FILE.is_file():
            raise RuntimeError("Unable to save " + MAP)
        checkpoint("Saved L_Promenade")
    STATE["maps"].append(MAP)
