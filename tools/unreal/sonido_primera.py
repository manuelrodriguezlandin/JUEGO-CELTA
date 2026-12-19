"""Unreal editor helper: the U1a weather beds in the level /Game/Maps/Primera (sonido.md section 17).

Called by primera_nivel.py after the actors are placed (one command per PC session, tareas-pc.md 3.8);
it can also run alone in the editor (python tools/unreal/sonido_primera.py: it opens nothing and only
works on the level that is open).
1. imports docs/audio/u1a/*.ogg (Ogg Vorbis: Unreal 5 imports .ogg as SoundWave) into /Game/Sonido/U1a,
   the beds as looping SoundWaves, the one-shots as they are;
2. places one AmbientSound per bed, 2D (no spatialisation: the bed has no position in U1a), tagged
   LethesPrimera so the next run of primera_nivel.py removes them, with the volume of the weather in
   LETHES_TIEMPO (primera.ps1 -Tiempo: calma, viento, orballo, lluvia, temporal; default calma);
3. returns one short line for the verdict of primera_nivel.py.
The level keeps the volumes of -Tiempo (calma when the game follows the core); in the game,
LethesAmbienceComponent (on the GalSimTestActor) finds the beds by their sound (lecho_*), fades them
with the weather of the core and the same table (BED_GAINS; tools/validar_unreal.py checks that both
agree) and plays the one-shots of /Game/Sonido/U1a by their names (petirrojo_N, carabo_N, trueno_N).
Only stable names of the Python API, with fallbacks; what is missing goes to the log, never guessed.
"""
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
AUDIO_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "docs", "audio", "u1a"))
SOUND_DIR = "/Game/Sonido/U1a"
TAG = "LethesPrimera"
BEDS = ("lecho_calma", "lecho_viento", "lecho_orballo", "lecho_lluvia")
# Weather state -> linear volume of each bed (sonido.md 17.3). The files already carry their levels
# relative to each other (render_u1a.sh), so a bed is either on (1) or off (0); the storm is two beds,
# and the wind of a rainy day goes at half (-6 dB) over the rain.
BED_GAINS = {
    "calma": {"lecho_calma": 1.0},
    "viento": {"lecho_viento": 1.0},
    "orballo": {"lecho_orballo": 1.0},
    "orballo_viento": {"lecho_orballo": 1.0, "lecho_viento": 0.5},
    "lluvia": {"lecho_lluvia": 1.0},
    "lluvia_viento": {"lecho_lluvia": 1.0, "lecho_viento": 0.5},
    "temporal": {"lecho_lluvia": 1.0, "lecho_viento": 1.0},
}
# Sounds held back by the historical review (sonido.md 17.6): never imported, even if a file with that
# prefix is put back in docs/audio/u1a. corneja_: the old recording named no species nor place (56234);
# it comes back only with a recording that names Corvus corone and its country, and Iria's go-ahead.
WITHHELD = ("corneja_",)
ALIASES = {"": "calma", "despejado": "calma", "sol": "calma", "llovizna": "orballo", "tormenta": "temporal"}


class SoundFailure(Exception):
    pass


def log(text):
    unreal.log("Primera (sonido): " + text)


def warn(text):
    unreal.log_warning("Primera (sonido): " + text)


def weather_choice():
    key = os.environ.get("LETHES_TIEMPO", "").strip().lower()
    key = ALIASES.get(key, key)
    if key not in BED_GAINS:
        raise SoundFailure("LETHES_TIEMPO=%r: use one of %s" % (key, ", ".join(sorted(BED_GAINS))))
    return key


def audio_files():
    if not os.path.isdir(AUDIO_DIR):
        raise SoundFailure("no existe %s" % AUDIO_DIR)
    files = sorted(f for f in os.listdir(AUDIO_DIR) if f.endswith(".ogg") and not f.startswith(WITHHELD))
    missing = [b for b in BEDS if b + ".ogg" not in files]
    if missing:
        raise SoundFailure("faltan %s en %s" % (", ".join(missing), AUDIO_DIR))
    return files


def import_sound(path, name):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", SOUND_DIR)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = []
    try:
        paths = [str(p) for p in task.get_editor_property("imported_object_paths") or []]
    except Exception as error:  # noqa: BLE001
        warn("imported_object_paths not available (%s)" % error)
    for p in paths + ["%s/%s" % (SOUND_DIR, name)]:
        asset = unreal.load_asset(p)
        if isinstance(asset, unreal.SoundWave):
            return asset
    raise SoundFailure("la importacion de %s no dio un SoundWave (este Unreal no importa .ogg?)" % os.path.basename(path))


def set_looping(wave, name):
    for prop in ("looping", "b_looping"):
        try:
            wave.set_editor_property(prop, True)
            unreal.EditorAssetLibrary.save_loaded_asset(wave, False)
            return True
        except Exception:  # noqa: BLE001 - try the other name
            continue
    warn("%s: cannot set looping (the AmbientSound may stop at 120 s)" % name)
    return False


def audio_component(actor):
    for get in (lambda: actor.get_editor_property("audio_component"),
                lambda: actor.get_component_by_class(unreal.AudioComponent)):
        try:
            component = get()
        except Exception:  # noqa: BLE001
            component = None
        if component is not None:
            return component
    raise SoundFailure("AmbientSound sin AudioComponent")


def place_bed(actors, wave, name, volume, location):
    actor = actors.spawn_actor_from_class(unreal.AmbientSound, unreal.Vector(*location), unreal.Rotator(0.0, 0.0, 0.0))
    if actor is None:
        raise SoundFailure("could not spawn AmbientSound for %s" % name)
    actor.set_actor_label("Lethes_" + name)
    actor.set_editor_property("tags", [unreal.Name(TAG)])
    component = audio_component(actor)
    try:
        component.set_sound(wave)
    except Exception:  # noqa: BLE001
        component.set_editor_property("sound", wave)
    for prop, value in (("volume_multiplier", float(volume)), ("allow_spatialization", False),
                        ("auto_activate", True)):
        try:
            component.set_editor_property(prop, value)
        except Exception as error:  # noqa: BLE001
            warn("%s: cannot set %s (%s)" % (name, prop, error))
    return actor


def place(actors, location=(0.0, 0.0, 0.0)):
    """Import the sounds and place the beds; returns the text for the verdict line."""
    weather = weather_choice()
    files = audio_files()
    waves, loops = {}, 0
    for f in files:
        name = f[:-4]
        waves[name] = import_sound(os.path.join(AUDIO_DIR, f), name)
        if name in BEDS and set_looping(waves[name], name):
            loops += 1
    gains = BED_GAINS[weather]
    for name in BEDS:
        place_bed(actors, waves[name], name, gains.get(name, 0.0), location)
    try:
        unreal.EditorAssetLibrary.save_directory(SOUND_DIR, True, True)
    except Exception as error:  # noqa: BLE001
        warn("save %s: %s" % (SOUND_DIR, error))
    log("%d sounds in %s; beds %s; weather %s" % (len(waves), SOUND_DIR, ", ".join(BEDS), weather))
    return "sonido %s (%d lechos, %d en bucle, %d sueltos)" % (weather, len(BEDS), loops, len(waves) - len(BEDS))


if __name__ == "__main__":
    try:
        subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        unreal.log("SONIDO: OK " + place(subsystem))
    except Exception as error:  # noqa: BLE001 - always end with the verdict line
        unreal.log_error("SONIDO: ERROR %s" % error)
