"""Unreal editor script: import the interface kit (game/Fuentes/Interfaz, tools/render/interfaz_kit.py;
docs/tareas-pc.md 3.26) and the fonts of the mock-up, and make one Slate brush asset per piece with the 9-slice
margins of the manifest, so Antia only has to pick brushes in the widgets.

Run it through tools/unreal/interfaz.ps1, which launches
  UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<this file>

What it does (it can be run again: it replaces what it made the time before):
1. every PNG of the manifest into /Game/Interfaz/Texturas/T_<piece>, as an interface texture: texture group UI,
   no mipmaps, compression UserInterface2D (RGBA) (TC_EDITOR_ICON in Python), sRGB, never streamed;
2. one SlateBrushAsset /Game/Interfaz/Pinceles/SB_<piece> per piece: image size = "tamano" of the manifest
   (design px; the PNG is at 2x), Draw As Box ("caja"), Border ("borde"), Image ("imagen") or Image with tiling
   ("mosaico": Both for the paper, Horizontal for the bands); Margin = "margen_uv" (FSlateBrush takes fractions);
3. the fonts (Marcellus SC, Alegreya Sans, Alegreya; SIL OFL) into /Game/Interfaz/Fuentes as font faces;
4. the cursors (cursor_*.png and @2x) are copied to game/Content/Slate/Cursors for the hardware cursor
   (Project Settings > User Interface > Hardware Cursors; tareas-pc 3.26);
5. the provisional portraits of the cards (game/Fuentes/Retratos, tools/render/retratos_ficha.py) into
   /Game/Interfaz/Retratos/T_retrato_<name>, as interface textures (no brushes: the ring is the brush);
6. one line: "INTERFAZ: OK ..." or "INTERFAZ: ERROR ...".
Not tested in Unreal yet (written in the cloud): if the brush factory is not exposed to Python, the textures
still come in and the line says how many brushes were made; the brushes can then be set by hand in UMG with the
numbers of the manifest.
"""
import json
import os
import shutil

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
KIT = os.path.join(ROOT, "game", "Fuentes", "Interfaz")
FONTS = os.path.join(ROOT, "tools", "render", "maqueta_menus", "fuentes")
CURSORS = os.path.join(ROOT, "game", "Content", "Slate", "Cursors")
TEX_DIR, BRUSH_DIR, FONT_DIR = "/Game/Interfaz/Texturas", "/Game/Interfaz/Pinceles", "/Game/Interfaz/Fuentes"
PORTRAITS = os.path.join(ROOT, "game", "Fuentes", "Retratos")
PORTRAIT_DIR = "/Game/Interfaz/Retratos"
FONT_FILES = ("MarcellusSC-Regular.ttf", "AlegreyaSans-Regular.ttf", "AlegreyaSans-Medium.ttf",
              "AlegreyaSans-Italic.ttf", "Alegreya-Variable.ttf")


def log(text):
    unreal.log("Interfaz: " + text)


def warn(text):
    unreal.log_warning("Interfaz: " + text)


def import_files(files, folder, names):
    tasks = []
    for path, name in zip(files, names):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    return [unreal.load_asset(f"{folder}/{n}") for n in names]


def as_ui_texture(tex):
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("never_stream", True)
    unreal.EditorAssetLibrary.save_loaded_asset(tex)


def make_brush(piece, tex, tools):
    name = "SB_" + piece["nombre"]
    path = f"{BRUSH_DIR}/{name}"
    # A second run fills the brush again: in the 5.9 a deleted one still blocks its name in the same session.
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.load_asset(path)
    else:
        asset = tools.create_asset(name, BRUSH_DIR, unreal.SlateBrushAsset, unreal.SlateBrushAssetFactory())
    if asset is None:
        return False
    brush = unreal.SlateBrush()
    brush.set_editor_property("resource_object", tex)
    w, h = piece["tamano"]
    brush.set_editor_property("image_size", unreal.Vector2D(w, h))
    draw = piece["dibujo"]
    if draw in ("caja", "borde"):
        l, t, r, b = piece["margen_uv"]
        brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX if draw == "caja"
                                  else unreal.SlateBrushDrawType.BORDER)
        brush.set_editor_property("margin", unreal.Margin(l, t, r, b))
    else:
        brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
        if draw == "mosaico":
            both = piece["nombre"] == "papel_grano"
            brush.set_editor_property("tiling", unreal.SlateBrushTileType.BOTH if both
                                      else unreal.SlateBrushTileType.HORIZONTAL)
    asset.set_editor_property("brush", brush)
    unreal.EditorAssetLibrary.save_loaded_asset(asset)
    return True


