"""The mountain that comes back and burns (ALethesMountain, docs/tareas-pc.md 3.40), by script and with nothing to download.

- T_Monte: the mask as it is before the game writes its own (every scrub as baked, nothing burnt).
- FOLLOW_CODE, GROWN and CHARRED: what the scrub of arboles_crear.py does with the mask.
- M_Lethes_Quemado: the burnt ground, one decal over the relief: black with ash and bare earth, the edge of the fire
  while it runs, and the new green of the weeks after (monte.md 3.6: some 20 days black, then green).
- M_Lethes_Llama: a flame on a card that turns to the camera.

  cabanas.ps1 -Solo Monte,Arboles
"""
import os
import struct
import zlib

FOLDER = "/Game/Castro/Monte"
MASK = "T_Monte"
AS_BAKED = 204                                      # LethesMountain.cpp: HeightRange 1.25, a height of 1
FRAME = (-92100.0, -60100.0, 201600.0, 201600.0)    # the crop (cm): west, north, width, height; the game gives its own
BLACK_SHARE = 0.6                                   # LethesMountain.cpp, BlackShare

# The mask at the foot of a plant: x, how tall (1 as baked), and y, how burnt now (0 to 1).
FOLLOW_CODE = """float2 at = (Foot.xy - Recorte.xy) / Recorte.zw;
if (any(at < 0.0) || any(at > 1.0)) return float2(1.0, 0.0);
float4 m = Monte.SampleLevel(MonteSampler, at, 0);
float reached = step(m.r, Frente);
return float2(lerp(m.b, m.g, reached) * 1.25, m.a * reached);"""
GROWN = "return (Foot - P) * (1.0 - Mask.x);"
CHARRED = "smoothstep(%.2f, 1.0, Burnt)" % BLACK_SHARE

GROUND_START = """struct F
{
    static float Hash(float2 i) { i -= 289.0 * floor(i / 289.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 4375.8545); }
    static float Noise(float2 q)
    {
        float2 i = floor(q);
        float2 f = q - i;
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y);
    }
};
float2 p = P.xy;
float wide = F::Noise(p / 900.0);
float mid = F::Noise(p / 210.0 + 17.0);
float fine = F::Noise(p / 34.0 + 5.0);
// The edge wanders some metres, so that the cells are not seen.
float2 stray = (float2(F::Noise(p / 700.0 + 31.0), F::Noise(p / 700.0 + 71.0)) - 0.5) * 800.0 + (float2(mid, F::Noise(p / 210.0 + 51.0)) - 0.5) * 400.0;
float2 at = (p + stray - Recorte.xy) / Recorte.zw;
if (any(at < 0.0) || any(at > 1.0)) return 0.0;
float4 m = Monte.SampleLevel(MonteSampler, at, 0);
"""

GROUND_CODE = GROUND_START + """float reached = m.a * step(m.r, Frente);
// The mask runs from black to nothing at the edge of a patch: there it is still black, not the green of the weeks after.
float top = 0.0;
for (int k = 0; k < 4; ++k)
    top = max(top, Monte.SampleLevel(MonteSampler, at + float2(k & 1 ? 1.0 : -1.0, k & 2 ? 1.0 : -1.0) * 400.0 / Recorte.zw, 0).a);
bool edge = max(top, m.a) > 0.9;
float black = edge ? smoothstep(0.25, 0.7, reached) : 0.0;
float green = edge ? 0.0 : saturate(reached / BLACK);
float lumps = 0.45 * wide + 0.35 * mid + 0.2 * fine;
// Black stubble, grey ash where the scrub was thick and earth between; some tufts the fire went round.
float3 soot = lerp(float3(0.010, 0.0095, 0.009), float3(0.030, 0.027, 0.024), fine);
float3 colour = lerp(soot, float3(0.115, 0.110, 0.103), smoothstep(0.55, 0.95, 0.6 * mid + 0.4 * wide) * (0.2 + 0.8 * fine) * 0.55);
colour = lerp(colour, float3(0.072, 0.050, 0.034), smoothstep(0.60, 0.80, wide) * 0.45);
float cover = black * lerp(0.97, 0.55, smoothstep(0.64, 0.86, lumps));
colour = lerp(colour, float3(0.090, 0.150, 0.030) * (0.75 + 0.5 * fine), green / max(green + black, 0.001));
cover = max(cover, green * (0.35 + 0.45 * mid));
return float4(colour, cover);""".replace("BLACK", "%.2f" % BLACK_SHARE)

