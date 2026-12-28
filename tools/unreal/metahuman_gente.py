"""Make the MetaHuman people of Castrolandin from game/Fuentes/Personas/reparto.json (demo-arte.md section 2.7).

Starts from what already works in tools/unreal/metahuman_prueba.py (duplicate a preset, height by the body constraint,
photographs with SceneCapture2D) and adds what the MetaHuman Creator Python API of 5.8-5.9 documents (page
"MetaHuman Creator Python Scripting", read on 27-12-2026): the face blended by its model coefficients (the children
with their parents' faces, Iria's family likeness), the teeth (head_model_settings.teeth: worn, gums, variation),
makeup at zero, the skin and the eyes. Each person goes to /Game/MetaHumans/Lethes/MH_<n.o> (never committed) and
gets two pictures in game/Saved/Capturas (mh_<id>_cara.png, mh_<id>_cuerpo.png). No hair, clothes or grooms of
MetaHuman's library: Iria's veto (demo-arte 2.11, 7 and 2.13); strip_stock takes the preset's off, and if it cannot,
the pictures are named mh_<id>_<plano>_NO_JUZGAR.png and are never shown as "the people". Then our own hairstyle,
beard and woollen band go on (pelo_poner.put_on: hair cards from game/Fuentes/Personas/Pelo, imported first with
cabanas.ps1 -Solo Peinados; static meshes attached to the bone "head"). Our own clothes come later. The struct fields of
skin, eyes and teeth that the page does not list are set only if they exist, and the log says which were missing
("MHG: sin campo ..."), so that the PC session can tell Xoan their real names.

One person on the laptop (tareas-pc 10.6) or the brother's PC (about 5 minutes each; the laptop may not open it):

  powershell -ExecutionPolicy Bypass -File tools\\unreal\\metahuman.ps1 -Solo 1          # MH_01 only
  powershell -ExecutionPolicy Bypass -File tools\\unreal\\metahuman.ps1 -Solo 1-6        # the six first
  powershell -ExecutionPolicy Bypass -File tools\\unreal\\metahuman.ps1 -Solo 1 -Ensamblar  # and assemble (UE Optimized)

or inside the editor: py "C:/Lethes/tools/unreal/metahuman_gente.py" --solo 1. The pure part runs anywhere:
"python3 tools/unreal/metahuman_gente.py --comprobar" checks the cast against Iria's rules (also run by
tools/render/reparto_personas.py before writing it).
"""
import json
import os
import re
import sys
import time
import traceback

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import pelo_poner  # noqa: E402 - plain Python (its editor part imports unreal only when called)
REPARTO = os.path.normpath(os.path.join(HERE, "..", "..", "game", "Fuentes", "Personas", "reparto.json"))
FOLDER = "/Game/MetaHumans/Lethes"        # Content/MetaHumans/ is ignored by git (game/.gitignore)
PRESETS = "/MetaHumanCharacter/Optional/Presets/"
ADULT = 14        # MetaHuman only makes adults: at 80 cm it gave a grown woman shrunk (28-12-2026); children, plan B
WAIT_S = float(os.environ.get("LETHES_MH_ESPERA", "150"))                              # shaders and textures before the pictures (metahuman_prueba: 45 s was short)
FORBIDDEN_COLOURS = ("#3b4f69", "#5e6246", "#ffffff", "#2f6aa3")   # blue, green, white, the blue bead (Iria: none)
FORBIDDEN_THINGS = re.compile(r"\b(lino|oro|plata|bot[oó]n\w*|pantal[oó]n\w*|capucha|tatuaje|pendiente|camisa|bota)s?\b")
TOOTH_FIELDS = {"worn_down": "desgaste", "receding_gums": "encias", "variation": "variacion"}


