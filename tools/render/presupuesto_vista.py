"""Triangle and texture budget of a typical view of the level Primera, without Unreal (decision 0090).

Reads the manifests of game/Fuentes and the bake game/Fuentes/Terreno/terreno.json and estimates, for the start
view of the management camera (LethesCameraPawn: 40 m over the ground, pitch -10 deg, field of view 90 deg, so
the horizon is in the picture), how many triangles each family draws once its LOD is chosen the way Unreal
chooses it (ComputeBoundsScreenSize: 2 * max(P00, P11) / 2 * radius / distance, the 16:9 aspect included), and
how much streaming texture memory the library surfaces would ask for.

Our own pieces use their real triangle counts and screen sizes. The Fab plants are not in the project yet
(docs/licencias.md): their numbers are ASSUMPTIONS, printed as such, so the line says what would happen with a
Megascans plant with a LOD chain and with a Nanite-only Megaplant drawn from its fallback mesh (r.Nanite 0).
Occlusion by the relief is ignored (worst case). Standard library only.

    python3 tools/render/presupuesto_vista.py            # the table, every yaw, worst and mean
    python3 tools/render/presupuesto_vista.py --json out.json
"""
import argparse
import json
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.normpath(os.path.join(HERE, "..", "..", "game", "Fuentes"))

CAMERA_HEIGHT_CM = 4000.0      # LethesCameraPawn::HeightCm at the start
FOV_DEG = 90.0                 # the pawn's camera keeps Unreal's default
ASPECT = 16.0 / 9.0
SCREEN_K = max(1.0, ASPECT) / math.tan(math.radians(FOV_DEG / 2))   # 2 * max(0.5 P00, 0.5 P11)
CROA = (0.0, 0.0, 24260.0)

# Assumptions for what is not in the project (marked in the output). Megascans 3D plants of the classic kind
# come with LOD0..LOD3 and a billboard; the numbers are an order of magnitude, [SIN VERIFICAR] until Fab opens.
FAB_TREE = {"tris": [60000, 20000, 6000, 1500, 8], "screen": [1.0, 0.5, 0.25, 0.1, 0.03]}
FAB_SHRUB = {"tris": [20000, 7000, 2000, 500, 8], "screen": [1.0, 0.5, 0.25, 0.1, 0.03]}
FAB_SMALL = {"tris": [6000, 2000, 600, 8], "screen": [1.0, 0.4, 0.15, 0.04]}
NANITE_FALLBACK = {"arbol": 20000, "arbusto": 8000, "mata": 3000, "helecho": 3000, "tocon": 500}
# Ours, by the second path of the bake: which own mesh stands for a species when Fab is missing.
OWN_SHRUB = {"tojo": "SM_Tojo_Alta", "xesta": "SM_Xesta_Alta", "brezo": "SM_Brezo_Alta"}

# Textures: bytes of one surface set (BC1 colour + BC5 normal + BC1 ORM, with mips) at 1024 per side.
SET_1K_BYTES = (0.5 + 1.0 + 0.5) * 1024 * 1024 * 4 / 3


def load(name):
    with open(os.path.join(SOURCES, name, "manifiesto.json"), encoding="utf-8") as f:
        return json.load(f)


def pieces_by_name():
    out = {}
    for folder in ("Cabanas", "Animales", "Campos", "Montones", "Vegetacion", "Objetos", "Interiores",
                   "Herramientas", "AltoDoCastro", "Solares"):
        m = load(folder)
        for p in m.get("piezas", []):
            if "lods" not in p:
                continue
            box = p["lods"][0].get("caja_unreal_cm") or p["lods"][0]["caja_cm"]
            half = [(box[1][i] - box[0][i]) / 2 for i in range(3)]
            out[p["nombre"]] = {"tris": [l["triangulos"] for l in p["lods"]], "screen": m["lod_pantalla"],
                                "radius": math.sqrt(sum(h * h for h in half)), "height": box[1][2] - box[0][2],
                                "folder": folder}
    return out


def lod_tris(piece, radius, dist):
    size = SCREEN_K * radius / max(dist, 1.0)
    chosen = 0
    for i, s in enumerate(piece["screen"]):
        if size <= s:
            chosen = i
    return piece["tris"][min(chosen, len(piece["tris"]) - 1)], chosen