def main():
    errors = []
    with open(os.path.join(KIT, "manifiesto.json"), encoding="utf-8") as fh:
        doc = json.load(fh)
    pieces = [p for p in doc["piezas"] if p["dibujo"] != "cursor"]
    files = [os.path.join(KIT, p["archivo"]) for p in pieces]
    missing = [f for f in files if not os.path.isfile(f)]
    if missing:
        errors.append(f"faltan {len(missing)} PNG (el primero, {missing[0]})")
    textures = import_files(files, TEX_DIR, ["T_" + p["nombre"] for p in pieces])
    made = 0
    for piece, tex in zip(pieces, textures):
        if tex is None:
            errors.append(f"no se importó {piece['archivo']}")
            continue
        as_ui_texture(tex)
        size = (tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
        if list(size) != piece["png"]:
            errors.append(f"{piece['nombre']} mide {size}, el manifiesto dice {piece['png']}")
        made += 1
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    brushes = 0
    try:
        for piece, tex in zip(pieces, textures):
            if tex is not None and make_brush(piece, tex, tools):
                brushes += 1
    except Exception as exc:  # the factory may not be exposed: the textures are what matters
        warn(f"Warning: los pinceles no se pudieron crear desde Python ({exc}); van a mano con el manifiesto")
    if brushes != len(pieces):
        errors.append(f"solo {brushes} de {len(pieces)} pinceles")
    fonts = import_files([os.path.join(FONTS, f) for f in FONT_FILES], FONT_DIR,
                         [os.path.splitext(f)[0].replace("-", "_") for f in FONT_FILES])
    # import_files leaves the assets in memory (as_ui_texture saves the textures): the fonts are saved here
    font_count = sum(1 for f in fonts if f is not None and unreal.EditorAssetLibrary.save_loaded_asset(f, False))
    if font_count != len(FONT_FILES):
        errors.append(f"solo {font_count} de {len(FONT_FILES)} fuentes")
    os.makedirs(CURSORS, exist_ok=True)
    cursors = 0
    for piece in doc["piezas"]:
        if piece["dibujo"] != "cursor":
            continue
        for key in ("archivo", "archivo_1x"):
            shutil.copyfile(os.path.join(KIT, piece[key]), os.path.join(CURSORS, piece[key]))
            cursors += 1
    # The provisional portraits of the cards (tools/render/retratos_ficha.py), as interface textures too.
    portraits = 0
    if os.path.isfile(os.path.join(PORTRAITS, "manifiesto.json")):
        with open(os.path.join(PORTRAITS, "manifiesto.json"), encoding="utf-8") as fh:
            faces = json.load(fh)["retratos"]
        texs = import_files([os.path.join(PORTRAITS, f["archivo"]) for f in faces], PORTRAIT_DIR,
                            ["T_" + f["nombre"] for f in faces])
        for tex in texs:
            if tex is not None:
                as_ui_texture(tex)
                portraits += 1
        if portraits != len(faces):
            errors.append(f"solo {portraits} de {len(faces)} retratos")
    if errors:
        unreal.log_error("INTERFAZ: ERROR " + "; ".join(errors[:5]))
    else:
        unreal.log(f"INTERFAZ: OK {made} texturas, {brushes} pinceles, {font_count} fuentes, {cursors} cursores, "
                  f"{portraits} retratos")


main()
