"""Our own hairstyles, beards and woollen bands on the people of Castrolandin (docs/arte/demo-arte.md 2.4, 2.13).

Iria keeps her veto on MetaHuman's stock hair and clothes (demo-arte 2.11 point 7, 2.13 point 5): metahuman_gente.py
takes them off (strip_stock) and then calls put_on() here, which gives each person the pieces of
game/Fuentes/Personas/Pelo (made in the cloud by tools/render/pelo_juego.py: hair cards, three LOD, our own textures).

Three parts:
* pure (runs anywhere; validar_unreal.py and pelo_juego.py use it): pieces_for(person) is the single definition of
  which hairstyle, beard and band each person wears, from reparto.json (pelo.peinado, pelo.entradas, barba, cinta);
  look_of(person) the colours and grey hairs; head_scale(person) the size of the head by age and sex; check() the
  cast against the manifest and the files.
* make(kit), in the editor, with the helpers of cabanas_importar.py (cabanas.ps1 -Solo Pelo): imports the three
  textures, makes M_Lethes_Pelo (masked, two-sided, LethesFundido) and M_Lethes_PeloLana, and every piece with its
  LODs in /Game/Castro/Pelo.
* put_on(actor, person), in the editor: each piece as a static mesh actor attached to the bone "head" of the
  MetaHuman. HOW IT IS HOOKED (the 5.9 API for grooms and for attaching a mesh to a MetaHuman Character is not on
  Epic's pages that the cloud can read): a StaticMeshActor, movable, placed at the head bone plus the manifest's
  offset (enganche.desplazamiento_cm, in the skeletal mesh's space) with the rotation of that mesh component, and
  attached keeping its world transform. It needs the person in her rest pose when it is attached (spawn_meta_human_actor
  gives that), so the bone's own axes do not matter. Everything about the offset is [SIN VERIFICAR] until the PC.
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
PELO_DIR = os.path.join(ROOT, "game", "Fuentes", "Personas", "Pelo")
MANIFEST = os.path.join(PELO_DIR, "manifiesto.json")
REPARTO = os.path.join(ROOT, "game", "Fuentes", "Personas", "reparto.json")
FOLDER = "/Game/Castro/Pelo"
PEOPLE_FOLDER = "/Game/MetaHumans/Lethes/Pelo"     # the per-person material instances (never committed)
NO_BEARD = ("", "lampino", None)
TEXTURES = ("T_Pelo_Color", "T_Pelo_Alfa", "T_Pelo_RaizPunta")
GREY_HAIR = "#b9b4aa"                               # white and grey strands, a little yellowed (no pure white)

# Head size by age, as a share of the adult man's (head circumference: about 48 cm at 2 years, 50.5 at 4, 51.5 at 6,
# 52.5 at 10, 54 at 13, 56.5 a man and 54.5 a woman). WHO growth curves from memory [SIN VERIFICAR] (tareas-pc 4,
# point 32), the same caveat as the heights (Iria, demo-arte 2.13). The hair is made on the adult head and scaled.
HEAD_SCALE_AGE = ((2, 0.86), (4, 0.89), (6, 0.91), (8, 0.92), (10, 0.93), (13, 0.95), (16, 0.97), (19, 1.0))
HEAD_SCALE_WOMAN = 0.965


def camel(text):
    return "".join(w[:1].upper() + w[1:] for w in str(text).split("_") if w)


def hair_piece(person):
    hair = person["pelo"]
    return "SM_Pelo_" + camel(hair["peinado"]) + ("Entradas" if hair.get("entradas") else "")


def beard_piece(person):
    beard = person.get("barba") or ""
    return None if beard in NO_BEARD else "SM_Barba_" + camel(beard)


def pieces_for(person):
    """[(kind, piece name)]: the hairstyle always, the beard if any, the band if any (single definition)."""
    out = [("peinado", hair_piece(person))]
    beard = beard_piece(person)
    if beard:
        out.append(("barba", beard))
    if person.get("cinta"):     # the band is fitted to the hairstyle it sits on: one per hairstyle that has one
        out.append(("cinta", band_piece(person)))
    return out


def band_piece(person):
    return "SM_Cinta_" + hair_piece(person)[len("SM_Pelo_"):]


def needed(people):
    """{piece name: (kind, reparto value, entradas, [ids])} of every piece some person wears."""
    out = {}
    for p in people:
        for kind, name in pieces_for(p):
            value = {"peinado": p["pelo"]["peinado"], "barba": p.get("barba"), "cinta": hair_piece(p)}[kind]
            entry = out.setdefault(name, (kind, value, bool(kind == "peinado" and p["pelo"].get("entradas")), []))
            entry[3].append(p["id"])
    return out


def head_scale(person):
    age = person["edad"]
    scale = HEAD_SCALE_AGE[-1][1]
    for (a0, s0), (a1, s1) in zip(HEAD_SCALE_AGE, HEAD_SCALE_AGE[1:]):
        if age <= a0:
            scale = s0
            break
        if age < a1:
            scale = s0 + (s1 - s0) * (age - a0) / (a1 - a0)
            break
    if person["sexo"] == "F":
        scale *= HEAD_SCALE_WOMAN if age >= 13 else 1.0
    return round(scale, 3)


def look_of(person):
    """Material values: ColorPelo (the cast's sample), Canas (share of grey strands, 0-1), ColorCinta."""
    band = person.get("cinta") or {}
    return {"ColorPelo": person["pelo"]["muestra"], "Canas": float(person["piel"].get("canas", 0.0)),
            "ColorCanas": GREY_HAIR, "ColorCinta": band.get("color", "#6b4f37")}


def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def check(reparto, manifest, folder=PELO_DIR):
    """Every piece that a person of the cast wears is in the manifest with its three LOD files, falling triangles
    within the budget, and the textures are there. Returns the problems, as text."""
    out = []
    pieces = {p["nombre"]: p for p in manifest.get("piezas", [])}
    budget = manifest.get("presupuesto_triangulos", {})
    for name, (kind, value, _e, ids) in sorted(needed(reparto.get("personas", [])).items()):
        piece = pieces.get(name)
        if piece is None:
            out.append("%s (%s «%s», de %s) no está en el manifiesto del pelo" % (name, kind, value, ", ".join(ids)))
            continue
        lods = piece.get("lods", [])
        tris = [lod.get("triangulos", 0) for lod in lods]
        if len(lods) != 3 or not tris[0] > tris[1] > tris[2] > 0:
            out.append("%s: deben ser 3 LOD con menos triángulos cada uno (%s)" % (name, tris))
        for lod in lods:
            if not os.path.isfile(os.path.join(folder, lod.get("archivo", ""))):
                out.append("%s: falta %s" % (name, lod.get("archivo")))
        top = budget.get(kind)
        if top and any(t > top[k] for k, t in enumerate(tris[:3])):
            out.append("%s: %s triángulos, más que el presupuesto de %s %s" % (name, tris, kind, top))
        if kind == "cinta" and piece.get("sobre") != value:
            out.append("%s: debe ir ajustada sobre %s" % (name, value))
    for tex in manifest.get("texturas", {}).values():
        if not os.path.isfile(os.path.join(folder, tex.get("archivo", ""))):
            out.append("falta la textura %s" % tex.get("archivo"))
    if sorted(manifest.get("texturas", {})) != sorted(TEXTURES):
        out.append("las texturas deben ser %s" % ", ".join(TEXTURES))
    hook = manifest.get("enganche", {})
    if hook.get("hueso") != "head" or len(hook.get("desplazamiento_cm", [])) != 3:
        out.append("«enganche» debe dar el hueso head y un desplazamiento de 3 cifras")
    return out


# ----------------------------------------------------------------------------------------- editor part
def _unreal():
    import unreal  # noqa: PLC0415 - only inside the editor
    return unreal


def srgb(hexrgb):
    unreal = _unreal()
    h = hexrgb.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    lin = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]
    return unreal.LinearColor(lin[0], lin[1], lin[2], 1.0)