# ----------------------------------------------------------------------------------------- pure part
def parse_only(text, count):
    """ "3" -> [3]; "1-6" -> [1..6]; "2,5" or "2+5" (metahuman.ps1: -ExecCmds cuts at commas) -> [2, 5]; "" -> all."""
    if not text:
        return list(range(1, count + 1))
    out = []
    for part in str(text).replace("+", ",").split(","):
        if "-" in part:
            a, b = part.split("-", 1)
            out += list(range(int(a), int(b) + 1))
        elif part.strip():
            out.append(int(part))
    return [n for n in out if 1 <= n <= count]


def check(doc):
    """Iria's rules on the cast (demo-arte 2.1, 2.11, 3.1-3.3; indumentaria 2.12): the problems, as text."""
    out = []
    people = doc.get("personas", [])
    if len(people) != 36:
        out.append("deben ser 36 personas, hay %d" % len(people))
    want = {("criaturas", "F"): 2, ("criaturas", "M"): 1, ("ninos", "F"): 4, ("ninos", "M"): 5, ("jovenes", "F"): 3,
            ("jovenes", "M"): 4, ("adultos", "F"): 6, ("adultos", "M"): 5, ("mayores", "F"): 2, ("mayores", "M"): 2,
            ("viejos", "F"): 1, ("viejos", "M"): 1}
    got = {}
    ids = set()
    for p in people:
        got[(p["tramo"], p["sexo"])] = got.get((p["tramo"], p["sexo"]), 0) + 1
        if p["id"] in ids:
            out.append("%s repetida" % p["id"])
        ids.add(p["id"])
    for key, n in want.items():
        if got.get(key, 0) != n:
            out.append("tramo %s %s: %d, deben ser %d (demo-arte §2.1)" % (key[0], key[1], got.get(key, 0), n))
    by_id = {p["id"]: p for p in people}
    men25 = [p for p in people if p["sexo"] == "M" and p["edad"] >= 25]
    bearded = [p for p in men25 if p["barba"] == "corta_desigual"]
    if men25 and not 0.3 <= len(bearded) / len(men25) <= 0.8:
        out.append("barba: %d de %d hombres de 25 o más; deben ser del 30 al 80 %%" % (len(bearded), len(men25)))
    for p in people:
        pid, age, adult = p["id"], p["edad"], p["edad"] >= 14
        if p["sexo"] == "M" and 17 <= age <= 24 and p["barba"] != "rala":
            out.append("%s: de 17 a 24 años, barba rala a parches (Iria §3.1, 2)" % pid)
        if p["barba"] in ("bigote", "bigote_solo", "larga", "trenzada"):
            out.append("%s: nunca bigote sobre mejillas rasuradas ni barba larga trenzada (indumentaria §2.12)" % pid)
        if p["sexo"] == "F" and p["barba"]:
            out.append("%s: barba en una mujer" % pid)
        if p["cinta"] and p["cinta"].get("materia") != "lana":
            out.append("%s: la cinta, de lana, nunca de cuero (Iria §3.1, 1)" % pid)
        if p["fibula"] != adult:
            out.append("%s: fíbula una por adulto y ninguna en los niños (Iria §2.11, 6)" % pid)
        if not adult and (p["cuchillo"] or p["collar_cuentas"] or p["cinta"]):
            out.append("%s: los niños, sin cuchillo, collar ni cinta (Iria §2.11)" % pid)
        for parent in p.get("padres", []):
            q = by_id.get(parent)
            if q is None:
                out.append("%s: el padre o la madre %s no está en el reparto" % (pid, parent))
            elif q["edad"] - age < 19 or q["casa"] != p["casa"]:
                out.append("%s: %s no puede ser su progenitor (casa, o menos de 19 años mayor: parejas solo entre adultos de 18, CLAUDE.md <contenido>)" % (pid, parent))
        colours = [c.get("color", "") for c in p["prendas"]] + [c.get("color_dibujo", "") for c in p["prendas"]]
        if p["cinta"]:
            colours.append(p["cinta"]["color"])
        if any(c and c.lower() in FORBIDDEN_COLOURS for c in colours):
            out.append("%s: azul, verde o blanco en la ropa (Iria §2.11, 6)" % pid)
        things = " ".join([c["prenda"] for c in p["prendas"]] + [p["cinta"]["materia"] if p["cinta"] else ""]).lower()
        found = FORBIDDEN_THINGS.findall(things) + (["maquillaje"] if p.get("maquillaje") != "ninguno" else [])
        if found:
            out.append("%s: %s no va (Iria §2.11, 6–7)" % (pid, ", ".join(sorted(set(found)))))
        if age <= 13 and any(c["prenda"] in ("Sayo_H", "Manto_M", "Vestido_M") for c in p["prendas"]):
            out.append("%s: ropa de adulto en pequeño (Iria, niños)" % pid)
        if 6 <= age <= 12 and "mixta" not in p["dientes"]["denticion"]:
            out.append("%s: de 6 a 12 años, dentición mixta (Iria §2.11, 3)" % pid)
        if "blanco" in p["dientes"]["color"] and "nunca" not in p["dientes"]["color"]:
            out.append("%s: ningún diente blanco (Iria §2.11, 3)" % pid)
        if 25 <= age <= 39 and p["dientes"]["perdidas"] > 3:
            out.append("%s: de 25 a 39 años, 3 piezas perdidas como mucho (indumentaria §2.12)" % pid)
        lo, hi = {"F": (149, 161), "M": (157, 169)}[p["sexo"]]
        if age >= 18 and not lo <= p["estatura_cm"] <= hi:
            out.append("%s: estatura adulta fuera de ± 6 cm de la biblia" % pid)
        if 6 <= age <= 13 and not 104 <= p["estatura_cm"] <= 150:
            out.append("%s: estatura de niño fuera de 104–150 cm (Iria §2.11, 1)" % pid)
    adults = [p for p in people if p["edad"] >= 14]
    bands = [p for p in adults if p["cinta"]]
    if adults and not 0.25 <= len(bands) / len(adults) <= 0.42:
        out.append("cintas: %d de %d adultos; una de cada tres (Iria §3.1, 1)" % (len(bands), len(adults)))
    young_men = [p for p in adults if p["sexo"] == "M" and p["edad"] <= 24]
    if young_men and sum(1 for p in young_men if p["cinta"]) / len(young_men) <= len(bands) / len(adults):
        out.append("cintas: más entre los hombres jóvenes (Iria §3.1, 1)")
    for sex, share in (("M", 0.5), ("F", 0.25)):
        group = [p for p in adults if p["sexo"] == sex]
        knives = sum(1 for p in group if p["cuchillo"])
        if group and abs(knives / len(group) - share) > 0.09:
            out.append("cuchillos de %s: %d de %d; deben ser la %s (Iria §3.3, 2)" % (sex, knives, len(group),
                                                                                    "mitad" if sex == "M" else "cuarta parte"))
    women = [p for p in adults if p["sexo"] == "F"]
    patterned = sum(1 for p in women if any(c.get("dibujo") for c in p["prendas"]))
    if women and patterned * 3 < len(women):
        out.append("dibujo: %d de %d mujeres; al menos un tercio (Iria §2.11, 6)" % (patterned, len(women)))
    if sum(1 for p in people if p["collar_cuentas"]) > 2:
        out.append("collares de cuentas: 0–2 en todo el grupo (Iria §2.11, 6)")
    red = sum(1 for p in people if p["pelo"]["color"] == "rojizo")
    dark = sum(1 for p in people if p["pelo"]["color"] in ("negro_pardo", "castano_oscuro"))
    if red > 2 or dark < 0.75 * len(people):
        out.append("pelo: rojizos %d (≤ 2) y oscuros %d (la mayoría; Iria §2.11, 2)" % (red, dark))
    fringe = sum(1 for p in people if p["pelo"]["peinado"] == "flequillo")
    if fringe > 1 or any(p["pelo"]["peinado"] == "flequillo" and p["edad"] >= 14 for p in people):
        out.append("flequillo: como mucho uno, en un niño (Iria §2.11, 4)")
    for p in people:
        if p["sexo"] == "F" and p["edad"] >= 14 and p["pelo"]["peinado"] not in ("trenza", "mono_bajo", "recogido_bajo_manto"):
            out.append("%s: ellas, trenza o moño bajo; las mayores, recogido bajo el manto (Iria §2.11, 4)" % p["id"])
        if p["pelo"]["peinado"] in ("rastas", "trenzas_pegadas", "raya_en_medio", "rapado"):
            out.append("%s: peinado vetado (Iria §2.11, 4)" % p["id"])
    return out


