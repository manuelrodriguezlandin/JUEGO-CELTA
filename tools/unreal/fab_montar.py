"""Mount what the director has downloaded from Fab on the scene, in one go (decision 0095; demo-arte.md points 1, 2, 3, 6).

What goes where is game/Fuentes/Fab/montaje.json (numbers of game/Fuentes/Fab/fichas.json): the seven ground layers and
the burnt monte, the species of the bake, the slots MI_<slot> of the huts (with our own heather thatch, Fab has none)
and the granite rocks. In every list the first ficha that is downloaded and works without Nanite wins (0090); what is
not downloaded keeps its stand-in and is named in "faltan" of the verdict line, "FAB: OK ... (faltan: ...)".

Nothing of Fab is in git (ADR 0078, tareas-pc 10.3): the script finds each ficha in the project, under the roots of
montaje.json (/Game/Fab, /Game/Megascans, /Game/Terceros...), by the folder Megascans gives it (the title in words with
_ and its Quixel id, "Granite_Rock_vdfmdaxdw"), or in "anadida.carpeta" of fichas.json if the laptop wrote it down.
The Megaplants (only Nanite, no LOD) are never used on the laptop: their static mesh with LOD exported from the PVE
graph goes to /Game/Vegetacion/Fab/<species> (tareas-pc 10.5), and that is what counts (LETHES_FAB_NANITE=1 allows the
Nanite ones, on the brother's PC). The species with "sin_estaciones" (alder and hazel, in leaf all the year) wait too:
LETHES_FAB_ARBOLES=1 puts them.

Two ways in, both in the editor:
- tools/unreal/cabanas.ps1 -Solo Fab (full editor: cabanas_importar.py calls make): turns Nanite off and gives 4 LOD to
  the Megascans meshes with fewer than 3 (tareas-pc 10.5), makes the textured materials of the hut slots
  (/Game/Castro/Fab/M_Fab_<slot>, the instances MI_<slot> of the huts take them as parent, so every hut changes), the
  burnt monte and the straw floor, imports our heather thatch, and then cabanas.ps1 runs terreno.ps1;
- tools/unreal/terreno_nivel.py calls resolve: the ground layer material samples the textures of each layer and the
  plants and rocks take the meshes found.

The pure part has no Unreal in it: "python3 tools/unreal/fab_montar.py --comprobar" checks montaje.json against
fichas.json and the bake (the same check as tools/validar_unreal.py) and tests the folder, texture and LOD rules.
ASCII only in what it writes to the log.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GAME_DIR = os.path.normpath(os.path.join(HERE, "..", "..", "game"))
FAB_SRC = os.path.join(GAME_DIR, "Fuentes", "Fab")
FICHAS = os.path.join(FAB_SRC, "fichas.json")
MONTAJE = os.path.join(FAB_SRC, "montaje.json")
OWN_TEXTURES = os.path.join(GAME_DIR, "Fuentes", "Texturas")
BAKE = os.path.join(GAME_DIR, "Fuentes", "Terreno", "terreno.json")
HUTS = os.path.join(GAME_DIR, "Fuentes", "Cabanas", "manifiesto.json")
INSIDES = os.path.join(GAME_DIR, "Fuentes", "Interiores", "manifiesto.json")
FAB_DIR = "/Game/Castro/Fab"            # our own materials that read Fab textures (Content/Castro/ is not committed)
OWN_TEX_DIR = "/Game/Castro/Texturas"   # our own textures (game/Fuentes/Texturas)
HUT_MATERIALS = "/Game/Castro/Materiales"
# The rocks wear our own material with their photos: the one the Fab window makes came out black on the instances.
# Their average colour is brought to that of the granite with mica of the hill (linear), whatever the photo (rule G).
GRANITE = (0.150, 0.136, 0.108)
ROCK_MATERIAL = FAB_DIR + "/M_Fab_Roca_%d"
MAX_VARIANTS = 4
VERDICT = "FAB"

# ----------------------------------------------------------------------------------------- pure part
WORD = re.compile(r"[A-Za-z0-9]+")
TAIL = re.compile(r"^(\d+k|high|medium|low|standard|nanite|lods?|var\d*|\d+)$", re.IGNORECASE)
QUIXEL_ID = re.compile(r"^[a-z0-9]{5,14}$")
NOT_A_MESH = re.compile(r"(billboard|impostor|_lod\d+$|_pp$|^ucx_|collision)", re.IGNORECASE)
YOUNG = re.compile(r"(sapling|seedling|young|small_?plant)", re.IGNORECASE)
BASE = {"D", "B", "BC", "BASECOLOR", "ALBEDO", "DIFFUSE", "COL", "COLOR", "COLOUR"}
NORMAL = {"N", "NORMAL", "NRM", "NOR", "NORMALS"}
ROUGH = {"R", "ROUGH", "ROUGHNESS"}
PACKED = re.compile(r"^(ORM|ORD|ORDP|ARD|ARM|RMA|ORDA|ORMA|ORDH)$")


def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def words(text):
    return WORD.findall(text)


def ficha_names(ficha, montaje):
    """The names (lists of words) a ficha's folder may carry: its title without "Megaplants:" and the "nombres"."""
    title = ficha["titulo"].split(":", 1)[-1] if ficha["titulo"].lower().startswith("megaplants") else ficha["titulo"]
    names = [words(title)]
    for other in montaje.get("nombres", {}).get(str(ficha["n"]), []):
        if words(other) not in names:
            names.append(words(other))
    return names


