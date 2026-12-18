"""Unreal editor script: check the Castrolandin Landscape and mark the two castros.

Run it in the Unreal editor AFTER importing game/Content/Terreno/castrolandin_1009.png as a
Landscape by hand (docs/tareas-pc.md 3.5): the editor's Python API has no supported call that
creates a Landscape from a heightmap file, so the import stays manual and this script does the rest:

1. finds the Landscape and sets its location and scale to the values of castrolandin_1009.json
   (so 1 uu = 1 cm, world Z = real altitude, origin at the centre of the croa of Castrolandin);
2. places a TargetPoint and a TextRender label on Castrolandin and Alto do Castro;
3. traces a line down at each castro and compares the hit with the altitude of the heightmap.

Usage (Output Log, Cmd box):  py "C:/Users/javie/Desktop/Lethes/tools/unreal/landscape_castrolandin.py"
"""
import json
import os

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
META = os.path.normpath(os.path.join(HERE, "..", "..", "game", "Content", "Terreno", "castrolandin_1009.json"))
LABELS = {"castrolandin": "Castrolandin", "alto_do_castro": "Alto do Castro"}
TOLERANCE_CM = 50.0


def main():
    meta = json.load(open(META))
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    lands = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.Landscape)]
    if len(lands) != 1:
        unreal.log_error("expected one Landscape, found %d: import the heightmap first" % len(lands))
        return
    land = lands[0]
    loc = meta["unreal"]["location_cm"]
    scale = meta["unreal"]["scale"]
    land.set_actor_location(unreal.Vector(*loc), False, False)
    land.set_actor_scale3d(unreal.Vector(*scale))
    unreal.log("Landscape %s: location %s, scale %s" % (land.get_actor_label(), loc, scale))

    ok = True
    for key, site in meta["sites"].items():
        x, y, z = site["unreal_cm"]
        for a in actors.get_all_level_actors():
            if a.get_actor_label() in ("Lethes_" + key, "Lethes_" + key + "_label"):
                actors.destroy_actor(a)
        point = actors.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(x, y, z))
        point.set_actor_label("Lethes_" + key)
        text = actors.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z + 3000))
        text.set_actor_label("Lethes_" + key + "_label")
        comp = text.get_component_by_class(unreal.TextRenderComponent)
        comp.set_text("%s %.0f m" % (LABELS[key], site["z_heightmap_m"]))
        comp.set_editor_property("world_size", 1500.0)
        comp.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)

        hit = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(x, y, 100000), unreal.Vector(x, y, -10000),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], unreal.DrawDebugTrace.NONE, True,
            unreal.LinearColor(1, 0, 0, 1), unreal.LinearColor(0, 1, 0, 1), 0.0)
        if hit is None:
            unreal.log_warning("%s: the trace did not hit the Landscape (collision not built yet?)" % key)
            ok = False
            continue
        hz = hit.to_tuple()[4].z
        diff = hz - z
        msg = "%s: Landscape %.0f cm, heightmap %.0f cm, MDT05 %.0f cm (diff %.0f cm)" % (
            key, hz, z, site["z_mdt05_m"] * 100, diff)
        if abs(diff) > TOLERANCE_CM:
            unreal.log_error(msg)
            ok = False
        else:
            unreal.log(msg)
    unreal.log("Castrolandin terrain: %s" % ("OK" if ok else "CHECK THE MESSAGES ABOVE"))


main()