# The hair shader (the same sums as the Blender material of the sheet, pelo_juego.mat_cards):
# Col = grey value of the strand, Alfa = coverage, RP = (root-tip, strand number, clump occlusion), VC = vertex colour
# (R density: 1 on cards, the stubble's density on the beard shell; G a number per card; B root-tip along the card).
HAIR_CODE = """
float Strand = frac(RP.g + VC.g * 7.31);
float3 Base = ColorPelo * (0.6 + 1.0 * Col.r);
float3 C = lerp(Base, ColorCanas * (0.75 + 0.4 * Col.r), step(Strand, Canas));
C *= lerp(1.0 - Raiz, 1.0, saturate(VC.b * 3.0));
C *= lerp(0.72, 1.0, RP.b);
float A = Alfa.r * step(RP.g, VC.r + 0.001);
uint2 At = uint2(Parameters.SvPosition.xy);
const float Order[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
float Seen = LethesFundido >= 0.999 ? 1.0 : step((Order[(At.x & 3u) + 4u * (At.y & 3u)] + 0.5) / 16.0, LethesFundido);
return float4(C, A * Seen);
"""

WOOL_CODE = """
float Thread = 0.9 + 0.1 * frac(sin(dot(floor(P * 2.0), float3(39.346, 11.135, 83.155))) * 24634.6345);
uint2 At = uint2(Parameters.SvPosition.xy);
const float Order[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
float Seen = LethesFundido >= 0.999 ? 1.0 : step((Order[(At.x & 3u) + 4u * (At.y & 3u)] + 0.5) / 16.0, LethesFundido);
return float4(Lana * Thread, Seen);
"""