def segment_matches(segment, name):
    """True if a folder name is the ficha's name, maybe followed by a Quixel id, a resolution or a variant
    ("Granite_Rock_vdfmdaxdw", "Uncut_Grass_2K"); never a longer title ("Granite_Rock_Face_x" is not "Granite_Rock")."""
    parts = words(segment)
    if len(parts) < len(name) or [p.lower() for p in parts[:len(name)]] != [w.lower() for w in name]:
        return False
    rest = parts[len(name):]
    if len(rest) > 2:
        return False
    return all(TAIL.match(p) or QUIXEL_ID.match(p) for p in rest)


def folder_of(package_path, names):
    """The folder of a package path whose last matching segment is one of the names, or None."""
    segments = package_path.strip("/").split("/")
    for i in range(len(segments) - 1, -1, -1):
        if any(segment_matches(segments[i], name) for name in names):
            return "/" + "/".join(segments[:i + 1])
    return None


def texture_role(asset_name):
    """("base" | "normal" | "rough" | "packed", roughness channel 0-3) of a texture by its suffix, or (None, None)."""
    parts = asset_name.split("_")
    if len(parts) < 2:
        return None, None
    suffix = parts[-1].upper()
    if suffix in BASE:
        return "base", None
    if suffix in NORMAL:
        return "normal", None
    if suffix in ROUGH:
        return "rough", 0
    if PACKED.match(suffix):
        letters = suffix[:-1] if suffix.endswith("P") and len(suffix) == 4 else suffix
        return "packed", letters.index("R")
    return None, None


def sampler_for(compression, srgb):
    """The sampler type a texture sample needs (a mismatch does not compile): by compression and sRGB."""
    name = str(compression).upper()
    if "NORMALMAP" in name:
        return "SAMPLERTYPE_NORMAL"
    if "MASKS" in name:
        return "SAMPLERTYPE_MASKS"
    if "GRAYSCALE" in name:
        return "SAMPLERTYPE_GRAYSCALE" if srgb else "SAMPLERTYPE_LINEAR_GRAYSCALE"
    if "ALPHA" in name:
        return "SAMPLERTYPE_ALPHA"
    return "SAMPLERTYPE_COLOR" if srgb else "SAMPLERTYPE_LINEAR_COLOR"


def lod_plan(triangles, cap, parts):
    """Share of the triangles of each LOD: LOD0 brought down to the cap (if known), the others as "parte" of it."""
    first = 1.0 if not triangles or triangles <= cap else cap / float(triangles)
    return [round(first * p, 4) for p in parts]


def pick_meshes(names, wanted=()):
    """The static meshes of a folder to use as variants: those of "mallas" of montaje.json if they are there; if not, no
    billboards, LOD pieces or pivot painter twins (_PP, the same tree again), grown ones before saplings."""
    if any(n in names for n in wanted):
        return [n for n in wanted if n in names][:MAX_VARIANTS]
    ok = sorted(n for n in names if not NOT_A_MESH.search(n))
    return ([n for n in ok if not YOUNG.search(n)] + [n for n in ok if YOUNG.search(n)])[:MAX_VARIANTS]


def compact(tried):
    """ "5 sin bajar", "6 sin bajar", "18 solo Nanite" -> "5, 6 sin bajar; 18 solo Nanite" (the verdict stays short)."""
    groups = {}
    for text in tried:
        number, _, why = text.partition(" ")
        groups.setdefault(why, []).append(number)
    return "; ".join("%s %s" % (", ".join(numbers), why) for why, numbers in groups.items())


def mesh_kind(where, key=None, forma=None):
    if where == "rocas":
        return "roca"
    return "arbol" if forma in ("arbol", "arbusto") else "mata"