# ----------------------------------------------------------------------------------------- editor part
def _unreal():
    import unreal  # noqa: PLC0415 - only inside the editor
    return unreal


STATE = {"phase": "make", "i": 0, "t": 0.0, "start": time.time(), "done": [], "missing": set()}


def log(text):
    _unreal().log("MHG: %s (%.0f s)" % (text, time.time() - STATE["start"]))


def set_fields(struct, values, what):
    """Set the fields of a settings struct that exist; the missing ones go to the log once (their names in 5.9 are not
    in the page)."""
    done = []
    for name, value in values.items():
        try:
            struct.set_editor_property(name, value)
            done.append(name)
        except Exception:  # noqa: BLE001
            if (what, name) not in STATE["missing"]:
                STATE["missing"].add((what, name))
                log("sin campo %s.%s" % (what, name))
    return done


def preset_face(sub, preset):
    """The face coefficients of a preset, read once from a copy; None if it cannot be read."""
    unreal = _unreal()
    known = STATE.setdefault("faces", {})
    if preset not in known:
        known[preset] = None
        path = FOLDER + "/Molde_cara"
        try:
            if unreal.EditorAssetLibrary.does_asset_exist(path):
                unreal.EditorAssetLibrary.delete_asset(path)
            copy = unreal.EditorAssetLibrary.duplicate_asset(PRESETS + preset, path)
            sub.try_add_object_to_edit(copy)
            known[preset] = list(sub.get_face_model_coefficients(copy))
            sub.remove_object_to_edit(copy)
            unreal.EditorAssetLibrary.delete_asset(path)
        except Exception as error:  # noqa: BLE001
            log("sin la cara de %s (%s)" % (preset, error))
    return known[preset]