def import_texture(path, name, kind):
    unreal = _unreal()
    task = unreal.AssetImportTask()
    for key, value in (("filename", path), ("destination_path", FOLDER), ("destination_name", name),
                       ("replace_existing", True), ("automated", True), ("save", True)):
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(FOLDER + "/" + name)
    tex.set_editor_property("srgb", kind == "color")
    tex.set_editor_property("compression_settings", {      # the colour is one grey channel: the material tints it
        "color": unreal.TextureCompressionSettings.TC_GRAYSCALE,
        "alfa": unreal.TextureCompressionSettings.TC_GRAYSCALE,
        "datos": unreal.TextureCompressionSettings.TC_MASKS}[kind])
    unreal.EditorAssetLibrary.save_loaded_asset(tex, False)
    return tex


def custom_material(kit, name, code, textures, params, masked):
    """A material whose colour and opacity come from one Custom node (as M_Lethes_Ropa, ropa_crear.py)."""
    unreal = _unreal()
    mel = unreal.MaterialEditingLibrary
    material = kit["new_material"](name, FOLDER)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("opacity_mask_clip_value", 0.33)
    inputs = []
    y = 0
    for pin, (tex, sampler) in textures.items():
        node = kit["expression"](material, unreal.MaterialExpressionTextureSampleParameter2D, -1100, y)
        node.set_editor_property("parameter_name", pin)
        node.set_editor_property("texture", tex)
        node.set_editor_property("sampler_type", sampler)
        inputs.append((pin, node, "RGB"))
        y += 220
    for pin, value in params.items():
        cls = unreal.MaterialExpressionVectorParameter if isinstance(value, str) else unreal.MaterialExpressionScalarParameter
        node = kit["parameter"](material, cls, pin, srgb(value) if isinstance(value, str) else value, -1100, y)
        inputs.append((pin, node, ""))
        y += 160
    if "VC" in code:
        inputs.append(("VC", kit["expression"](material, unreal.MaterialExpressionVertexColor, -1100, y), ""))
    if "P *" in code:
        inputs.append(("P", kit["expression"](material, unreal.MaterialExpressionLocalPosition, -1100, y + 160), ""))
    custom = kit["expression"](material, unreal.MaterialExpressionCustom, -500, 0)
    pins = []
    for pin, _node, _out in inputs:
        cin = unreal.CustomInput()
        cin.set_editor_property("input_name", pin)
        pins.append(cin)
    custom.set_editor_property("inputs", pins)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", code.strip())
    for pin, node, out in inputs:
        kit["connect"](node, out, custom, pin)
    for prop, channels in ((unreal.MaterialProperty.MP_BASE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY_MASK, "a")):
        mask = kit["expression"](material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        kit["connect"](custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    for pin, value, prop, y in (("Aspereza", 0.6 if masked else 0.92, unreal.MaterialProperty.MP_ROUGHNESS, 400),
                                ("Especular", 0.25 if masked else 0.3, unreal.MaterialProperty.MP_SPECULAR, 560)):
        node = kit["parameter"](material, unreal.MaterialExpressionScalarParameter, pin, value, -200, y)
        mel.connect_material_property(node, "", prop)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def make(kit):
    """cabanas.ps1 -Solo Pelo: textures, the two materials and every piece with its LODs. Returns the verdict text."""
    unreal = _unreal()
    manifest = load(MANIFEST)
    unreal.EditorAssetLibrary.make_directory(FOLDER)
    tex = {key: import_texture(os.path.join(PELO_DIR, t["archivo"]), key, t["tipo"])
           for key, t in manifest["texturas"].items()}
    st = unreal.MaterialSamplerType
    hair = custom_material(kit, "M_Lethes_Pelo", HAIR_CODE,
                           {"Col": (tex["T_Pelo_Color"], st.SAMPLERTYPE_GRAYSCALE),
                            "Alfa": (tex["T_Pelo_Alfa"], st.SAMPLERTYPE_GRAYSCALE),
                            "RP": (tex["T_Pelo_RaizPunta"], st.SAMPLERTYPE_MASKS)},
                           {"ColorPelo": "#3a281b", "ColorCanas": GREY_HAIR, "Canas": 0.0, "Raiz": 0.35,
                            "LethesFundido": 1.0}, True)
    wool = custom_material(kit, "M_Lethes_PeloLana", WOOL_CODE, {}, {"Lana": "#6b4f37", "LethesFundido": 1.0}, False)
    instances = {"Pelo": hair, "Lana": wool}
    problems = []
    for piece in manifest["piezas"]:
        problems += kit["import_piece"](piece, instances, manifest["lod_pantalla"], PELO_DIR, FOLDER)
    unreal.EditorAssetLibrary.save_directory(FOLDER, True, True)
    if problems:
        raise kit["Failure"]("pelo: " + "; ".join(problems))
    return "%d piezas de pelo, barba y cinta en %s (M_Lethes_Pelo, M_Lethes_PeloLana)" % (len(manifest["piezas"]), FOLDER)


def _person_material(person, slot, parent):
    """MI_Pelo_<id> (hair and beard) or MI_Cinta_<id> (band) in /Game/MetaHumans/Lethes/Pelo, never committed."""
    unreal = _unreal()
    look = look_of(person)
    name = ("MI_Pelo_" if slot == "Pelo" else "MI_Cinta_") + person["id"]
    path = PEOPLE_FOLDER + "/" + name
    library = unreal.EditorAssetLibrary
    library.make_directory(PEOPLE_FOLDER)
    if library.does_asset_exist(path):
        library.delete_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, PEOPLE_FOLDER, unreal.MaterialInstanceConstant,
                                                                 unreal.MaterialInstanceConstantFactoryNew())
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, parent)
    if slot == "Pelo":
        mel.set_material_instance_vector_parameter_value(mi, "ColorPelo", srgb(look["ColorPelo"]))
        mel.set_material_instance_scalar_parameter_value(mi, "Canas", look["Canas"])
    else:
        mel.set_material_instance_vector_parameter_value(mi, "Lana", srgb(look["ColorCinta"]))
    library.save_loaded_asset(mi, False)
    return mi