def in_view(dx, dy, yaw_deg):
    ang = math.degrees(math.atan2(dy, dx)) - yaw_deg
    ang = (ang + 180.0) % 360.0 - 180.0
    return abs(ang) <= FOV_DEG / 2


# Cull distance per plant shape in cm, from game/Fuentes/Terreno/corte_plantas.json (filled in main).
CULL_CM = {}


def eye_dist(x, y, z):
    return math.sqrt(x * x + y * y + (CROA[2] + CAMERA_HEIGHT_CM - z) ** 2)


def view(yaw, own, bake, fields, houses, herd):
    rows = {}

    def add(key, tris, n=1, note=""):
        r = rows.setdefault(key, [0, 0, note])
        r[0] += tris
        r[1] += n

    for key, group in bake["plantas"]["especies"].items():
        flat = group["instancias"]
        forma = group["forma"]
        own_name = OWN_SHRUB.get(group["especie"]) if not group["variante"] else None
        fab = FAB_TREE if forma == "arbol" else FAB_SHRUB if forma == "arbusto" else FAB_SMALL
        for i in range(0, len(flat), 5):
            x, y, z, h = flat[i:i + 4]
            if not in_view(x, y, yaw):
                continue
            d = eye_dist(x, y, z)
            if CULL_CM.get(forma, 0) and d > CULL_CM[forma]:
                continue
            radius = 0.6 * h
            add("fab:" + key, lod_tris(fab, radius, d)[0], 1, forma)
            add("nanite:" + key, NANITE_FALLBACK[forma], 1, forma)
            if own_name:
                piece = own[own_name]
                s = h / piece["height"]
                add("own:" + key, lod_tris(piece, piece["radius"] * s, d)[0], 1, own_name)
    # Fields: every parcel filled with 2 m slabs of ripe naked wheat (the heaviest state), worst case.
    slab = own["SM_TrigoDesnudo_Maduro"]
    for p in fields["parcelas"]:
        if not in_view(p["x_cm"], p["y_cm"], yaw):
            continue
        n = int(p["hectareas"] * 10000 / 4)
        add("campos", lod_tris(slab, slab["radius"], eye_dist(p["x_cm"], p["y_cm"], p["z_cm"]))[0] * n, n)
    linde = own["SM_Linde_Ramas"]
    for l in fields["lindes"]:
        if in_view(l["x_cm"], l["y_cm"], yaw):
            add("lindes", lod_tris(linde, linde["radius"], eye_dist(l["x_cm"], l["y_cm"], l["z_cm"]))[0])
    # Huts: the D5 house on the first solares (year 1); its six pieces. Inside, the camera is outdoors: LOD2.
    for plot in bake["solares"][:houses]:
        x, y, z = plot["punto"]
        if not in_view(x, y, yaw):
            continue
        for part in ("Postes", "Entramado", "Barro", "Cubierta", "Puerta", "Hogar"):
            piece = own["SM_Vivienda_D5_" + part]
            add("cabanas", lod_tris(piece, piece["radius"], eye_dist(x, y, z))[0])
        piece = own["SM_Lena_E3"] if "SM_Lena_E3" in own else None
        if piece:
            add("montones", lod_tris(piece, piece["radius"], eye_dist(x, y, z))[0])
    # Livestock: the herd spread between 30 and 150 m in the view, one species after another.
    species = ["SK_Vaca", "SK_Oveja", "SK_Cabra", "SK_Cerdo"]
    for i in range(herd):
        piece = own[species[i % 4]]
        d = 3000 + 12000 * (i + 0.5) / herd
        add("ganado", lod_tris(piece, piece["radius"], math.hypot(d, CAMERA_HEIGHT_CM))[0])
    return rows