def mix_faces(own, others, share):
    """share of the own face and the rest of the others, or None. Only whole faces of the same length are mixed: the list
    also holds counts and places of the model, and a factor on each number tore the mesh and closed the editor
    (laptop, 28-12-2026)."""
    others = [face for face in others if face and len(face) == len(own)]
    if not own or not others:
        return None
    return [share * o + (1.0 - share) * sum(face[k] for face in others) / len(others) for k, o in enumerate(own)]


def blend(sub, character, person, people, built):
    """The face: the parents' coefficients averaged and pulled 30 % towards this person's own preset (the family
    likeness, Iria 2.11, 2); without parents built, the preset with a quarter of another one of the same sex."""
    try:
        own = list(sub.get_face_model_coefficients(character))
    except Exception as error:  # noqa: BLE001
        log("sin get_face_model_coefficients (%s)" % error)
        return "cara del preajuste"
    parents = [built[p] for p in person.get("padres", []) if p in built]
    if parents:
        mixed = mix_faces(own, parents, 0.3)
        how = "cara de %s" % " y ".join(p for p in person["padres"] if p in built)
    else:
        presets = load_reparto()["preajustes"][person["sexo"]]
        number = int(person["id"][3:])
        other = presets[(number + 1 + number // len(presets)) % len(presets)]
        mixed = mix_faces(own, [preset_face(sub, other)], 0.75)
        how = "cara del preajuste con un cuarto de %s" % other
    if mixed is None:
        return "cara del preajuste (no se pudo mezclar)"
    sub.set_face_model_coefficients(character, mixed)
    sub.commit_face_state(character)
    return how


STOCK_SLOTS = ("hair", "beard", "mustache", "moustache", "outfit", "clothing", "shoes")   # never eyebrows or lashes


def strip_stock(sub, character):
    """Take the preset's library hair, beard and clothes off (Iria demo-arte 2.13: no stock hair or clothes in a
    picture of 'the people'). As Epic does in 5.9 (MetaHumanCharacter/Content/Python/test_set_character_grooms.py):
    each of those slots of the default instance gets the null item, and the preview is assembled again. While the
    character is being edited the actor is made from a copy, the preview collection: emptying only the internal one
    said "clean" with the stock hair and the shirt still in the picture (laptop, 28-12-2026).
    Returns (True, what) only if the slots of both, read again, are empty."""
    unreal = _unreal()

    def chosen(instance):
        """{slot: name of what it wears}, only what is worn."""
        worn = {}
        for data in instance.get_slot_selection_data():
            pick = data.selection
            if not pick.selected_item.is_null():
                worn[str(pick.slot_name)] = str(pick.selected_item.to_asset_name_string())
        return worn

    def stock(worn):
        return sorted(slot for slot in worn if any(word in slot.lower() for word in STOCK_SLOTS))

    try:
        instance = sub.get_preview_collection(character).default_instance
        before = chosen(instance)
        log("huecos del preajuste: " + (", ".join("%s=%s" % pair for pair in sorted(before.items())) or "ninguno"))
        for slot in stock(before):
            instance.set_single_slot_selection(slot_name=slot, item_key=unreal.MetaHumanPaletteItemKey())
        sub.on_edit_preview_collection(character)       # back to the asset
        sub.assemble_for_preview(character=character)
        left = sorted(set(stock(chosen(sub.get_preview_collection(character).default_instance)))
                      | set(stock(chosen(character.internal_collection.default_instance))))
    except Exception as error:  # noqa: BLE001 - the pictures are then named NO_JUZGAR
        return False, "ropa y pelo de serie sin quitar (%s)" % error
    if left:
        return False, "quedan de serie: " + ", ".join(left)
    return True, "sin pelo ni ropa de serie (quitados: %s)" % (", ".join(stock(before)) or "nada que quitar")


# The bad shave and the uneven shadow go in the skin, not as cards (Iria demo-arte 2.14). The 5.9 page does not give
# the skin's sub-fields; the Creator shows «Accents» by region (chin, cheeks, lips...) with lightness, so this darkens
# those regions from their current value, if the fields exist ([SIN VERIFICAR] until the PC; the log says which are
# missing). The longer patches under the jaw and the small shaving nicks (pelo_juego.NICKS, no blood) need a mask in
# the face's own texture (the Creator's texture override): pending for the PC (tareas-pc 10.6). If nothing is set,
# put_on gets skin_beard=False and the short dark fallback shell goes on (pelo_poner.pieces_for).
SKIN_BEARD = {"rasurado_malo": {"chin": 0.30, "cheeks": 0.18, "lips": 0.10},
              "sombra_desigual": {"chin": 0.22, "cheeks": 0.10, "lips": 0.08}}


def skin_beard(sub, character, person):
    """(set, note): the stubble shadow in MetaHuman's skin for the bad shave and the uneven shadow."""
    want = SKIN_BEARD.get(person.get("barba") or "")
    if not want:
        return True, ""
    try:
        skin = character.get_editor_property("skin_settings")
        accents = skin.get_editor_property("accents")
    except Exception as error:  # noqa: BLE001
        return False, "sombra de barba sin piel (%s): tarjetas de reserva" % error
    done = []
    for region, darker in want.items():
        try:
            inner = accents.get_editor_property(region)
            value = float(inner.get_editor_property("lightness"))
            set_fields(inner, {"lightness": max(0.0, value - darker)}, "skin.accents." + region)
            accents.set_editor_property(region, inner)
            done.append(region)
        except Exception:  # noqa: BLE001
            if ("accents", region) not in STATE["missing"]:
                STATE["missing"].add(("accents", region))
                log("sin campo skin.accents.%s.lightness" % region)
    if not done:
        return False, "sombra de barba: la piel no la admite: tarjetas de reserva"
    try:
        skin.set_editor_property("accents", accents)
        sub.commit_skin_settings(character, skin)
    except Exception as error:  # noqa: BLE001
        return False, "sombra de barba sin guardar (%s): tarjetas de reserva" % error
    return True, "sombra de barba en la piel (%s; cortes y parches bajo la mandibula: pendiente, mascara)" % ", ".join(done)


def make_person(person, people, built):
    unreal = _unreal()
    sub = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
    assets = unreal.EditorAssetLibrary
    presets = load_reparto()["preajustes"][person["sexo"]]
    preset = presets[int(person["id"][3:]) % len(presets)]
    path = "%s/%s" % (FOLDER, person["id"])
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    assets.duplicate_asset(PRESETS + preset, path)
    character = unreal.load_asset(path)
    sub.try_add_object_to_edit(character)
    notes = [blend(sub, character, person, people, built)]
    clean, what = strip_stock(sub, character)
    STATE["clean"] = clean
    notes.append(what if clean else what + " -> capturas NO_JUZGAR (Iria 2.13)")
    # the body: the height that works (metahuman_prueba); the other constraints are listed once
    limits = list(sub.get_body_constraints(character))
    if STATE["i"] == 0:
        log("medidas del cuerpo: " + ", ".join(str(k.name) for k in limits))
    for k in limits:
        if str(k.name).lower() == "height":
            k.is_active = True
            k.target_measurement = float(person["estatura_cm"])
    sub.set_body_constraints(character, limits)
    sub.commit_body_state(character)
    # teeth (head_model_settings.teeth), makeup at zero, skin and eyes: fields set only if they exist
    try:
        head = character.get_editor_property("head_model_settings")
        teeth = head.get_editor_property("teeth")
        done = set_fields(teeth, {k: float(person["dientes"][v]) for k, v in TOOTH_FIELDS.items()}, "teeth")
        head.set_editor_property("teeth", teeth)
        sub.commit_head_model_settings(character, head)
        notes.append("dientes: " + (", ".join(done) or "ningun campo"))
    except Exception as error:  # noqa: BLE001
        notes.append("dientes sin tocar (%s)" % error)
    try:
        makeup = character.get_editor_property("makeup_settings")
        # The fields of MetaHumanCharacterMakeup.h (5.9); a type is an enum, not a number.
        bare = {"foundation": {"apply_foundation": False, "intensity": 0.0},
                "eyes": {"type": unreal.MetaHumanCharacterEyeMakeupType.NONE, "opacity": 0.0},
                "blush": {"type": unreal.MetaHumanCharacterBlushMakeupType.NONE, "intensity": 0.0},
                "lips": {"type": unreal.MetaHumanCharacterLipsMakeupType.NONE, "opacity": 0.0}}
        left = []
        for part, values in bare.items():
            inner = makeup.get_editor_property(part)
            if len(set_fields(inner, values, "makeup." + part)) < len(values):
                left.append(part)
            makeup.set_editor_property(part, inner)
        sub.commit_makeup_settings(character, makeup)
        notes.append("maquillaje a cero" if not left else "MAQUILLAJE SIN QUITAR en " + ", ".join(left))
    except Exception as error:  # noqa: BLE001
        notes.append("maquillaje sin tocar (%s)" % error)
    try:
        skin = character.get_editor_property("skin_settings")
        tone_v = {0: 0.45, 1: 0.55, 2: 0.38}[person["piel"]["tono"]]
        inner = skin.get_editor_property("skin")
        set_fields(inner, {"u": 0.5, "v": tone_v, "roughness": 1.05, "show_top_underwear": True}, "skin.skin")
        skin.set_editor_property("skin", inner)
        sub.commit_skin_settings(character, skin)
        notes.append("piel tono %d" % person["piel"]["tono"])
    except Exception as error:  # noqa: BLE001
        notes.append("piel sin tocar (%s)" % error)
    skin_ok, said = skin_beard(sub, character, person)
    if said:
        notes.append(said)
    try:
        coefficients = list(sub.get_face_model_coefficients(character))
    except Exception:  # noqa: BLE001
        coefficients = None
    sub.remove_object_to_edit(character)
    assets.save_loaded_asset(character)
    if "--ensamblar" in sys.argv or os.environ.get("LETHES_MH_ENSAMBLAR") == "1":
        try:
            sub.try_add_object_to_edit(character)
            params = unreal.MetaHumanCharacterEditorBuildParameters()
            params.set_editor_property("pipeline_type", unreal.MetaHumanDefaultPipelineType.OPTIMIZED)
            params.set_editor_property("pipeline_quality", unreal.MetaHumanQualityLevel.LOW)
            sub.build_meta_human(character, params)
            sub.remove_object_to_edit(character)
            notes.append("ensamblado UE Optimized, calidad baja")
        except Exception as error:  # noqa: BLE001
            notes.append("sin ensamblar (%s)" % error)
    unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([character])
    actor = sub.spawn_meta_human_actor(character)
    actor.set_actor_location(unreal.Vector(0, 0, 0), False, False)
    # our own hairstyle, beard and band, after the stock ones are off (Iria 2.13); attached in the rest pose
    try:
        hair, what = pelo_poner.put_on(actor, person, log, skin_beard=skin_ok)   # the portrait: with her cloak
    except Exception as error:  # noqa: BLE001 - the person is still made; the log says why
        hair, what = [], "pelo propio sin poner (%s); importalo antes con cabanas.ps1 -Solo Peinados" % error
    STATE["hair"] = hair
    notes.append(what)
    return character, actor, coefficients, "; ".join(notes)


def lights():
    unreal = _unreal()
    a = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    sun = a.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(0, -35, -125))
    sun.light_component.set_intensity(4.0)
    sky = a.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 500))
    a.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    sky.light_component.set_editor_property("real_time_capture", True)


