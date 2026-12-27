"""The provisional clothes of the people in Unreal (docs/arte/demo-arte.md point 5; docs/tareas-pc.md 3.37).

Run with tools/unreal/cabanas.ps1 -Solo Ropa (a few minutes). From game/Fuentes/Ropa (tools/render/ropa_maniqui.py):
1. writes the reference pose of SKM_Manny_Simple and SKM_Quinn_Simple (every bone, in the mesh's space) to
   game/Fuentes/Ropa/esqueleto_pc.json, so that the cloud can check the fit and, if this script cannot make the
   skeletal meshes, make skinned FBX on that exact skeleton (plan B; only joint positions, no mesh of Epic);
2. makes M_Lethes_Ropa (masked, two-sided, with LethesFundido; the wool and its pattern drawn from the position at
   rest, CLOTH_CODE) and its instances MI_Ropa_Cinto, MI_Ropa_Faja and MI_Ropa_Bronce in /Game/Castro/Ropa;
3. for each garment: imports the FBX as a static mesh, moves its vertices from the joints of the stand-in (manifest)
   to the real ones of the mannequin (ropa_ajuste.py), takes the skin weights from the mannequin's body (Geometry
   Script), applies the rules of the manifest and makes /Game/Castro/Ropa/SKM_Ropa_<name> on the mannequin's
   skeleton, with its materials by slot, three LOD by reduction and no Nanite (0090).
ALethesPerson puts them on each person as followers of the body (SetLeaderPoseComponent, LethesPersonClothes.cpp).
The calls of Geometry Script are tried by name in every class that has them (the names changed between 5.4 and 5.9):
whatever does not exist is said in the log, and the verdict line says how far it got.
"""
import json
import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import ropa_ajuste  # noqa: E402

FOLDER = "/Game/Castro/Ropa"
TEMP = "/Game/Castro/Ropa/Fuentes"

# The wool of M_Lethes_Ropa, in centimetres of the mannequin at rest (pre-skinned position; it looks along +Y).
# Dibujo: 0 plain, 1 bands, 2 checks of two threads, 3 a border at the hem (the manifest, "dibujos"). Bajo: the hem.
# Uneven dye and wear from a coarse noise; mud at the hem; LethesFundido drops pixels (the far trips of the people).
CLOTH_CODE = """
float3 P = Reposo;
float Around = atan2(P.x, P.y) * 20.0;
float Up = P.z - Bajo;
float Pattern = 0.0;
if (Dibujo > 0.5 && Dibujo < 1.5) { Pattern = step(frac((Up - 4.0) / 16.0), 0.2); }
else if (Dibujo > 1.5 && Dibujo < 2.5) { Pattern = 0.5 * (step(0.5, frac(Around / 10.0)) + step(0.5, frac(Up / 10.0))); }
else if (Dibujo > 2.5) { Pattern = max(step(Up, 7.0) * step(-3.0, Up), step(abs(Up - 9.5), 0.8)); }
float3 Colour = lerp(Lana, Lana2, Pattern);
float3 C = floor(P * 0.05);
float Blotch = frac(sin(dot(C, float3(12.9898, 78.233, 37.719))) * 43758.5453);
float Grey = dot(Colour, float3(0.333, 0.333, 0.334));
Colour = lerp(Colour, float3(Grey * 1.25, Grey * 1.2, Grey * 1.15), Gastado * Blotch);
float Thread = 0.92 + 0.08 * frac(sin(dot(floor(P * 3.0), float3(39.346, 11.135, 83.155))) * 24634.6345);
Colour *= Thread;
Colour = lerp(Colour, Colour * float3(0.6, 0.52, 0.42), Barro * (1.0 - smoothstep(0.0, 14.0, Up)));
uint2 At = uint2(Parameters.SvPosition.xy);
const float Order[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
float Seen = LethesFundido >= 0.999 ? 1.0 : step((Order[(At.x & 3u) + 4u * (At.y & 3u)] + 0.5) / 16.0, LethesFundido);
return float4(Colour, Seen);
"""