def check(montaje, fichas, bake, hut_slots, inside_slots):
    """montaje.json against fichas.json, the bake and the hut manifests: the problems, as text (empty if right)."""
    out = []
    by_n = {f["n"]: f for f in fichas}
    used = set()

    def numbers(where, entry, kinds):
        for n in entry.get("fichas", []):
            used.add(n)
            ficha = by_n.get(n)
            if ficha is None:
                out.append("%s: la ficha %s no está en fichas.json" % (where, n))
                continue
            if ficha["tipo"] not in kinds:
                out.append("%s: la ficha %d (%s) es %s, no %s" % (where, n, ficha["titulo"], ficha["tipo"], " o ".join(kinds)))
            if not str(ficha.get("revision_iria", {}).get("veredicto", "")).startswith("vale"):
                out.append("%s: la ficha %d no tiene el «vale» de Iria" % (where, n))

    def look(where, entry):
        rep = entry.get("repeticion_m")
        if rep is not None and not (isinstance(rep, (int, float)) and 0.2 <= rep <= 20):
            out.append("%s: repeticion_m debe ir de 0,2 a 20 m" % where)
        tint = entry.get("tinte")
        if tint is not None and (len(tint) != 3 or not all(isinstance(c, (int, float)) and 0.4 <= c <= 1.6 for c in tint)):
            out.append("%s: tinte son tres factores de 0,4 a 1,6" % where)

    layers = [c["capa"] for c in bake.get("capas", [])]
    if set(montaje.get("capas", {})) != set(layers):
        out.append("capas: deben ser las del horneado %s" % sorted(layers))
    for layer, entry in montaje.get("capas", {}).items():
        if not entry.get("fichas"):
            out.append("capas: %s sin ficha" % layer)
        numbers("capa " + layer, entry, ("material",))
        look("capa " + layer, entry)
    burnt = montaje.get("monte_quemado", {})
    if not burnt.get("fichas") or not burnt.get("material"):
        out.append("monte_quemado: sin ficha o sin material")
    numbers("monte quemado", burnt, ("material",))
    species = bake.get("plantas", {}).get("especies", {})
    lost = sorted(set(species) - set(montaje.get("especies", {})))
    if lost:
        out.append("especies del horneado sin fila en montaje.json: %s" % ", ".join(lost))
    for key, entry in montaje.get("especies", {}).items():
        if key not in species:
            out.append("especies: %s no está en el horneado" % key)
        if not entry.get("fichas") and not entry.get("propia"):
            out.append("especies: %s sin ficha ni malla propia" % key)
        numbers("especie " + key, entry, ("3d-model",))
    numbers("hierba suelta", montaje.get("hierba_suelta", {}), ("3d-model",))
    if set(montaje.get("cabanas", {})) != set(hut_slots):
        out.append("cabanas: deben ser los huecos de game/Fuentes/Cabanas %s" % sorted(hut_slots))
    for slot, entry in montaje.get("cabanas", {}).items():
        if not entry.get("fichas") and not entry.get("propia"):
            out.append("cabanas: %s sin ficha ni material propio" % slot)
        numbers("hueco " + slot, entry, ("material",))
        look("hueco " + slot, entry)
        if "T_Cubierta_Brezo" in entry.get("propia", ""):
            for suffix in ("D", "N", "ORM"):
                if not os.path.isfile(os.path.join(OWN_TEXTURES, "T_Cubierta_Brezo_%s.png" % suffix)):
                    out.append("falta game/Fuentes/Texturas/T_Cubierta_Brezo_%s.png: python3 tools/render/cubierta_brezo.py" % suffix)
    for slot, entry in montaje.get("interior", {}).items():
        if slot not in inside_slots:
            out.append("interior: %s no es un hueco de game/Fuentes/Interiores" % slot)
        if not entry.get("material"):
            out.append("interior: %s sin material" % slot)
        numbers("interior " + slot, entry, ("material",))
    groups = bake.get("rocas", {}).get("grupos", {})
    if set(montaje.get("rocas", {})) != set(groups):
        out.append("rocas: deben ser los grupos del horneado %s" % sorted(groups))
    for group, entry in montaje.get("rocas", {}).items():
        if not entry.get("fichas"):
            out.append("rocas: %s sin ficha" % group)
        numbers("rocas " + group, entry, ("3d-model",))
    first = sorted(f["n"] for f in fichas if f.get("prioridad") == 1 and f["n"] not in used)
    if first:
        out.append("fichas de prioridad 1 que no van en ningún sitio: %s" % ", ".join(map(str, first)))
    for n in ("37", "38", "45"):
        if int(n) not in used:
            out.append("la ficha %s (cabañas) no va en ningún hueco" % n)
    lod = montaje.get("lod", {})
    screens, parts = lod.get("pantalla", []), lod.get("parte", [])
    if len(screens) != len(parts) or len(screens) < lod.get("minimo", 3) or screens != sorted(screens, reverse=True) \
            or parts != sorted(parts, reverse=True):
        out.append("lod: pantalla y parte, de más a menos, tantas como el mínimo o más")
    for key in names_without_ficha(montaje, by_n):
        out.append("nombres: la ficha %s no está en fichas.json" % key)
    return out


def names_without_ficha(montaje, by_n):
    return [k for k in montaje.get("nombres", {}) if k != "descripcion" and int(k) not in by_n]


def self_test():
    """The rules of the pure part, on names like those Megascans and Fab give; returns the failures."""
    bad = []
    rock = ["Granite", "Rock"]
    for segment, want in (("Granite_Rock_vdfmdaxdw", True), ("Granite_Rock", True), ("Granite_Rock_2K", True),
                          ("Granite_Rock_Face_ufmkbcnw", False), ("Small_Granite_Rock_xdkbx", False),
                          ("Granite_Rocky_Ground_x1y2z", False), ("Granite_Rock_Medium_tdfvbh2", True)):
        if segment_matches(segment, rock) != want:
            bad.append("segment_matches(%s)" % segment)
    if folder_of("/Game/Fab/Megascans/3D/Granite_Rock_vdfmdaxdw/High", [rock]) != "/Game/Fab/Megascans/3D/Granite_Rock_vdfmdaxdw":
        bad.append("folder_of")
    for name, want in (("T_Uncut_Grass_ue4ndbjn_2K_D", ("base", None)), ("T_Uncut_Grass_2K_N", ("normal", None)),
                       ("T_Mud_ORDp", ("packed", 1)), ("T_X_ARD", ("packed", 1)), ("T_X_ORM", ("packed", 1)),
                       ("T_X_Roughness", ("rough", 0)), ("T_X_BaseColor", ("base", None)), ("T_X_H", (None, None)),
                       ("T_X_RMA", ("packed", 0))):
        if texture_role(name) != want:
            bad.append("texture_role(%s) = %s" % (name, texture_role(name)))
    for comp, srgb, want in (("TC_NORMALMAP", False, "SAMPLERTYPE_NORMAL"), ("TC_MASKS", False, "SAMPLERTYPE_MASKS"),
                             ("TextureCompressionSettings.TC_DEFAULT", True, "SAMPLERTYPE_COLOR"),
                             ("TC_DEFAULT", False, "SAMPLERTYPE_LINEAR_COLOR")):
        if sampler_for(comp, srgb) != want:
            bad.append("sampler_for(%s)" % comp)
    header = bytes([0, 0, 2] + [0] * 9 + [2, 0, 1, 0, 24, 0])
    colour = tga_average(header + bytes([0, 0, 255, 0, 0, 255]))
    if colour is None or abs(colour[0] - 1.0) > 1e-6 or colour[2] > 0.01 or tga_average(b"") is not None:
        bad.append("tga_average")
    if lod_plan(60000, 20000, [1.0, 0.5]) != [0.3333, 0.1667] or lod_plan(None, 20000, [1.0, 0.5]) != [1.0, 0.5]:
        bad.append("lod_plan")
    if compact(["5 sin bajar", "6 sin bajar", "18 solo Nanite"]) != "5, 6 sin bajar; 18 solo Nanite":
        bad.append("compact")
    if pick_meshes(["SM_Alder_Sapling_01", "SM_Alder_01", "SM_Alder_Billboard", "SM_Alder_02"]) != \
            ["SM_Alder_01", "SM_Alder_02", "SM_Alder_Sapling_01"] or \
            pick_meshes(["SM_A", "SM_A_PP", "SM_B"], ["SM_B", "SM_C"]) != ["SM_B"] or pick_meshes(["SM_A", "SM_A_PP"]) != ["SM_A"]:
        bad.append("pick_meshes")
    return bad