def shoot(name, top):
    """As metahuman_prueba.shoot: three cameras alive for 40 frames; True when the pictures are saved."""
    unreal = _unreal()
    a = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    out = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Capturas")
    os.makedirs(out, exist_ok=True)
    cams = STATE.get("cams")
    if not cams:
        cams = []
        # the profile (from her left, +X) shows whether our hair sits too far forward or back
        for shot, x, y, z, yaw, fov in (("cara", 0.0, 95.0, top - 9.0, -90.0, 24.0), ("perfil", 95.0, 0.0, top - 9.0, 180.0, 24.0),
                                        ("cuerpo", 0.0, 420.0, top / 2.0, -90.0, 28.0)):
            cam = a.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(x, y, z), unreal.Rotator(0, 0, yaw))
            comp = cam.capture_component2d
            rt = unreal.RenderingLibrary.create_render_target2d(world, 900, 1100, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            comp.set_editor_property("texture_target", rt)
            comp.set_editor_property("fov_angle", fov)
            comp.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
            comp.set_editor_property("always_persist_rendering_state", True)
            cams.append((shot, cam, comp, rt))
        STATE["cams"], STATE["frames"] = cams, 0
        return False
    for _shot, _cam, comp, _rt in cams:
        comp.capture_scene()
    STATE["frames"] += 1
    if STATE["frames"] < 40:
        return False
    for shot, cam, _comp, rt in cams:
        tag = "" if STATE.get("clean") else "_NO_JUZGAR"   # Iria 2.13: stock hair or clothes left
        unreal.RenderingLibrary.export_render_target(world, rt, out, "mh_%s_%s%s.png" % (name, shot, tag))
        a.destroy_actor(cam)
    STATE["cams"] = None
    return True


def load_reparto():
    with open(REPARTO, encoding="utf-8") as f:
        return json.load(f)


def tick(_dt):
    unreal = _unreal()
    try:
        todo = STATE["todo"]
        if time.time() - STATE["start"] > 600 + 400 * len(todo):
            log("TIEMPO AGOTADO en %s" % STATE["phase"])
            finish()
            return
        if STATE["phase"] == "make":
            if STATE["i"] >= len(todo):
                finish()
                return
            if STATE["i"] == 0:
                unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
                # A scene capture off screen does not ask for the large mips: the hair cards came out as flat plates.
                unreal.SystemLibrary.execute_console_command(None, "r.TextureStreaming 0")
                lights()
                try:
                    found = unreal.EditorAssetLibrary.list_assets(PRESETS, False, False)
                    log("preajustes disponibles: " + ", ".join(str(p).split(".")[-1] for p in found))
                except Exception:  # noqa: BLE001
                    pass
            person = todo[STATE["i"]]
            character, actor, coefficients, notes = make_person(person, STATE["people"], STATE["built"])
            if coefficients:
                STATE["built"][person["id"]] = coefficients
            STATE.update(char=character, actor=actor, notes=notes, phase="wait", t=time.time())
        elif STATE["phase"] == "wait" and time.time() - STATE["t"] > WAIT_S:
            STATE["phase"] = "shot"
        elif STATE["phase"] == "shot":
            person = todo[STATE["i"]]
            if not shoot(person["id"], float(person["estatura_cm"])):
                return
            unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(STATE["char"])
            for piece in STATE.get("hair", []):
                unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(piece)
            unreal.get_editor_subsystem(unreal.EditorActorSubsystem).destroy_actor(STATE["actor"])
            log("OK %s (%s %d, %d cm): %s" % (person["id"], person["sexo"], person["edad"], person["estatura_cm"], STATE["notes"]))
            STATE["done"].append(person["id"])
            STATE["i"] += 1
            STATE["phase"] = "make"
    except Exception:  # noqa: BLE001 - always end with the verdict line
        unreal.log_error("MHG: EXCEPCION " + traceback.format_exc())
        finish()


def finish():
    unreal = _unreal()
    unreal.unregister_slate_post_tick_callback(STATE["handle"])
    line = "METAHUMAN: %s %d de %d personas (%s) en %s; capturas en Saved/Capturas/mh_*.png" % (
        "OK" if len(STATE["done"]) == len(STATE["todo"]) else "ERROR", len(STATE["done"]), len(STATE["todo"]),
        ", ".join(STATE["done"]) or "ninguna", FOLDER)
    if STATE["missing"]:
        line += "; sin campo: " + ", ".join("%s.%s" % m for m in sorted(STATE["missing"]))
    unreal.log(line)
    if os.environ.get("LETHES_SALIR") == "1":
        unreal.SystemLibrary.quit_editor()


def start(only):
    unreal = _unreal()
    doc = load_reparto()
    people = doc["personas"]
    by_number = {int(p["id"][3:]): p for p in people}
    asked = [by_number[n] for n in parse_only(only, len(people))]
    todo = [p for p in asked if p["edad"] >= ADULT]
    if len(todo) < len(asked):
        log("ninos sin hacer, MetaHuman solo hace adultos: " + ", ".join(p["id"] for p in asked if p["edad"] < ADULT))
    # parents first, so that the children take their faces (the family likeness)
    todo.sort(key=lambda p: (-p["edad"], p["id"]))
    STATE.update(todo=todo, people=people, built={}, start=time.time())
    log("%d personas: %s" % (len(todo), ", ".join(p["id"] for p in todo)))
    STATE["handle"] = unreal.register_slate_post_tick_callback(tick)


def main(argv):
    if "--comprobar" in argv:
        problems = check(load_reparto())
        for text in problems:
            print("REPARTO: ERROR " + text)
        if not problems:
            print("REPARTO: OK 36 personas con las reglas de Iria (demo-arte §2.11 y §3.1–§3.3)")
        return 1 if problems else 0
    only = ""
    if "--solo" in argv:
        only = argv[argv.index("--solo") + 1]
    start(only or os.environ.get("LETHES_MH_SOLO", ""))
    return 0


if __name__ == "__main__":
    code = main(sys.argv[1:])
    if "--comprobar" in sys.argv:
        sys.exit(code)