def srgb(hexrgb):
    values = [int(hexrgb[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    r, g, b = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in values]
    return unreal.LinearColor(r, g, b, 1.0)


# ------------------------------------------------------------------------------------- Geometry Script by name
def gs(name):
    """The function `name` of whichever GeometryScript class has it (unreal.GeometryScript_*), or None."""
    for attr in dir(unreal):
        if not attr.startswith("GeometryScript"):
            continue
        cls = getattr(unreal, attr, None)
        if cls is not None and hasattr(cls, name):
            return getattr(cls, name)
    return None


def need(name, kit):
    fn = gs(name)
    if fn is None:
        raise kit["Failure"]("Geometry Script sin %s (activa el complemento GeometryScripting; docs/tareas-pc.md 3.37)" % name)
    return fn


def first_result(value):
    """Many Geometry Script calls return (result, outcome) or a lone result."""
    if isinstance(value, tuple) and value:
        return value[0]
    return value


def vectors_of(vector_list, kit):
    to_array = need("convert_vector_list_to_array", kit)
    return [(v.x, v.y, v.z) for v in first_result(to_array(vector_list))]


def vector_list(points, kit):
    to_list = need("convert_array_to_vector_list", kit)
    return first_result(to_list([unreal.Vector(*p) for p in points]))


# --------------------------------------------------------------------------------------------- the skeleton
def find_bodies(manifest, kit):
    """The mannequins of the pack (maniqui.ps1) under /Game/Characters, by the names of the manifest."""
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    try:
        registry.scan_paths_synchronous(["/Game/Characters"], True)
    except Exception as error:  # noqa: BLE001
        kit["warn"]("Ropa: scan_paths_synchronous (%s)" % error)
    assets = registry.get_assets_by_path("/Game/Characters", recursive=True)
    by_name = {str(a.asset_name): a for a in assets}
    bodies = {}
    for key, body in manifest["cuerpos"].items():
        for name in body["mallas"]:
            if name in by_name:
                bodies[key] = by_name[name].get_asset()
                break
        if key not in bodies:
            raise kit["Failure"]("no hay %s en /Game/Characters: tools/unreal/maniqui.ps1" % " ni ".join(body["mallas"]))
    return bodies


def reference_pose(mesh, kit):
    """Every bone of the mesh in its own space at rest: name -> (location in cm, rotation as x, y, z, w)."""
    skeleton = kit["skeleton_of"](mesh)
    ext = getattr(unreal, "AnimPoseExtensions", None)
    if ext is None:
        raise kit["Failure"]("Ropa: no hay unreal.AnimPoseExtensions para leer la pose de referencia")
    pose = ext.get_reference_pose(skeleton)
    space = unreal.AnimPoseSpaces.WORLD
    out = {}
    for bone in ext.get_bone_names(pose):
        t = ext.get_ref_bone_pose(pose, bone, space)
        loc, rot = t.translation, t.rotation
        out[str(bone)] = dict(pos=[round(loc.x, 3), round(loc.y, 3), round(loc.z, 3)],
                              rot=[round(rot.x, 6), round(rot.y, 6), round(rot.z, 6), round(rot.w, 6)])
    return skeleton, out


# --------------------------------------------------------------------------------------------- the materials
def make_materials(manifest, kit):
    expression, connect, parameter = kit["expression"], kit["connect"], kit["parameter"]
    mel = unreal.MaterialEditingLibrary
    material = kit["new_material"]("M_Lethes_Ropa", FOLDER)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    kit["allow_use"](material, "MATUSAGE_SKELETAL_MESH")
    rest = expression(material, unreal.MaterialExpressionPreSkinnedPosition, -1300, 0)
    across = expression(material, unreal.MaterialExpressionVertexInterpolator, -1000, 0)
    connect(rest, "", across, "")
    vector, scalar = unreal.MaterialExpressionVectorParameter, unreal.MaterialExpressionScalarParameter
    inputs = [("Reposo", across)]
    rows = ((vector, "Lana", srgb("6b4f37")), (vector, "Lana2", srgb("4a3628")), (scalar, "Dibujo", 0.0),
            (scalar, "Bajo", 30.0), (scalar, "Gastado", 0.25), (scalar, "Barro", 0.5), (scalar, "LethesFundido", 1.0))
    for row, (cls, name, value) in enumerate(rows):
        inputs.append((name, parameter(material, cls, name, value, -1000, 150 + 180 * row)))
    custom = expression(material, unreal.MaterialExpressionCustom, -500, 0)
    pins = []
    for name, _source in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    custom.set_editor_property("inputs", pins)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property("code", CLOTH_CODE.strip())
    for name, source in inputs:
        connect(source, "", custom, name)
    for prop, channels in ((unreal.MaterialProperty.MP_BASE_COLOR, "rgb"), (unreal.MaterialProperty.MP_OPACITY_MASK, "a")):
        mask = expression(material, unreal.MaterialExpressionComponentMask, -200, 0 if channels == "rgb" else 200)
        for channel in "rgba":
            mask.set_editor_property(channel, channel in channels)
        connect(custom, "", mask, "")
        mel.connect_material_property(mask, "", prop)
    for name, value, prop, y in (("Aspereza", 0.92, unreal.MaterialProperty.MP_ROUGHNESS, 400),
                                 ("Metal", 0.0, unreal.MaterialProperty.MP_METALLIC, 560)):
        node = parameter(material, scalar, name, value, -200, y)
        mel.connect_material_property(node, "", prop)
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)
    colours = manifest["colores"]
    looks = {"Cinto": dict(Lana=colours["cuero"], Aspereza=0.7, Gastado=0.15),
             "Faja": dict(Lana=colours["lana_tenida"]["teja"], Aspereza=0.92),
             "Bronce": dict(Lana=colours["bronce"], Aspereza=0.45, Metal=1.0, Gastado=0.0, Barro=0.0)}
    out = {"Lana": material}
    for slot, look in looks.items():
        mi = kit["new_instance"]("MI_Ropa_" + slot, FOLDER, material)
        for key, value in look.items():
            if isinstance(value, str):
                mel.set_material_instance_vector_parameter_value(mi, key, srgb(value))
                mel.set_material_instance_vector_parameter_value(mi, "Lana2", srgb(value))
            else:
                mel.set_material_instance_scalar_parameter_value(mi, key, value)
        unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
        out[slot] = mi
    return out


# ----------------------------------------------------------------------------------------------- a garment
def weights_by_rules(mesh, rules, rest_z, kit):
    """The rules of the manifest on the weights already on the mesh (bones folded, the skirt shared)."""
    get_w, set_w = need("get_vertex_bone_weights", kit), need("set_vertex_bone_weights", kit)
    info = need("get_all_bones_info", kit)
    bones = first_result(info(mesh))
    index = {str(b.name): int(b.index) for b in bones}
    name = {i: n for n, i in index.items()}
    for vid, z in enumerate(rest_z):
        got = get_w(mesh, vid)
        weights = first_result(got)
        d = {name.get(int(w.bone_index), ""): float(w.weight) for w in weights}
        d.pop("", None)
        d = ropa_ajuste.apply_rules(d, z, rules)
        out = []
        for bone, w in d.items():
            if bone in index:
                bw = unreal.GeometryScriptBoneWeight()
                bw.set_editor_property("bone_index", index[bone])
                bw.set_editor_property("weight", w)
                out.append(bw)
        set_w(mesh, vid, out)


def weights_by_segments(mesh, points, joints, rules, rest_z, kit):
    """The fallback: weights from the distance to the bones of the mannequin, then the rules."""
    set_w = need("set_vertex_bone_weights", kit)
    bones = first_result(need("get_all_bones_info", kit)(mesh))
    index = {str(b.name): int(b.index) for b in bones}
    fit = ropa_ajuste.Fit(joints, joints)
    for vid, (p, z) in enumerate(zip(points, rest_z)):
        d = ropa_ajuste.apply_rules(ropa_ajuste.segment_weights(p, joints, fit), z, rules)
        out = []
        for bone, w in d.items():
            if bone in index:
                bw = unreal.GeometryScriptBoneWeight()
                bw.set_editor_property("bone_index", index[bone])
                bw.set_editor_property("weight", w)
                out.append(bw)
        set_w(mesh, vid, out)


def joints_cm(pose, names):
    return {n: tuple(pose[n]["pos"]) for n in names if n in pose}


def make_lods(skm, manifest, kit):
    """Three LOD by reduction (the shares and screen sizes of the manifest); without Nanite."""
    lod = manifest["lod"]
    try:
        nanite = skm.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", False)
        skm.set_editor_property("nanite_settings", nanite)
    except Exception:  # noqa: BLE001 - no Nanite settings on skeletal meshes in this version
        pass
    sms = kit["subsystem"]("SkeletalMeshEditorSubsystem")
    if sms is None or not hasattr(sms, "regenerate_lod"):
        kit["warn"]("Ropa: %s sin LOD (no hay SkeletalMeshEditorSubsystem.regenerate_lod)" % skm.get_name())
        return 1
    sms.regenerate_lod(skm, len(lod["porcentaje"]), False, False)
    try:
        infos = list(skm.get_editor_property("lod_info"))
        for k, info in enumerate(infos):
            red = info.get_editor_property("reduction_settings")
            red.set_editor_property("num_of_triangles_percentage", lod["porcentaje"][k] / 100.0)
            info.set_editor_property("reduction_settings", red)
            screen = info.get_editor_property("screen_size")
            screen.set_editor_property("default", lod["pantalla"][k])
            info.set_editor_property("screen_size", screen)
        skm.set_editor_property("lod_info", infos)
        sms.regenerate_lod(skm, len(lod["porcentaje"]), True, False)
    except Exception as error:  # noqa: BLE001
        kit["warn"]("Ropa: %s, los LOD con la reduccion por defecto (%s)" % (skm.get_name(), error))
    return kit["skeletal_lod_count"](skm) or len(lod["porcentaje"])


def make_piece(piece, manifest, bodies, poses, materials, kit):
    source = os.path.join(kit["GAME_DIR"], "Fuentes", "Ropa", piece["fbx"])
    static = kit["import_fbx"](source, TEMP, piece["fbx"][:-4])
    key = piece["cuerpo"]
    body_mesh = bodies[key]
    skeleton, pose = poses[key]
    src = {k: tuple(v) for k, v in manifest["cuerpos"][key]["articulaciones"].items()}
    dst = joints_cm(pose, ropa_ajuste.JOINTS)
    lost = [j for j in ropa_ajuste.JOINTS if j not in dst]
    if lost:
        raise kit["Failure"]("%s: el maniqui no tiene los huesos %s" % (body_mesh.get_name(), ", ".join(lost)))
    garment = unreal.DynamicMesh()
    copy_static = need("copy_mesh_from_static_mesh", kit)
    kit["first_working"]("Ropa %s: malla" % piece["nombre"], [
        ("copy_mesh_from_static_mesh", lambda: copy_static(static, garment, unreal.GeometryScriptCopyMeshFromAssetOptions(),
                                                           unreal.GeometryScriptMeshReadLOD()))])
    rest = vectors_of(first_result(need("get_all_vertex_positions", kit)(garment)), kit)
    moved = ropa_ajuste.move(rest, src, dst, manifest.get("holgura_cm", 0.0))
    need("set_all_mesh_vertex_positions", kit)(garment, vector_list(moved, kit))
    rest_z = [p[2] for p in rest]
    body = unreal.DynamicMesh()
    copy_skel = need("copy_mesh_from_skeletal_mesh", kit)
    kit["first_working"]("Ropa %s: cuerpo" % piece["nombre"], [
        ("copy_mesh_from_skeletal_mesh", lambda: copy_skel(body_mesh, body, unreal.GeometryScriptCopyMeshFromAssetOptions(),
                                                           unreal.GeometryScriptMeshReadLOD()))])
    copy_bones = gs("copy_bones_from_mesh")
    if copy_bones is not None:
        copy_bones(body, garment)
    transfer = gs("transfer_bone_weights_from_mesh")
    how = "transferidos"
    try:
        if transfer is None:
            raise kit["Failure"]("no hay transfer_bone_weights_from_mesh")
        transfer(body, garment, unreal.GeometryScriptTransferBoneWeightsOptions())
        weights_by_rules(garment, piece["pesos"], rest_z, kit)
    except Exception as error:  # noqa: BLE001 - the fallback keeps the garment usable
        kit["warn"]("Ropa %s: pesos por distancia a los huesos (%s)" % (piece["nombre"], error))
        weights_by_segments(garment, moved, dst, piece["pesos"], rest_z, kit)
        how = "por huesos"
    create = need("create_new_skeletal_mesh_asset_from_mesh", kit)
    path = "%s/%s" % (FOLDER, piece["asset"])
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    skm = first_result(create(garment, skeleton, path, unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()))
    if not isinstance(skm, unreal.SkeletalMesh):
        skm = unreal.load_asset(path)
    if not isinstance(skm, unreal.SkeletalMesh):
        raise kit["Failure"]("%s: no se creo la malla con esqueleto" % path)
    slots = [str(m.get_editor_property("material_slot_name")) for m in static.get_editor_property("static_materials")]
    skm.set_editor_property("materials", [unreal.SkeletalMaterial(material_interface=materials.get(s, materials["Lana"]),
                                                                  material_slot_name=s) for s in slots])
    lods = make_lods(skm, manifest, kit)
    unreal.EditorAssetLibrary.save_loaded_asset(skm, False)
    unreal.EditorAssetLibrary.delete_asset(static.get_path_name().split(".")[0])
    kit["log"]("Ropa %s: %d vertices, pesos %s, %d LOD, slots %s" % (piece["asset"], len(rest), how, lods, ",".join(slots)))
    return how, lods


def make(kit):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals). Returns the verdict text."""
    with open(os.path.join(kit["GAME_DIR"], "Fuentes", "Ropa", "manifiesto.json"), encoding="utf-8") as f:
        manifest = json.load(f)
    library = unreal.EditorAssetLibrary
    library.make_directory(FOLDER)
    library.make_directory(TEMP)
    bodies = find_bodies(manifest, kit)
    poses, dump = {}, {}
    for key, mesh in bodies.items():
        skeleton, pose = reference_pose(mesh, kit)
        poses[key] = (skeleton, pose)
        dump[key] = dict(malla=mesh.get_name(), huesos=pose)
        far = [abs(a - b) for j in ropa_ajuste.JOINTS if j in pose
               for a, b in zip(pose[j]["pos"], manifest["cuerpos"][key]["articulaciones"][j])]
        kit["log"]("Ropa: %s, %d huesos; las articulaciones del sustituto difieren hasta %.1f cm" % (
            mesh.get_name(), len(pose), max(far) if far else -1))
    with open(os.path.join(kit["GAME_DIR"], "Fuentes", "Ropa", "esqueleto_pc.json"), "w", encoding="utf-8") as f:
        json.dump(dict(que="Pose de referencia de los maniquíes de Epic (posición y giro de cada hueso en el espacio de "
                           "la malla, cm), leída por tools/unreal/ropa_crear.py; solo números, ninguna malla",
                       cuerpos=dump), f, ensure_ascii=False, indent=1)
        f.write("\n")
    materials = make_materials(manifest, kit)
    done = []
    for piece in manifest["piezas"]:
        done.append(make_piece(piece, manifest, bodies, poses, materials, kit))
    library.save_directory(FOLDER, True, True)
    how = sorted({h for h, _l in done})
    return "%d prendas en %s (pesos %s; LOD %s)" % (len(done), FOLDER, " y ".join(how),
                                                  ",".join(str(l) for _h, l in done))


if __name__ == "__main__":
    print(__doc__)