# The embers behind the edge of the fire: bright at the edge, broken, gone some metres behind.
EMBER_CODE = GROUND_START + """if (m.r < 0.006 || Frente <= 0.0 || Frente >= 1.0) return 0.0;
float behind = (Frente - m.r) * 255.0;
float line_ = smoothstep(-0.3, 0.1, behind) * (1.0 - smoothstep(0.1, 1.6, behind));
float beds = smoothstep(0.62, 0.85, mid) * smoothstep(0.0, 0.5, behind) * (1.0 - smoothstep(1.0, 7.0, behind)) * 0.35;
float beat = 0.75 + 0.25 * sin(Hora * 5.0 + 40.0 * fine);
return float3(1.0, 0.28, 0.05) * (line_ * smoothstep(0.25, 0.6, fine) * 7.0 + beds * fine * 3.0) * beat;"""

# A flame: the card stands on the ground, two metres across at a size of 1, and turns about its foot to the camera.
FLAME_STAND = """float2 side = normalize(float2(Eyes.y - Foot.y, Foot.x - Eyes.x) + 0.0001);
float lean = 0.18 * sin(Hora * 1.7 + Seed * 40.0) + 0.25;
float up = (0.5 - UV.y) + 0.46;
float wide = (UV.x - 0.5) * 2.0;
float3 to = Foot + float3(side * wide, up * 1.6) * Size * 100.0 + float3(0.82, -0.57, 0.0) * lean * up * up * Size * 100.0;
return to - P;"""
FLAME_CODE = """struct F
{
    static float Hash(float2 i) { i -= 289.0 * floor(i / 289.0); return frac(sin(dot(i, float2(12.9898, 78.233))) * 4375.8545); }
    static float Noise(float2 q)
    {
        float2 i = floor(q);
        float2 f = q - i;
        f = f * f * (3.0 - 2.0 * f);
        return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y);
    }
};
float x = UV.x * 2.0 - 1.0;
float y = 1.0 - UV.y;
float t = fmod(Hora, 1000.0) * (1.5 + 0.7 * Seed) + Seed * 37.0;
float2 q = float2(x * 2.2 + Seed * 19.0, y * 2.4 - t * 1.6);
float n = 0.55 * F::Noise(q) + 0.3 * F::Noise(q * 2.1 + 3.7) + 0.15 * F::Noise(q * 4.3 + 9.1);
x += (F::Noise(float2(Seed * 9.0, y * 2.0 - t)) - 0.5) * 0.9 * y;
// Several tongues on one foot, each of its own height, torn by the noise.
float tongues = 0.45 + 0.55 * F::Noise(float2(UV.x * 5.0 + Seed * 53.0, t * 0.55));
float body = (1.0 - x * x * 1.1) * tongues * smoothstep(0.0, 0.06, y);
float heat = saturate(body * 0.75 + (n - 0.5) * 1.7 + 0.12 - y * 1.15) * smoothstep(1.0, 0.7, abs(UV.x * 2.0 - 1.0));
float a = smoothstep(0.04, 0.30, heat);
float3 colour = lerp(float3(0.75, 0.055, 0.004), float3(1.0, 0.24, 0.022), smoothstep(0.05, 0.40, heat));
colour = lerp(colour, float3(1.0, 0.52, 0.12), smoothstep(0.40, 0.95, heat));
return float4(colour * 3.2, a * 0.9);"""


def write_png(path, size, colour):
    row = b"\0" + bytes(colour) * size

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)) +
                chunk(b"IDAT", zlib.compress(row * size)) + chunk(b"IEND", b""))


