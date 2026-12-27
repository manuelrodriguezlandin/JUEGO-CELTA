"""The raw wool in the left hand of whoever spins standing (gesture "hilar"; docs/arte/demo-arte.md 3.7), by script.

One mesh, /Game/Castro/Herramientas/SM_Herr_Copo: an uneven tuft of carded raw wool, some 9 cm across and 13 long, with
the pivot in the palm. ALethesPerson puts it there and draws the strand from it to the fingers of the right hand.
Run with tools/unreal/cabanas.ps1 -Solo Copo (after Arboles, whose plain material it takes: the one of the
tools reads its mud and soot from the colours of the vertices, that this mesh and the strand do not have).
"python tools/unreal/copo_crear.py CARPETA" writes the FBX there and checks it, without Unreal. Shape: [RECONSTRUCCION].
"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import arboles_crear  # noqa: E402 - the mesh and the FBX of the trees

FOLDER = "/Game/Castro/Herramientas"
NAME = "SM_Herr_Copo"
SLOT = "lana_cruda"
COLOUR = (0.50, 0.42, 0.31)  # linear; raw wool, not washed white
SCREENS = [1.0, 0.10]


def tuft(lod):
    mesh = arboles_crear.Mesh()
    turns, rings = ((18, 11), (7, 4))[lod]

    def spot(k, r):
        a, b = 2 * math.pi * k / turns, math.pi * r / rings
        lump = 1.0 + 0.13 * math.sin(3 * a + 2.0 * b) + 0.10 * math.sin(5 * a - 3.0 * b + 1.0) + 0.07 * math.sin(4 * b + 2 * a)
        flat = math.sin(b) * lump
        # Longer below, where it hangs, and thinner than wide: the hand presses it.
        z = 5.2 * math.cos(b) if b < math.pi / 2 else 7.8 * math.cos(b)
        return (4.6 * flat * math.cos(a), 3.3 * flat * math.sin(a), z)

    for r in range(rings):
        for k in range(turns):
            four = [spot(k, r + 1), spot(k + 1, r + 1), spot(k + 1, r), spot(k, r)]
            mesh.quad(0, four, [arboles_crear.unit((x / 21.0, y / 11.0, z / 42.0)) for x, y, z in four],
                      [(0.3 * (k + a) / turns, 0.18 * (r + b) / rings) for a, b in ((0, 1), (1, 1), (1, 0), (0, 0))])
    return mesh


def write_all(folder):
    os.makedirs(folder, exist_ok=True)
    counts = []
    for lod in (0, 1):
        mesh = tuft(lod)
        arboles_crear.write_fbx(mesh, os.path.join(folder, "%s_LOD%d.fbx" % (NAME, lod)), NAME, (SLOT,))
        counts.append(len(mesh.faces))
    return counts


def make(kit):
    """In the editor, with the helpers of cabanas_importar.py (kit: its globals)."""
    import unreal
    folder = os.path.join(kit["GAME_DIR"], "Saved", "Copo")
    write_all(folder)
    plain = unreal.load_asset(arboles_crear.FOLDER + "/M_Lethes_Corteza")
    if plain is None:
        raise kit["Failure"]("copo: falta M_Lethes_Corteza (cabanas.ps1 -Solo Arboles)")
    library = unreal.EditorAssetLibrary
    library.make_directory(FOLDER)
    wool = kit["new_instance"]("MI_" + SLOT, FOLDER, plain)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(wool, "ColorCorteza", unreal.LinearColor(*COLOUR, 1.0))
    library.save_loaded_asset(wool, False)
    mesh = kit["import_fbx"](os.path.join(folder, NAME + "_LOD0.fbx"), FOLDER, NAME)
    kit["assign_slots"](mesh, {SLOT: wool})
    far = kit["import_fbx"](os.path.join(folder, NAME + "_LOD1.fbx"), kit["TEMP"], NAME + "_LOD1")
    kit["assign_slots"](far, {SLOT: wool})
    kit["copy_lod"](mesh, 1, far)
    kit["set_screen_sizes"](mesh, SCREENS)
    if kit["lod_count"](mesh) != 2:
        raise kit["Failure"]("%s: %d LOD" % (NAME, kit["lod_count"](mesh)))
    library.save_loaded_asset(mesh, False)
    library.delete_directory(kit["TEMP"])
    return "el copo de lana en %s/%s" % (FOLDER, NAME)


if __name__ == "__main__":
    print("triangulos:", write_all(sys.argv[1] if len(sys.argv) > 1 else "copo"))
    for LOD in (0, 1):
        MESH = tuft(LOD)
        for _MATERIAL, CORNERS, NORMALS, _UVS in MESH.faces:
            P, Q, S = (MESH.points[c] for c in CORNERS)
            FACE = arboles_crear.cross(arboles_crear.add(Q, P, -1.0), arboles_crear.add(S, P, -1.0))
            assert sum(a * b for a, b in zip(FACE, NORMALS[0])) > -1e-3, (LOD, CORNERS)
        assert max(abs(c) for p in MESH.points for c in p) < 9.0