def verdict(result):
    """The one line of the log: what is mounted, by kind, and what is missing (with its ficha)."""
    def count(kind):
        group = result.get(kind, {})
        return sum(1 for v in group.values() if v), len(group)
    parts = []
    for kind, label in (("capas", "capas"), ("especies", "especies con ficha"), ("rocas", "grupos de rocas"),
                        ("cabanas", "huecos de cabana con ficha o propio")):
        done, total = count(kind)
        parts.append("%s %d de %d" % (label, done, total))
    parts.append("monte quemado %s" % ("si" if result.get("monte_quemado") else "no"))
    parts.append("suelo con paja %s" % ("si" if result.get("interior", {}).get("suelo") else "no"))
    if result.get("hechos"):
        parts.append("; ".join(result["hechos"]))
    line = "%s: OK %s" % (VERDICT, ", ".join(parts))
    if result.get("faltan"):
        line += " (faltan: %s)" % "; ".join(result["faltan"])
    return line


# ----------------------------------------------------------------------------------------- editor part
def _unreal():
    import unreal  # noqa: PLC0415 - only inside the editor
    return unreal


def log(text):
    _unreal().log("Fab: " + text)


def warn(text):
    _unreal().log_warning("Fab: " + text)


def scan(roots):
    """Every asset under the roots: [(package path, asset name, class name, object path)]."""
    unreal = _unreal()
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for call in ("search_all_assets", "wait_for_completion"):
        try:
            getattr(registry, call)(True) if call == "search_all_assets" else getattr(registry, call)()
        except Exception:  # noqa: BLE001 - older engines
            pass
    out = []
    for root in roots:
        try:
            found = registry.get_assets_by_path(unreal.Name(root), recursive=True)
        except Exception:  # noqa: BLE001
            found = []
        for data in found:
            try:
                cls = str(data.asset_class_path.asset_name)
            except Exception:  # noqa: BLE001 - before 5.1
                cls = str(getattr(data, "asset_class", ""))
            package = str(data.package_name)
            out.append((str(data.package_path), str(data.asset_name), cls, package + "." + str(data.asset_name)))
    return out


def mesh_draw(mesh):
    """(Nanite on, number of LODs, triangles of LOD0 or None) of a static mesh."""
    unreal = _unreal()
    nanite = False
    try:
        nanite = bool(mesh.get_editor_property("nanite_settings").get_editor_property("enabled"))
    except Exception:  # noqa: BLE001
        pass
    lods = 0
    for call in (lambda: mesh.get_num_lods(), lambda: unreal.EditorStaticMeshLibrary.get_lod_count(mesh)):
        try:
            lods = int(call())
            break
        except Exception:  # noqa: BLE001
            continue
    tris = None
    try:
        tris = int(mesh.get_num_triangles(0))
    except Exception:  # noqa: BLE001
        pass
    return nanite, lods, tris