def surfaces():
    """Unique library surface slots of our meshes (each one gets a Megascans or Poly Haven set on the PC)."""
    seen = set()
    for folder in ("Cabanas", "Campos", "Montones", "Objetos", "Interiores", "Herramientas", "AltoDoCastro",
                   "Solares"):
        seen.update(load(folder).get("slots", {}).keys())
    return sorted(seen)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--casas", type=int, default=7, help="houses standing in the year 1 (default 7)")
    ap.add_argument("--ganado", type=int, default=40, help="heads of livestock in the view (default 40)")
    ap.add_argument("--juegos-propios", type=int, default=16, help="own surface sets on screen (default 16)")
    ap.add_argument("--juegos-suelo", type=int, default=7, help="ground layer sets (default 7)")
    ap.add_argument("--juegos-fab", type=int, default=20, help="Fab plant sets on screen, bark and leaves (default 20)")
    ap.add_argument("--sin-corte", action="store_true", help="ignore corte_plantas.json (the number before)")
    ap.add_argument("--json", help="write the numbers here")
    args = ap.parse_args()
    own = pieces_by_name()
    with open(os.path.join(SOURCES, "Terreno", "terreno.json"), encoding="utf-8") as f:
        bake = json.load(f)
    with open(os.path.join(SOURCES, "Terreno", "corte_plantas.json"), encoding="utf-8") as f:
        CULL_CM.update({k: v * 100 for k, v in json.load(f)["corte_m"].items()})
    if args.sin_corte:
        CULL_CM.clear()
    fields = load("Campos")
    per_yaw = {yaw: view(yaw, own, bake, fields, args.casas, args.ganado) for yaw in range(0, 360, 45)}

    def total(rows, plants):
        """Everything but the plants, plus each species drawn by our mesh if we have one (tojo, xesta, brezo:
        Fab has no tojo) or else by the Fab assumption (plants = "fab" with LODs, "nanite" fallback only)."""
        t = sum(v[0] for k, v in rows.items() if ":" not in k)
        for k, v in rows.items():
            if k.startswith("fab:"):
                name = k[4:]
                t += rows["own:" + name][0] if ("own:" + name) in rows else rows[plants + ":" + name][0]
        return t
    out = {}
    print("Vista de salida de la camara del gestor (40 m, -10 grados, 90 grados), sin oclusion del relieve")
    print("%-5s %12s %12s %10s %10s %8s %8s" % ("giro", "total LOD", "total Nanite0", "plantas", "campos",
                                                "cabanas", "ganado"))
    for yaw, rows in per_yaw.items():
        plants_n = sum(v[1] for k, v in rows.items() if k.startswith("fab:"))
        a, b = total(rows, "fab"), total(rows, "nanite")
        out[yaw] = {"con_lod": a, "nanite_reserva": b, "instancias_plantas": plants_n,
                    "filas": {k: v[:2] for k, v in rows.items()}}
        print("%-5d %12d %12d %10d %10d %8d %8d" % (yaw, a, b, plants_n, rows.get("campos", [0])[0],
                                                    rows.get("cabanas", [0])[0], rows.get("ganado", [0])[0]))
    worst = max(per_yaw, key=lambda y: out[y]["con_lod"])
    print("\nPeor giro %d grados, por familia (triangulos, instancias; fab y nanite son SUPUESTOS):" % worst)
    for k, v in sorted(per_yaw[worst].items(), key=lambda kv: -kv[1][0]):
        print("  %-22s %12d %8d" % (k, v[0], v[1]))
    slots = surfaces()
    print("\nSuperficies de biblioteca de las piezas propias: %d (%s)" % (len(slots), ", ".join(slots)))
    for side, label in ((1024, "1K"), (2048, "2K"), (4096, "4K")):
        print("  un juego BC+N+ORM a %s: %.1f MB" % (label, SET_1K_BYTES * (side / 1024) ** 2 / 2 ** 20))
    # Streaming demand of one view: the sets on screen at the mip the screen asks for (MipBias 1 halves it).
    print("\nReserva de texturas que pide una vista (MB), con %d juegos propios, %d del suelo y %d de Fab:"
          % (args.juegos_propios, args.juegos_suelo, args.juegos_fab))
    for label, own_side, fab_side in (("gestor 720p", 512, 1024), ("Una vida 720p", 1024, 2048),
                                      ("alta 1080p sin MipBias", 2048, 4096)):
        mb = ((args.juegos_propios + args.juegos_suelo) * (own_side / 1024) ** 2
              + args.juegos_fab * (fab_side / 1024) ** 2) * SET_1K_BYTES / 2 ** 20
        print("  %-24s %7.0f  (propios a %d, Fab a %d)" % (label, mb, own_side, fab_side))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump({"vistas": out, "superficies": slots}, f, ensure_ascii=False, indent=1)


if __name__ == "__main__":
    main()
