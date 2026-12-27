# Test faces with MetaHuman (docs/tareas-pc.md 7.2): two adults from Epic presets at the heights of the bible
# (155 and 163 cm), saved in /Game/PruebaMetaHuman (never uploaded) and photographed in game/Saved/Capturas.
# Needs the "MetaHuman Creator Core Data" of the Epic launcher; no Epic account is asked for. The presets are only
# a technical test: neither the hair nor the build are those of the game. About 7 minutes on the laptop:
#
#   UnrealEditor-Cmd.exe C:\Lethes\game\Lethes.uproject -EnablePlugins=MetaHumanCharacter -RenderOffscreen -nosound
#     -unattended -nosplash "-ExecCmds=py C:/Lethes/tools/unreal/metahuman_prueba.py"
#
# With -ExecCmds and not -ExecutePythonScript: that one closes the editor before the pictures. The wait before them
# lets the shaders and the grooms finish; with 45 s the eyes came out blank and the hair was missing.
import os, time, traceback
import unreal
OUT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Capturas")
os.makedirs(OUT, exist_ok=True)
PEOPLE = [("MH_Mujer", "Jelena", 155.0), ("MH_Hombre", "Jorge", 163.0)]
sub = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
assets = unreal.EditorAssetLibrary
state = {"i": 0, "phase": "make", "t": time.time(), "start": time.time()}

def log(text):
    unreal.log("MHC: %s (%.0f s)" % (text, time.time() - state["start"]))

def make(name, preset, height):
    path = "/Game/PruebaMetaHuman/" + name
    if not assets.does_asset_exist(path):
        assets.duplicate_asset("/MetaHumanCharacter/Optional/Presets/" + preset, path)
    c = unreal.load_asset(path)
    log("%s cargado: %s, editable %s" % (name, bool(c), sub.try_add_object_to_edit(c)))
    limits = list(sub.get_body_constraints(c))
    for k in limits:
        if str(k.name).lower() == "height":
            log("%s altura antes: activa %s, %.1f" % (name, k.is_active, k.target_measurement))
            k.is_active = True
            k.target_measurement = height
    sub.set_body_constraints(c, limits)
    sub.commit_body_state(c)
    for k in sub.get_body_constraints(c):
        if str(k.name).lower() == "height":
            log("%s altura despues: activa %s, %.1f" % (name, k.is_active, k.target_measurement))
    sub.remove_object_to_edit(c)
    assets.save_loaded_asset(c)
    unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([c])
    actor = sub.spawn_meta_human_actor(c)
    actor.set_actor_location(unreal.Vector(0, 0, 0), False, False)
    return c, actor

def lights():
    a = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sun = a.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(0, -35, -125))
    sun.light_component.set_intensity(4.0)
    sky = a.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    a.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    sky.light_component.set_editor_property("real_time_capture", True)

def shoot(name, actor):
    """One camera per picture, left alive for some seconds of real frames; True when both are saved."""
    a = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    cams = state.get("cams")
    if not cams:
        top = PEOPLE[state["i"]][2]
        cams = []
        for shot, dist, z, fov in (("cara", 95.0, top - 9.0, 24.0), ("cuerpo", 420.0, top / 2.0, 28.0)):
            cam = a.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, dist, z), unreal.Rotator(0, 0, -90))
            comp = cam.capture_component2d
            rt = unreal.RenderingLibrary.create_render_target2d(world, 900, 1100, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            comp.set_editor_property("texture_target", rt)
            comp.set_editor_property("fov_angle", fov)
            comp.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
            comp.set_editor_property("always_persist_rendering_state", True)
            cams.append((shot, cam, comp, rt))
        state["cams"], state["frames"] = cams, 0
        return False
    for _shot, _cam, comp, _rt in cams:
        comp.capture_scene()
    state["frames"] += 1
    if state["frames"] < 40:
        return False
    for shot, cam, _comp, rt in cams:
        unreal.RenderingLibrary.export_render_target(world, rt, OUT, "metahuman_%s_%s.png" % (name, shot))
        a.destroy_actor(cam)
        log("captura %s %s" % (name, shot))
    state["cams"] = None
    return True

def tick(_dt):
    try:
        if time.time() - state["start"] > 1500:
            log("TIEMPO AGOTADO en %s" % state["phase"]); finish(); return
        if state["phase"] == "make":
            if state["i"] >= len(PEOPLE):
                finish(); return
            if state["i"] == 0:
                unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
                lights()
            state["char"], state["actor"] = make(*PEOPLE[state["i"]])
            state["phase"], state["t"] = "wait", time.time()
        elif state["phase"] == "wait" and time.time() - state["t"] > 150:
            state["phase"] = "shot"
        elif state["phase"] == "shot":
            if not shoot(PEOPLE[state["i"]][0], state["actor"]):
                return
            unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(state["char"])
            state["i"] += 1
            state["phase"] = "make"
    except Exception:
        unreal.log_error("MHC: EXCEPCION " + traceback.format_exc()); finish()

def finish():
    unreal.unregister_slate_post_tick_callback(handle)
    log("FIN")
    unreal.SystemLibrary.quit_editor()

handle = unreal.register_slate_post_tick_callback(tick)