def tga_average(data):
    """The average colour (linear, R G B) of an uncompressed 24 or 32 bit TGA with sRGB values, or None."""
    if len(data) < 18 or data[2] != 2 or data[16] not in (24, 32):
        return None
    step, start = data[16] // 8, 18 + data[0]
    size = (data[12] + 256 * data[13]) * (data[14] + 256 * data[15]) * step
    pixels = data[start:start + size]
    if not pixels:
        return None
    stride = step * max(1, len(pixels) // step // 65521)
    out = []
    for channel in (2, 1, 0):   # the file has them B, G, R
        row = pixels[channel::stride]
        out.append(sum((v / 255.0) ** 2.2 for v in row) / len(row))
    return tuple(max(v, 0.002) for v in out)


def average_colour(path):
    """The average colour of a texture, read from a copy exported to game/Saved/Fab; None (and a warning) if it fails."""
    unreal = _unreal()
    folder = os.path.join(GAME_DIR, "Saved", "Fab")
    os.makedirs(folder, exist_ok=True)
    copy = os.path.join(folder, path.rsplit("/", 1)[-1].split(".")[0] + ".tga")
    try:
        task = unreal.AssetExportTask()
        for prop, value in (("object", unreal.load_asset(path)), ("filename", copy), ("exporter", unreal.TextureExporterTGA()),
                            ("automated", True), ("prompt", False), ("replace_identical", True)):
            task.set_editor_property(prop, value)
        if not unreal.Exporter.run_asset_export_task(task):
            raise RuntimeError("; ".join(str(e) for e in task.get_editor_property("errors")) or "not exported")
        with open(copy, "rb") as f:
            colour = tga_average(f.read())
        os.remove(copy)
        if colour is None:
            raise RuntimeError("not a plain TGA")
    except Exception as error:  # noqa: BLE001 - the layer keeps the colour of the scan
        warn("average colour of %s (%s)" % (path, error))
        return None
    log("average colour of %s: %.3f %.3f %.3f" % ((path.rsplit(".", 1)[-1],) + colour))
    return colour


def find(assets, ficha, montaje):
    """The folder of a ficha among the scanned assets: "anadida.carpeta" of fichas.json first, then by name."""
    carpeta = ficha.get("anadida", {}).get("carpeta", "")
    if carpeta:
        root = "/Game/" + carpeta.split("Content/", 1)[-1].strip("/") if not carpeta.startswith("/Game") else carpeta
        if any(p == root or p.startswith(root + "/") for p, _n, _c, _o in assets):
            return root
    names = ficha_names(ficha, montaje)
    folders = sorted({f for f in (folder_of(p, names) for p, _n, _c, _o in assets) if f})
    return folders


def in_folder(assets, folder, cls):
    return [(n, o) for p, n, c, o in assets if c == cls and (p == folder or p.startswith(folder + "/"))]


def textures_of(assets, folder):
    """{role: (object path, channel)} of the textures of a folder (base needed; normal and roughness if there)."""
    out = {}
    for name, path in sorted(in_folder(assets, folder, "Texture2D")):
        role, channel = texture_role(name)
        if role and role not in out:
            out[role] = (path, channel)
    if "rough" in out and "packed" not in out:
        out["packed"] = out.pop("rough")
    return out if "base" in out else {}


class Resolver:
    """Finds every ficha of montaje.json in the project (one scan) and decides what is used, and why not."""

    def __init__(self, nanite_ok=None, fixing=False):
        self.fixing = fixing    # cabanas.ps1 -Solo Fab: the PVE exports may still carry Nanite; fix_meshes takes it off
        self.montaje = load(MONTAJE)
        self.fichas = {f["n"]: f for f in load(FICHAS)["fichas"]}
        self.nanite_ok = os.environ.get("LETHES_FAB_NANITE") == "1" if nanite_ok is None else nanite_ok
        roots = list(self.montaje["raices"])    # and where the laptop wrote down that a package fell (Content/BlackAlder)
        for ficha in self.fichas.values():
            root = "/Game/" + ficha.get("anadida", {}).get("carpeta", "").split("Content/", 1)[-1].strip("/")
            if root != "/Game/" and not any(root == r or root.startswith(r + "/") for r in roots):
                roots.append(root)
        self.assets = scan(roots)
        self.taken = {}     # folder -> ficha, so that two fichas of the same title get different folders
        self.missing = []
        self.rock_looks = {}    # ficha -> its textures, for make
        log("%d assets under %s" % (len(self.assets), ", ".join(roots)))

    def folder(self, n):
        found = find(self.assets, self.fichas[n], self.montaje)
        if isinstance(found, str):
            return found
        for folder in found:
            if self.taken.get(folder, n) == n:
                self.taken[folder] = n
                return folder
        return None

    def material(self, where, entry):
        """{ficha, textures, repeticion_m, tinte} of the first downloaded ficha of a material list, or None."""
        tried = []
        for n in entry.get("fichas", []):
            folder = self.folder(n)
            if folder is None:
                tried.append("%d sin bajar" % n)
                continue
            textures = textures_of(self.assets, folder)
            if not textures:
                tried.append("%d sin texturas reconocibles en %s" % (n, folder))
                continue
            return {"ficha": n, "carpeta": folder, "texturas": textures, "repeticion_m": entry.get("repeticion_m", 2.0),
                    "tinte": entry.get("tinte", [1.0, 1.0, 1.0])}
        if entry.get("fichas"):
            self.missing.append("%s (%s)" % (where, compact(tried)))
        return None

    def rocks(self, where, entry):
        """The meshes of every ficha of the group that is downloaded: a hill of one repeated boulder is not a hill."""
        found = [self.meshes(where, dict(entry, fichas=[n]), "roca") for n in entry["fichas"]]
        found = [one for one in found if one]
        if not found:
            return None
        materials = [ROCK_MATERIAL % one["ficha"] for one in found for _path in one["mallas"]]
        self.rock_looks.update((one["ficha"], {"texturas": textures_of(self.assets, one["carpeta"]), "repeticion_m": 1.0,
                                               "tinte": entry.get("tinte", [1.0, 1.0, 1.0])}) for one in found)
        return dict(found[0], mallas=[path for one in found for path in one["mallas"]], materiales=materials)

    def meshes(self, where, entry, kind, own_folder=None):
        """{ficha, mallas: [object paths]} of the first ficha with usable static meshes, or None."""
        unreal = _unreal()
        tried = []
        folders = []
        if own_folder:
            first = next((n for n in entry.get("fichas", []) if self.fichas[n].get("nanite_solo")), None)
            folders.append((first or (entry.get("fichas") or [0])[0], own_folder))
        folders += [(n, self.folder(n)) for n in entry.get("fichas", [])]
        for n, folder in folders:
            if folder is None:
                tried.append("%d sin bajar" % n)
                continue
            names = dict(in_folder(self.assets, folder, "StaticMesh"))
            if not names and folder == own_folder:
                continue    # nothing exported from the PVE yet: say only what the fichas say
            chosen = pick_meshes(list(names), entry.get("mallas", ()))
            good, why = [], []
            for name in chosen:
                mesh = unreal.load_asset(names[name])
                if mesh is None:
                    continue
                nanite, lods, _tris = mesh_draw(mesh)
                if nanite and lods <= 1 and not self.nanite_ok and n and self.fichas[n].get("nanite_solo") \
                        and folder != own_folder:
                    why.append("solo Nanite")
                    continue
                if nanite and lods <= 1 and not self.nanite_ok and folder == own_folder and not self.fixing:
                    why.append("exportada con Nanite y sin LOD")
                    continue
                good.append(names[name])
            if good:
                return {"ficha": n, "carpeta": folder, "mallas": good, "tipo": kind, "lod_desde": entry.get("lod_desde", 0)}
            tried.append("%d %s" % (n, ", ".join(sorted(set(why))) or "sin mallas estaticas en " + folder))
        if entry.get("fichas"):
            self.missing.append("%s (%s)" % (where, compact(tried)))
        return None

    def resolve(self):
        m = self.montaje
        bake = load(BAKE)
        species = bake["plantas"]["especies"]
        out = {"capas": {}, "especies": {}, "rocas": {}, "cabanas": {}, "interior": {}, "hechos": [], "faltan": self.missing}
        for layer, entry in m["capas"].items():
            out["capas"][layer] = self.material("capa " + layer, entry)
        out["monte_quemado"] = self.material("monte quemado", m["monte_quemado"])
        for key, entry in m["especies"].items():
            if not entry.get("fichas"):
                continue
            if entry.get("sin_estaciones") and os.environ.get("LETHES_FAB_ARBOLES") != "1":
                # Green all the year: on the 20th of March the alders would be in leaf in a bare wood. Ours follow the
                # day (estaciones_arboles.json) until these do.
                out["especies"][key] = None
                self.missing.append("especie %s (%s con hoja todo el anio: la propia)" % (key, ", ".join(map(str, entry["fichas"]))))
                continue
            group = species.get(key, {})
            own = "%s/%s" % (m["carpeta_megaplants"], group.get("especie", key)) if any(
                self.fichas[n].get("nanite_solo") for n in entry["fichas"]) else None
            out["especies"][key] = self.meshes("especie " + key, entry, mesh_kind("especies", key, group.get("forma")), own)
        for group, entry in m["rocas"].items():
            out["rocas"][group] = self.rocks("rocas " + group, entry)
        for slot, entry in m["cabanas"].items():
            if entry.get("fichas"):
                out["cabanas"][slot] = self.material("hueco " + slot, entry)
            elif "T_Cubierta_Brezo" in entry.get("propia", ""):
                out["cabanas"][slot] = {"ficha": 0, "propia": True, "repeticion_m": entry.get("repeticion_m", 1.0),
                                        "tinte": entry.get("tinte", [1.0, 1.0, 1.0]), "texturas": {}}
            else:
                out["cabanas"][slot] = None
        for slot, entry in m["interior"].items():
            out["interior"][slot] = self.material("interior " + slot, entry)
        loose = [n for n in m["hierba_suelta"]["fichas"] if self.folder(n)]
        out["hierba_suelta"] = loose
        return out


def resolve(nanite_ok=None):
    """For terreno_nivel.py: what is downloaded and usable now (no asset is changed)."""
    return Resolver(nanite_ok).resolve()


# --- the full editor (cabanas.ps1 -Solo Fab) --------------------------------------------------------
def fix_meshes(resolver, result):
    """Megascans meshes without Nanite and with at least the minimum of LODs (tareas-pc 10.5); the Megaplants
    themselves are never touched (only their PVE export). Returns what was done, as text."""
    unreal = _unreal()
    lod = resolver.montaje["lod"]
    sms = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    nanite_off, given = 0, 0
    found = [v for kind in ("especies", "rocas") for v in result[kind].values() if v]
    for entry in found:
        ficha = resolver.fichas.get(entry["ficha"], {})
        for path in entry["mallas"]:
            mesh = unreal.load_asset(path)
            nanite, lods, tris = mesh_draw(mesh)
            if nanite and (not ficha.get("nanite_solo") or entry["carpeta"].startswith(resolver.montaje["carpeta_megaplants"])) \
                    and not resolver.nanite_ok:
                settings = mesh.get_editor_property("nanite_settings")
                settings.set_editor_property("enabled", False)
                try:
                    sms.set_nanite_settings(mesh, settings, True)
                except Exception:  # noqa: BLE001 - older name
                    mesh.set_editor_property("nanite_settings", settings)
                nanite_off += 1
                nanite, lods, tris = mesh_draw(mesh)
            if not nanite and lods < lod["minimo"]:
                cap = lod["tope_lod0"].get(entry["tipo"], 20000)
                options = unreal.EditorScriptingMeshReductionOptions()
                options.set_editor_property("auto_compute_lod_screen_size", False)
                options.set_editor_property("reduction_settings", [
                    unreal.EditorScriptingMeshReductionSettings(percent_triangles=share, screen_size=screen)
                    for share, screen in zip(lod_plan(tris, cap, lod["parte"]), lod["pantalla"])])
                try:
                    sms.set_lods(mesh, options)
                except Exception as error:  # noqa: BLE001
                    warn("%s: set_lods (%s)" % (path, error))
                    continue
                given += 1
            unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    return "Nanite quitado en %d mallas, LOD puestos en %d" % (nanite_off, given)


def _sample(material, texture, x, y, uvs, links):
    unreal = _unreal()
    mel = unreal.MaterialEditingLibrary
    node = mel.create_material_expression(material, unreal.MaterialExpressionTextureSample, x, y)
    node.set_editor_property("texture", texture)
    kind = sampler_for(texture.get_editor_property("compression_settings"), texture.get_editor_property("srgb"))
    node.set_editor_property("sampler_type", getattr(unreal.MaterialSamplerType, kind))
    try:
        node.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    except Exception:  # noqa: BLE001
        pass
    links.append(mel.connect_material_expressions(uvs, "", node, "UVs"))
    return node


THATCH_ROUND = 14  # repeats of the thatch (1 m) round a roof: right half way up, wider at the eave, closer at the top


def textured_material(name, look, folder=FAB_DIR, world=False, vertex_channels=True):
    """M_<name>: base colour texture x Color (the tint), normal and roughness if the ficha has them; UV0 in metres
    over repeticion_m (or the world XY with world=True). With vertex_channels, the hut master's channels: soot R,
    mud G, variation B and the opacity Avance over UV1.u (cabanas_importar.make_master), so MI_<slot> keep working."""
    unreal = _unreal()
    mel = unreal.MaterialEditingLibrary
    library = unreal.EditorAssetLibrary
    path = folder + "/" + name
    if library.does_asset_exist(path):
        library.delete_asset(path)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    links = []
    textures = {role: unreal.load_asset(p) for role, (p, _c) in look["texturas"].items()}
    if vertex_channels:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        material.set_editor_property("opacity_mask_clip_value", 0.5)
    custom = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -1600, 0)
    if world:
        pos = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1900, 0)
        custom.set_editor_property("code", "return P.xy / (100.0 * %.4f);" % look["repeticion_m"])
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", "P")
        custom.set_editor_property("inputs", [pin])
        links.append(mel.connect_material_expressions(pos, "", custom, "P"))
    else:
        uv0 = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1900, 0)
        pins = ["UV"]
        if look.get("vuelta"):
            # A cone: UV0.u is angle x radius, so the strands lean more and more towards the seam at the back. UV1.u is
            # the angle alone (0 in the pieces that are no cone): a whole number of repeats round it, straight down.
            custom.set_editor_property("code", "return float2(Turn.x > 0.0 ? Turn.x * %d : UV.x / %.4f, UV.y / %.4f);" % (look["vuelta"], look["repeticion_m"], look["repeticion_m"]))
            pins.append("Turn")
        else:
            custom.set_editor_property("code", "return UV / %.4f;" % look["repeticion_m"])
        inputs = []
        for pin_name in pins:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", pin_name)
            inputs.append(pin)
        custom.set_editor_property("inputs", inputs)
        links.append(mel.connect_material_expressions(uv0, "", custom, "UV"))
        if look.get("vuelta"):
            around = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1900, 150)
            around.set_editor_property("coordinate_index", 1)
            links.append(mel.connect_material_expressions(around, "", custom, "Turn"))
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    tint = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -1200, -400)
    tint.set_editor_property("parameter_name", "Color")
    tint.set_editor_property("default_value", unreal.LinearColor(*(look["tinte"] + [1.0])))
    base = _sample(material, textures["base"], -1300, -200, custom, links)
    colour = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -1000, -250)
    links.append(mel.connect_material_expressions(base, "RGB", colour, "A"))
    links.append(mel.connect_material_expressions(tint, "", colour, "B"))
    out = colour
    if vertex_channels:
        vc = mel.create_material_expression(material, unreal.MaterialExpressionVertexColor, -1300, 300)
        code = ("float k = lerp(1.0, 0.4, V.r) * lerp(0.85, 1.15, V.b);\n"
                "return lerp(C * k, float3(%.4f, %.4f, %.4f), V.g);" % (0.10, 0.075, 0.05))
        shade = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -700, 0)
        shade.set_editor_property("code", code)
        shade.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for pin_name in ("C", "V"):
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", pin_name)
            pins.append(pin)
        shade.set_editor_property("inputs", pins)
        links.append(mel.connect_material_expressions(colour, "", shade, "C"))
        links.append(mel.connect_material_expressions(vc, "", shade, "V"))
        out = shade
        progress = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -1100, 600)
        progress.set_editor_property("parameter_name", "Avance")
        progress.set_editor_property("default_value", 1.0)
        uv1 = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1100, 750)
        uv1.set_editor_property("coordinate_index", 1)
        mask = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -800, 650)
        mask.set_editor_property("code", "return 0.5 + A - U.x;")
        mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        pins = []
        for pin_name in ("A", "U"):
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", pin_name)
            pins.append(pin)
        mask.set_editor_property("inputs", pins)
        links.append(mel.connect_material_expressions(progress, "", mask, "A"))
        links.append(mel.connect_material_expressions(uv1, "", mask, "U"))
        links.append(mel.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK))
    links.append(mel.connect_material_property(out, "", unreal.MaterialProperty.MP_BASE_COLOR))
    if "normal" in textures:
        normal = _sample(material, textures["normal"], -1300, 100, custom, links)
        links.append(mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL))
    rough_out = None
    if "packed" in textures:
        packed = _sample(material, textures["packed"], -1300, 400, custom, links)
        rough_out = (packed, "RGBA"[look["texturas"]["packed"][1]])
    if rough_out:
        links.append(mel.connect_material_property(rough_out[0], rough_out[1], unreal.MaterialProperty.MP_ROUGHNESS))
    else:
        rough = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -400, 400)
        rough.set_editor_property("parameter_name", "Aspereza")
        rough.set_editor_property("default_value", 0.9)
        links.append(mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS))
    try:
        mel.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    except Exception:  # noqa: BLE001
        pass
    if not all(links):
        raise RuntimeError("%s: %d de %d conexiones" % (name, sum(1 for k in links if k), len(links)))
    mel.recompile_material(material)
    library.save_loaded_asset(material, False)
    return material