def default_mask(kit):
    import unreal
    path = FOLDER + "/" + MASK
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(FOLDER)
    source = os.path.join(kit["GAME_DIR"], "Saved", MASK + ".png")
    write_png(source, 8, (0, AS_BAKED, AS_BAKED, 0))
    return kit["import_map"](source, FOLDER, MASK, "ORM")


def mask_inputs(kit, material, x, y):
    """The three parameters ALethesMountain sets on every material that follows it."""
    import unreal
    texture = kit["expression"](material, unreal.MaterialExpressionTextureObjectParameter, x, y)
    texture.set_editor_property("parameter_name", "Monte")
    texture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    texture.set_editor_property("texture", default_mask(kit))
    frame = kit["parameter"](material, unreal.MaterialExpressionVectorParameter, "Recorte", unreal.LinearColor(*FRAME), x, y + 220)
    front = kit["parameter"](material, unreal.MaterialExpressionScalarParameter, "Frente", 1.0, x, y + 420)
    return {"Monte": (texture, ""), "Recorte": (frame, "RGBA"), "Frente": (front, "")}


def custom(kit, material, code, inputs, kind, x, y):
    import unreal
    node = kit["expression"](material, unreal.MaterialExpressionCustom, x, y)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node.set_editor_property("inputs", pins)
    node.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % kind))
    node.set_editor_property("code", code)
    for name, (source, output) in inputs.items():
        kit["connect"](source, output, node, name)
    return node


def part(kit, material, node, channels, x, y):
    import unreal
    mask = kit["expression"](material, unreal.MaterialExpressionComponentMask, x, y)
    for channel in "rgba":
        mask.set_editor_property(channel, channel in channels)
    kit["connect"](node, "", mask, "")
    return mask