def _head_component(actor):
    unreal = _unreal()
    found = []
    for comp in actor.get_components_by_class(unreal.SkeletalMeshComponent):
        try:
            if comp.does_socket_exist("head"):
                found.append(comp)
        except Exception:  # noqa: BLE001
            continue
    # the body carries the head bone of the whole skeleton; the face has it too: prefer "Body", then any
    found.sort(key=lambda c: (0 if "body" in c.get_name().lower() else 1, c.get_name()))
    return found[0] if found else None


def put_on(actor, person, log=print):
    """Attach this person's hairstyle, beard and band to the head of the spawned MetaHuman actor.
    Returns (spawned actors, note for the log)."""
    unreal = _unreal()
    manifest = load(MANIFEST)
    pieces = {p["nombre"]: p for p in manifest["piezas"]}
    head = _head_component(actor)
    if head is None:
        return [], "pelo sin poner (ningun componente con el hueso head)"
    hook = manifest["enganche"]
    scale = head_scale(person)
    bone = head.get_socket_location("head")
    rot = head.get_world_rotation()
    off = unreal.Vector(*[c * scale for c in hook["desplazamiento_cm"]])
    try:
        where = bone + rot.rotate_vector(off)
    except Exception:  # noqa: BLE001 - older name of RotateVector
        where = bone + unreal.MathLibrary.greater_greater_vector_rotator(off, rot)
    spawned, said = [], []
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for kind, name in pieces_for(person):
        mesh = unreal.load_asset("%s/%s" % (FOLDER, name))
        if mesh is None or name not in pieces:
            said.append("falta %s" % name)
            continue
        a = sub.spawn_actor_from_class(unreal.StaticMeshActor, where, rot)
        comp = a.static_mesh_component
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_static_mesh(mesh)
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        a.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        for i, sm in enumerate(mesh.get_editor_property("static_materials")):
            slot = str(sm.get_editor_property("material_slot_name")).split(".")[0].split("_0")[0]
            if slot in ("Pelo", "Lana"):
                parent = unreal.load_asset(FOLDER + ("/M_Lethes_Pelo" if slot == "Pelo" else "/M_Lethes_PeloLana"))
                comp.set_material(i, _person_material(person, slot, parent))
        a.attach_to_component(head, "head", unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD,
                              unreal.AttachmentRule.KEEP_WORLD, False)
        a.set_actor_label("%s_%s" % (person["id"], name))
        spawned.append(a)
        said.append(name[3:])
    return spawned, "pelo propio: %s (cabeza x%.2f)" % (", ".join(said), scale)


if __name__ == "__main__":
    import sys
    problems = check(load(REPARTO), load(MANIFEST))
    for text in problems:
        print("PELO: ERROR " + text)
    print("PELO: OK" if not problems else "PELO: %d problemas" % len(problems))
    sys.exit(1 if problems else 0)