def own_thatch(kit):
    """Our heather thatch (game/Fuentes/Texturas) imported into /Game/Castro/Texturas: {role: (path, channel)}."""
    unreal = _unreal()
    unreal.EditorAssetLibrary.make_directory(OWN_TEX_DIR)
    out = {}
    for suffix, kind, role, channel in (("D", "BC", "base", None), ("N", "N", "normal", None), ("ORM", "ORM", "packed", 1)):
        name = "T_Cubierta_Brezo_" + suffix
        kit["import_map"](os.path.join(OWN_TEXTURES, name + ".png"), OWN_TEX_DIR, name, kind)
        out[role] = (OWN_TEX_DIR + "/" + name, channel)
    return out


def reparent(slot, material, tint):
    """MI_<slot> of the huts (cabanas_importar.make_instance) under the textured material: the hut meshes keep their
    reference, so every hut changes. False if the hut materials are not imported yet."""
    unreal = _unreal()
    path = HUT_MATERIALS + "/MI_" + slot
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        return False
    mi = unreal.load_asset(path)
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, material)
    mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(*(tint + [1.0])))
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return True


def dress_fields(kit, look):
    """The soil of the parcels (MI_tierra_labor, tierra cavada) with the clods of the ploughed soil's photo; its colour
    is still the one of the fields. Returns what was done, as text."""
    unreal = _unreal()
    path = HUT_MATERIALS + "/MI_tierra_labor"
    if not look or not unreal.EditorAssetLibrary.does_asset_exist(path):
        return "campos sin terrones"
    photo = look["texturas"]["base"][0]
    average = average_colour(photo)
    if average is None:
        return "campos sin terrones"
    crops = kit["refresh_crops"]()
    mel = unreal.MaterialEditingLibrary
    soil = unreal.load_asset(path)
    mel.set_material_instance_texture_parameter_value(soil, "SueloFoto", unreal.load_asset(photo))
    mel.set_material_instance_vector_parameter_value(soil, "SueloMedia", unreal.LinearColor(*(average + (1.0,))))
    unreal.EditorAssetLibrary.save_loaded_asset(soil, False)
    return "campos con terrones (%d materiales de cultivo)" % crops