def foot_of_instance(kit, material, x, y):
    """The place of each instance in the world."""
    import unreal
    zero = kit["expression"](material, unreal.MaterialExpressionConstant3Vector, x - 250, y)
    foot = kit["expression"](material, unreal.MaterialExpressionTransformPosition, x, y)
    foot.set_editor_property("transform_source_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE)
    foot.set_editor_property("transform_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    kit["connect"](zero, "", foot, "")
    return foot


def still_position(kit, material, x, y):
    import unreal
    place = kit["expression"](material, unreal.MaterialExpressionWorldPosition, x, y)
    place.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return place


def follow(kit, material, x, y):
    """The scrub as tall as the mask says (its world position offset) and how burnt it is, for the pixels. Only in the
    instances with the switch SigueMonte on: the trees pay nothing."""
    import unreal
    mel = unreal.MaterialEditingLibrary
    foot = foot_of_instance(kit, material, x, y)
    inputs = {"Foot": (foot, "")}
    inputs.update(mask_inputs(kit, material, x, y + 200))
    mask = custom(kit, material, FOLLOW_CODE, inputs, 2, x + 400, y)
    offset = custom(kit, material, GROWN, {"Foot": (foot, ""), "P": (still_position(kit, material, x, y + 800), ""), "Mask": (mask, "")}, 3, x + 800, y)

    def switched(on, kind, k):
        off = kit["expression"](material, unreal.MaterialExpressionConstant3Vector if kind == 3 else unreal.MaterialExpressionConstant, x + 800, y + 200 + 200 * k)
        choose = kit["expression"](material, unreal.MaterialExpressionStaticSwitchParameter, x + 1100, y + 200 * k)
        choose.set_editor_property("parameter_name", "SigueMonte")
        choose.set_editor_property("default_value", False)
        kit["connect"](on, "", choose, "True")
        kit["connect"](off, "", choose, "False")
        return choose
    if not mel.connect_material_property(switched(offset, 3, 0), "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        raise kit["Failure"]("monte: el alto de las matas no se conecta")
    across = kit["expression"](material, unreal.MaterialExpressionVertexInterpolator, x + 800, y + 600)
    kit["connect"](part(kit, material, mask, "g", x + 600, y + 600), "", across, "")
    return switched(across, 1, 1)


def finish(kit, material):
    import unreal
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material, False)


def make(kit):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals)."""
    import unreal
    mel = unreal.MaterialEditingLibrary
    prop = unreal.MaterialProperty
    unreal.EditorAssetLibrary.make_directory(FOLDER)
    default_mask(kit)

    ground = kit["new_material"]("M_Lethes_Quemado", FOLDER)
    ground.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)  # first: a decal cannot be opaque, not even a moment
    ground.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    inputs = {"P": (kit["expression"](ground, unreal.MaterialExpressionWorldPosition, -1100, -200), "")}
    inputs.update(mask_inputs(kit, ground, -1100, 0))
    colour = custom(kit, ground, GROUND_CODE, inputs, 4, -600, 0)
    inputs["Hora"] = (kit["expression"](ground, unreal.MaterialExpressionTime, -1100, 700), "")
    embers = custom(kit, ground, EMBER_CODE, inputs, 3, -600, 500)
    rough = kit["expression"](ground, unreal.MaterialExpressionConstant, -300, 700)
    rough.set_editor_property("r", 1.0)
    dull = kit["expression"](ground, unreal.MaterialExpressionConstant, -300, 800)
    dull.set_editor_property("r", 0.02)  # soot does not shine: its reflection was brighter than its black
    for node, what in ((dull, prop.MP_SPECULAR), (part(kit, ground, colour, "rgb", -300, 0), prop.MP_BASE_COLOR), (part(kit, ground, colour, "a", -300, 200), prop.MP_OPACITY),
                       (embers, prop.MP_EMISSIVE_COLOR), (rough, prop.MP_ROUGHNESS)):
        if not mel.connect_material_property(node, "", what):
            raise kit["Failure"]("monte: M_Lethes_Quemado no se conecta")
    finish(kit, ground)

    flame = kit["new_material"]("M_Lethes_Llama", FOLDER)
    flame.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    flame.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    flame.set_editor_property("two_sided", True)
    mel.set_material_usage(flame, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    seed = kit["expression"](flame, unreal.MaterialExpressionPerInstanceCustomData, -1400, 400)
    seed.set_editor_property("data_index", 0)
    across = kit["expression"](flame, unreal.MaterialExpressionVertexInterpolator, -1000, 400)
    kit["connect"](seed, "", across, "")
    uv = (kit["expression"](flame, unreal.MaterialExpressionTextureCoordinate, -1000, 0), "")
    time = (kit["expression"](flame, unreal.MaterialExpressionTime, -1000, 200), "")
    look = custom(kit, flame, FLAME_CODE, {"UV": uv, "Hora": time, "Seed": (across, "")}, 4, -600, 0)
    foot = foot_of_instance(kit, flame, -1000, 700)
    # How big: the length of the X of the instance (the plane is flat, its Z says nothing).
    one = kit["expression"](flame, unreal.MaterialExpressionConstant3Vector, -1400, 900)
    one.set_editor_property("constant", unreal.LinearColor(1.0, 0.0, 0.0, 1.0))
    turned = kit["expression"](flame, unreal.MaterialExpressionTransform, -1200, 900)
    turned.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE)
    turned.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    kit["connect"](one, "", turned, "")
    size = custom(kit, flame, "return length(V);", {"V": (turned, "")}, 1, -1000, 900)
    stand = custom(kit, flame, FLAME_STAND, {"Foot": (foot, ""), "P": (still_position(kit, flame, -1000, 1000), ""), "UV": uv, "Hora": time, "Seed": (seed, ""),
                                             "Size": (size, ""), "Eyes": (kit["expression"](flame, unreal.MaterialExpressionCameraPositionWS, -1000, 1100), "")}, 3, -600, 700)
    for node, what in ((part(kit, flame, look, "rgb", -300, 0), prop.MP_EMISSIVE_COLOR), (part(kit, flame, look, "a", -300, 200), prop.MP_OPACITY),
                       (stand, prop.MP_WORLD_POSITION_OFFSET)):
        if not mel.connect_material_property(node, "", what):
            raise kit["Failure"]("monte: M_Lethes_Llama no se conecta")
    finish(kit, flame)
    unreal.EditorAssetLibrary.save_directory(FOLDER, True, True)
    return "el suelo quemado y las llamas en " + FOLDER