def instance(name, material):
    unreal = _unreal()
    path = FAB_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FAB_DIR, unreal.MaterialInstanceConstant,
                                                                 unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, material)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
    return mi


def make(kit):
    """cabanas.ps1 -Solo Fab: fix the meshes, make the materials, write the FAB line; returns it for CABANAS: OK."""
    unreal = _unreal()
    unreal.EditorAssetLibrary.make_directory(FAB_DIR)
    resolver = Resolver(fixing=True)
    result = resolver.resolve()
    result["hechos"].append(fix_meshes(resolver, result))
    result["hechos"].append(dress_fields(kit, result["capas"].get("tierra_de_labor")))
    hut_done, hut_lost = [], []
    for slot, look in result["cabanas"].items():
        if not look:
            continue
        if look.get("propia"):
            look["texturas"] = own_thatch(kit)
            look["vuelta"] = THATCH_ROUND
        material = textured_material("M_Fab_" + slot, look)
        (hut_done if reparent(slot, material, look["tinte"]) else hut_lost).append(slot)
    if hut_lost:
        result["faltan"].append("MI_%s sin importar (primero cabanas.ps1 entero)" % ", MI_".join(hut_lost))
    for n, look in sorted(resolver.rock_looks.items()):
        if look["texturas"]:
            average = average_colour(look["texturas"]["base"][0])
            if average:
                look["tinte"] = [t * min(max(g / a, 0.3), 4.0) for t, g, a in zip(look["tinte"], GRANITE, average)]
            textured_material((ROCK_MATERIAL % n).rsplit("/", 1)[-1], look, vertex_channels=False)
    if result["monte_quemado"]:
        burnt = textured_material("M_Fab_MonteQuemado", result["monte_quemado"], world=True, vertex_channels=False)
        instance(resolver.montaje["monte_quemado"]["material"], burnt)
    for slot, look in result["interior"].items():
        if look:
            floor = textured_material("M_Fab_Interior_" + slot, look)
            instance(resolver.montaje["interior"][slot]["material"], floor)
    unreal.EditorAssetLibrary.save_directory(FAB_DIR, True, True)
    loose = result.get("hierba_suelta", [])
    result["hechos"].append("hierba suelta bajada: %s" % (", ".join(map(str, loose)) or "ninguna"))
    line = verdict(result)
    unreal.log(line)
    return line


# ----------------------------------------------------------------------------------------- command line
def main(argv):
    if "--comprobar" not in argv:
        print("uso: python3 tools/unreal/fab_montar.py --comprobar  (en el editor: cabanas.ps1 -Solo Fab)")
        return 2
    montaje, fichas, bake = load(MONTAJE), load(FICHAS)["fichas"], load(BAKE)
    problems = check(montaje, fichas, bake, list(load(HUTS)["slots"]), list(load(INSIDES)["slots"]))
    problems += ["parte pura: " + p for p in self_test()]
    for p in problems:
        print("FAB: ERROR " + p)
    if problems:
        return 1
    used = sorted({n for part in ("capas", "especies", "cabanas", "interior", "rocas") for e in montaje[part].values()
                   for n in e.get("fichas", [])} | set(montaje["monte_quemado"]["fichas"]) | set(montaje["hierba_suelta"]["fichas"]))
    print("FAB: montaje al dia: %d capas, %d especies, %d huecos de cabana, %d grupos de rocas; %d de %d fichas en uso; "
          "parte pura probada" % (len(montaje["capas"]), len(montaje["especies"]), len(montaje["cabanas"]),
                                  len(montaje["rocas"]), len(used), len(fichas)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
