#!/usr/bin/env python3
"""Validate the game data files in data/.

Rules (see data/README.md):
  * Every data file is UTF-8 JSON: {"esquema": str, "version": int, "registros": [...]}.
  * Every record has a unique "id" within its file.
  * Every record declares "certeza": consenso | debatido | reconstruccion | equilibrio.
  * Every record that is not pure game balance ("equilibrio") cites at least one
    source id in "fuentes", and every cited id exists in data/fuentes.json.
  * data/fuentes.json lists sources: {"id", "cita", "url" (optional), "verificada": bool}.
  * A record's optional "documento" must name an existing file of the repository.
  * Schema-specific rules (SCHEMA_CHECKS), e.g. "epoca": "nombre", integer years
    "desde" < "hasta" in astronomical numbering, records sorted by "desde";
    "demografia": contiguous mortality bands from age 0, increasing sterility
    curve ending at 1, every parameter the core needs, and an age-gap limit for
    second unions not below the one for first unions; "nombre": a name,
    "sexo" hombre | mujer, a positive integer "peso", epochs that exist in
    data/epocas.json, and at least one name per sex; "cultivo", "especie" and
    "tarea_estacional": names, known epochs, cycles, uses, months 1-12, and
    references to crops and species that exist; "economia": every parameter the
    core needs, with "minimo" <= "valor" <= "maximo" and shares at most 1;
    "alimento_silvestre": names, known kinds and epochs, months 1-12, a boolean
    "restos_en_castros" (false only with "certeza": reconstruccion) and a
    positive "kcal_100g" when present; "yacimiento": name and municipality, UTM
    metres inside Galicia's range with zone 29 or 30 and a known datum, optional
    altitude and enclosure size, and phases with "desde" <= "hasta", a known
    certainty and chronological order; "ciclo_ganado": one record per species
    of data/ganado.json and known parameter, with id "especie.parametro", the
    parameter's unit, "minimo" <= "valor" <= "maximo", shares at most 1 and other
    values above zero, the required parameters of every species present, first
    birth before the end of breeding, the end of breeding no later than the
    maximum age, and no more births a year than gestation allows.

Exit code 0 when everything is valid, 1 otherwise. Uses only the standard library.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"
SOURCES_FILE = DATA / "fuentes.json"
VALID_CERTAINTY = {"consenso", "debatido", "reconstruccion", "equilibrio"}


def load(path: Path, errors: list[str]):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        errors.append(f"{path.relative_to(ROOT)}: no se puede leer como JSON ({exc})")
        return None


def check_container(path: Path, doc, errors: list[str]) -> list[dict]:
    rel = path.relative_to(ROOT)
    if not isinstance(doc, dict):
        errors.append(f"{rel}: el documento debe ser un objeto JSON")
        return []
    for key, kind in (("esquema", str), ("version", int), ("registros", list)):
        if not isinstance(doc.get(key), kind):
            errors.append(f"{rel}: falta '{key}' o no es de tipo {kind.__name__}")
    records = doc.get("registros")
    return records if isinstance(records, list) else []


def is_int(value) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def check_epochs(rel, records: list, errors: list[str]) -> None:
    previous = None
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        if not isinstance(rec.get("nombre"), str) or not rec["nombre"].strip():
            errors.append(f"{where}: falta 'nombre'")
        first, last = rec.get("desde"), rec.get("hasta")
        if not is_int(first) or not is_int(last):
            errors.append(f"{where}: 'desde' y 'hasta' deben ser años enteros (numeración astronómica)")
            continue
        if first >= last:
            errors.append(f"{where}: 'desde' ({first}) debe ser anterior a 'hasta' ({last})")
        if previous is not None and first < previous:
            errors.append(f"{where}: las épocas deben ir ordenadas por 'desde'")
        previous = first


DEMOGRAPHY_PARAMETERS = {
    "edad_union_mujer", "margen_edad_union_mujer", "edad_minima_union_mujer", "edad_union_hombre",
    "edad_minima_union_hombre", "espera_primer_hijo", "intervalo_nacimientos",
    "intervalo_si_muere_lactante", "margen_intervalos", "muerte_por_parto",
    "segundas_nupcias", "espera_segundas_nupcias", "varones_por_100_mujeres_al_nacer",
    "penalizacion_pareja_otro_asentamiento", "residencia_con_la_mujer", "edad_dependencia",
    "limite_diferencia_edad", "limite_diferencia_edad_viudos", "penalizacion_pareja_hermanastros",
}
PROBABILITY_PARAMETERS = {"muerte_por_parto", "segundas_nupcias", "residencia_con_la_mujer"}
# Project content rule (CLAUDE.md): couples and reproduction only between adults.
ADULT_AGE = 18
ADULT_ONLY_PARAMETERS = {"edad_minima_union_mujer", "edad_minima_union_hombre"}


def is_number(value) -> bool:
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def check_demography(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::demography_from_json (sim/src/demography.cpp)."""
    next_age = 0
    sterility = []
    parameters = set()
    values = {}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind, value = rec.get("tipo"), rec.get("valor")
        if not is_number(value) or value < 0:
            errors.append(f"{where}: 'valor' debe ser un número no negativo")
            continue
        if kind == "mortalidad":
            first, last = rec.get("edad_desde"), rec.get("edad_hasta")
            if not is_int(first) or not is_int(last) or first >= last:
                errors.append(f"{where}: 'edad_desde' < 'edad_hasta' deben ser enteros")
            elif first != next_age:
                errors.append(f"{where}: los tramos de mortalidad deben ser contiguos desde 0 (se esperaba {next_age})")
            else:
                next_age = last
            if value > 1:
                errors.append(f"{where}: una probabilidad anual no puede pasar de 1")
        elif kind == "esterilidad":
            age = rec.get("edad")
            if not is_int(age) or value > 1:
                errors.append(f"{where}: 'edad' entera y 'valor' entre 0 y 1")
            elif sterility and (age <= sterility[-1][0] or value < sterility[-1][1]):
                errors.append(f"{where}: la curva de esterilidad debe crecer con la edad")
            else:
                sterility.append((age, value))
        elif kind == "parametro":
            rid = rec.get("id")
            if rid not in DEMOGRAPHY_PARAMETERS:
                errors.append(f"{where}: parámetro desconocido")
            elif rid in PROBABILITY_PARAMETERS and value > 1:
                errors.append(f"{where}: una probabilidad no puede pasar de 1")
            elif rid in ADULT_ONLY_PARAMETERS and value < ADULT_AGE:
                errors.append(f"{where}: regla de contenido, solo parejas entre adultos ({ADULT_AGE} años o más)")
            parameters.add(rid)
            values[rid] = value
        else:
            errors.append(f"{where}: 'tipo' debe ser mortalidad, esterilidad o parametro")
    if next_age == 0:
        errors.append(f"{rel}: faltan los tramos de mortalidad")
    if not sterility or sterility[-1][1] != 1:
        errors.append(f"{rel}: la curva de esterilidad debe terminar en 1")
    for missing in sorted(DEMOGRAPHY_PARAMETERS - parameters):
        errors.append(f"{rel}: falta el parámetro '{missing}'")
    # Second unions are more tolerant of age differences, never less.
    if is_number(values.get("limite_diferencia_edad")) and is_number(values.get("limite_diferencia_edad_viudos")) \
            and values["limite_diferencia_edad_viudos"] < values["limite_diferencia_edad"]:
        errors.append(f"{rel}: 'limite_diferencia_edad_viudos' no puede ser menor que 'limite_diferencia_edad'")


def ids_in(file_name: str) -> set[str]:
    try:
        doc = json.loads((DATA / file_name).read_text(encoding="utf-8"))
        return {rec["id"] for rec in doc["registros"] if isinstance(rec, dict) and "id" in rec}
    except (OSError, json.JSONDecodeError, KeyError, TypeError):
        return set()


def epoch_ids() -> set[str]:
    return ids_in("epocas.json")


def check_text(where: str, rec: dict, key: str, errors: list[str]) -> None:
    if not isinstance(rec.get(key), str) or not rec[key].strip():
        errors.append(f"{where}: falta '{key}'")


def check_id_list(where: str, rec: dict, key: str, known: set[str], what: str, errors: list[str],
                  required: bool = True) -> None:
    listed = rec.get(key)
    if listed is None and not required:
        return
    if not isinstance(listed, list) or not listed:
        errors.append(f"{where}: '{key}' debe ser una lista no vacía")
        return
    for item in listed:
        if item not in known:
            errors.append(f"{where}: {what} desconocido {item!r} en '{key}'")


CROP_CYCLES = {"invierno", "primavera", "ambos"}
TASK_SCOPES = {"campo", "ganado", "monte", "costa", "casa"}
TASK_ZONES = {"costa", "interior"}


def check_crops(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::crops_from_json (sim/src/farming.cpp)."""
    epochs = epoch_ids()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        check_text(where, rec, "nombre", errors)
        check_text(where, rec, "cientifico", errors)
        if rec.get("ciclo") not in CROP_CYCLES:
            errors.append(f"{where}: 'ciclo' debe ser uno de {sorted(CROP_CYCLES)}")
        check_id_list(where, rec, "epocas", epochs, "época", errors)


def check_species(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::species_from_json (sim/src/farming.cpp)."""
    epochs = epoch_ids()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        check_text(where, rec, "nombre", errors)
        check_text(where, rec, "cientifico", errors)
        uses = rec.get("usos")
        if not isinstance(uses, list) or not uses or not all(isinstance(u, str) and u for u in uses):
            errors.append(f"{where}: 'usos' debe ser una lista de textos")
        check_id_list(where, rec, "epocas", epochs, "época", errors)


def check_tasks(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::calendar_from_json (sim/src/farming.cpp)."""
    crops, species = ids_in("cultivos.json"), ids_in("ganado.json")
    covered = set()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        check_text(where, rec, "nombre", errors)
        months = rec.get("meses")
        if not isinstance(months, list) or not months or not all(is_int(m) and 1 <= m <= 12 for m in months):
            errors.append(f"{where}: 'meses' debe ser una lista de meses del 1 al 12")
        elif len(set(months)) != len(months):
            errors.append(f"{where}: 'meses' repetidos")
        else:
            covered.update(months)
        if rec.get("ambito") not in TASK_SCOPES:
            errors.append(f"{where}: 'ambito' debe ser uno de {sorted(TASK_SCOPES)}")
        if "zona" in rec and rec["zona"] not in TASK_ZONES:
            errors.append(f"{where}: 'zona' debe ser una de {sorted(TASK_ZONES)}")
        check_id_list(where, rec, "cultivos", crops, "cultivo", errors, required=False)
        check_id_list(where, rec, "especies", species, "especie", errors, required=False)
    missing = sorted(set(range(1, 13)) - covered)
    if missing:
        errors.append(f"{rel}: meses sin ninguna tarea: {missing}")


WILD_FOOD_KINDS = {"fruto_seco", "fruto", "verdura", "seta", "miel"}


def check_wild_foods(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::wild_foods_from_json (sim/src/wild_foods.cpp)."""
    epochs = epoch_ids()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        check_text(where, rec, "nombre", errors)
        if rec.get("tipo") not in WILD_FOOD_KINDS:
            errors.append(f"{where}: 'tipo' debe ser uno de {sorted(WILD_FOOD_KINDS)}")
        months = rec.get("meses")
        if not isinstance(months, list) or not months or not all(is_int(m) and 1 <= m <= 12 for m in months):
            errors.append(f"{where}: 'meses' debe ser una lista de meses del 1 al 12")
        elif len(set(months)) != len(months):
            errors.append(f"{where}: 'meses' repetidos")
        remains = rec.get("restos_en_castros")
        if not isinstance(remains, bool):
            errors.append(f"{where}: 'restos_en_castros' debe ser true o false")
        elif not remains and rec.get("certeza") != "reconstruccion":
            errors.append(f"{where}: sin restos en castros solo puede ser 'reconstruccion'")
        if "kcal_100g" in rec and (not is_number(rec["kcal_100g"]) or rec["kcal_100g"] <= 0):
            errors.append(f"{where}: 'kcal_100g' debe ser un número positivo")
        check_id_list(where, rec, "epocas", epochs, "época", errors)


def check_names(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::names_from_json (sim/src/names.cpp)."""
    epochs = epoch_ids()
    sexes = set()
    if len(records) > 65534:  # The core stores a name as a 16-bit index + 1.
        errors.append(f"{rel}: demasiados nombres (máximo 65534)")
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        if not isinstance(rec.get("nombre"), str) or not rec["nombre"].strip():
            errors.append(f"{where}: falta 'nombre'")
        if rec.get("sexo") not in ("hombre", "mujer"):
            errors.append(f"{where}: 'sexo' debe ser hombre o mujer")
        else:
            sexes.add(rec["sexo"])
        if not is_int(rec.get("peso")) or not 1 <= rec["peso"] <= 65535:
            errors.append(f"{where}: 'peso' debe ser un entero entre 1 y 65535")
        listed = rec.get("epocas")
        if not isinstance(listed, list) or not listed:
            errors.append(f"{where}: 'epocas' debe ser una lista no vacía")
            continue
        for epoch in listed:
            if epoch not in epochs:
                errors.append(f"{where}: época desconocida {epoch!r} (ver data/epocas.json)")
    for sex in ("hombre", "mujer"):
        if sex not in sexes:
            errors.append(f"{rel}: no hay ningún nombre de {sex}")


UTM_RANGE_X = (100000, 900000)
UTM_RANGE_Y = (4400000, 4900000)
DATUMS = {"ETRS89", "ED50", "sin_declarar"}


def check_sites(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::sites_from_json (sim/src/sites.cpp)."""
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        check_text(where, rec, "nombre", errors)
        check_text(where, rec, "municipio", errors)
        others = rec.get("otros_nombres", [])
        if not isinstance(others, list) or not all(isinstance(o, str) and o.strip() for o in others):
            errors.append(f"{where}: 'otros_nombres' debe ser una lista de nombres")
        utm = rec.get("utm")
        if not isinstance(utm, dict):
            errors.append(f"{where}: falta el objeto 'utm'")
        else:
            x, y = utm.get("x"), utm.get("y")
            if not (is_int(x) and UTM_RANGE_X[0] <= x <= UTM_RANGE_X[1]
                    and is_int(y) and UTM_RANGE_Y[0] <= y <= UTM_RANGE_Y[1]):
                errors.append(f"{where}: 'utm' x e y deben ser metros enteros dentro de Galicia")
            if utm.get("huso") not in (29, 30) or isinstance(utm.get("huso"), bool):
                errors.append(f"{where}: el huso UTM debe ser 29 o 30")
            if utm.get("datum") not in DATUMS:
                errors.append(f"{where}: 'datum' debe ser uno de {sorted(DATUMS)}")
        if "altitud_m" in rec and not (is_int(rec["altitud_m"]) and 0 <= rec["altitud_m"] <= 2200):
            errors.append(f"{where}: 'altitud_m' debe ser un entero entre 0 y 2200")
        if "croa_m" in rec:
            croa = rec["croa_m"]
            if not (isinstance(croa, list) and len(croa) == 2 and all(is_int(c) and 1 <= c <= 5000 for c in croa)):
                errors.append(f"{where}: 'croa_m' debe ser [largo, ancho] en metros enteros")
        phases = rec.get("fases", [])
        if not isinstance(phases, list):
            errors.append(f"{where}: 'fases' debe ser una lista")
            continue
        previous = None
        for k, phase in enumerate(phases):
            at = f"{where} fases[{k}]"
            if not isinstance(phase, dict):
                errors.append(f"{at}: debe ser un objeto")
                continue
            start, end = phase.get("desde"), phase.get("hasta")
            if not (is_int(start) and is_int(end) and -12000 <= start <= end <= 2100):
                errors.append(f"{at}: necesita años enteros con 'desde' <= 'hasta'")
                continue
            if phase.get("certeza") not in VALID_CERTAINTY:
                errors.append(f"{at}: 'certeza' debe ser una de {sorted(VALID_CERTAINTY)}")
            if previous is not None and start < previous:
                errors.append(f"{at}: las fases deben ir en orden cronológico")
            previous = start


ECONOMY_PARAMETERS = {
    "energia_persona_dia", "parte_energia_cereal", "parte_energia_bellota",
    "grano_consumido_persona_anio", "cosecha_bruta_persona_anio", "rendimiento_por_semilla",
    "rendimiento_por_hectarea", "superficie_sembrada_persona", "perdidas_almacen_anio",
    "vacuno_por_unidad_domestica", "ovicaprinos_por_unidad_domestica", "cerdos_por_unidad_domestica",
}


def check_economy(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::economy_from_json (sim/src/economy.cpp)."""
    seen = set()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        rid = rec.get("id")
        where = f"{rel}[{i}] ({rid})"
        if rid not in ECONOMY_PARAMETERS:
            errors.append(f"{where}: parámetro desconocido")
            continue
        seen.add(rid)
        check_text(where, rec, "unidad", errors)
        value, low, high = rec.get("valor"), rec.get("minimo", rec.get("valor")), rec.get("maximo", rec.get("valor"))
        if not all(is_number(v) and v >= 0 for v in (value, low, high)):
            errors.append(f"{where}: 'valor', 'minimo' y 'maximo' deben ser números no negativos")
        elif not low <= value <= high:
            errors.append(f"{where}: debe cumplirse minimo <= valor <= maximo")
        elif rec.get("unidad") == "proporcion" and high > 1:
            errors.append(f"{where}: una proporción no puede pasar de 1")
    for missing in sorted(ECONOMY_PARAMETERS - seen):
        errors.append(f"{rel}: falta el parámetro '{missing}'")


# Parameter -> (unit, required). Mirrors kParameters in sim/src/livestock.cpp.
LIFE_HISTORY_PARAMETERS = {
    "gestacion": ("dias", True), "primer_parto": ("anios", True),
    "partos_por_hembra_anio": ("partos", True), "crias_por_parto": ("crias", True),
    "fin_cria": ("anios", True), "destete": ("meses", False), "edad_maxima": ("anios", False),
    "mortalidad_primer_anio": ("proporcion", False), "mortalidad_adulta_anio": ("proporcion", False),
}


def check_life_history(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::life_history_from_json (sim/src/livestock.cpp)."""
    species = ids_in("ganado.json")
    values: dict[str, dict[str, tuple]] = {}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        rid, sp, par = rec.get("id"), rec.get("especie"), rec.get("parametro")
        where = f"{rel}[{i}] ({rid})"
        if not isinstance(sp, str) or not isinstance(par, str) or rid != f"{sp}.{par}":
            errors.append(f"{where}: 'id' debe ser 'especie.parametro'")
            continue
        if sp not in species:
            errors.append(f"{where}: especie desconocida {sp!r}")
            continue
        if par not in LIFE_HISTORY_PARAMETERS:
            errors.append(f"{where}: parámetro desconocido")
            continue
        unit = LIFE_HISTORY_PARAMETERS[par][0]
        if rec.get("unidad") != unit:
            errors.append(f"{where}: 'unidad' debe ser {unit!r}")
        value, low, high = rec.get("valor"), rec.get("minimo", rec.get("valor")), rec.get("maximo", rec.get("valor"))
        if not all(is_number(x) and x >= 0 for x in (value, low, high)):
            errors.append(f"{where}: 'valor', 'minimo' y 'maximo' deben ser números no negativos")
            continue
        if not low <= value <= high:
            errors.append(f"{where}: debe cumplirse minimo <= valor <= maximo")
        elif unit == "proporcion" and high > 1:
            errors.append(f"{where}: una proporción no puede pasar de 1")
        elif unit != "proporcion" and low <= 0:
            errors.append(f"{where}: debe ser mayor que cero")
        values.setdefault(sp, {})[par] = (value, low, high)
    for sp, params in sorted(values.items()):
        missing = [p for p, (_, required) in LIFE_HISTORY_PARAMETERS.items() if required and p not in params]
        if missing:
            errors.append(f"{rel}: a la especie {sp!r} le faltan {missing}")
            continue
        if params["primer_parto"][0] >= params["fin_cria"][0]:
            errors.append(f"{rel}: en {sp!r} el primer parto debe ser anterior al fin de la cría")
        if "edad_maxima" in params and params["fin_cria"][0] > params["edad_maxima"][0]:
            errors.append(f"{rel}: en {sp!r} la cría no puede acabar después de la edad máxima")
        if params["partos_por_hembra_anio"][2] * params["gestacion"][0] > 365:
            errors.append(f"{rel}: en {sp!r} hay más partos al año de los que permite la gestación")


SCHEMA_CHECKS = {
    "epoca": check_epochs, "demografia": check_demography, "nombre": check_names,
    "cultivo": check_crops, "especie": check_species, "tarea_estacional": check_tasks,
    "economia": check_economy, "alimento_silvestre": check_wild_foods,
    "yacimiento": check_sites, "ciclo_ganado": check_life_history,
}


def main() -> int:
    errors: list[str] = []

    source_ids: set[str] = set()
    if SOURCES_FILE.exists():
        doc = load(SOURCES_FILE, errors)
        for i, src in enumerate(check_container(SOURCES_FILE, doc, errors)):
            where = f"data/fuentes.json[{i}]"
            if not isinstance(src, dict) or not isinstance(src.get("id"), str):
                errors.append(f"{where}: cada fuente necesita un 'id' de texto")
                continue
            if src["id"] in source_ids:
                errors.append(f"{where}: id de fuente repetido '{src['id']}'")
            source_ids.add(src["id"])
            if not isinstance(src.get("cita"), str) or not src["cita"].strip():
                errors.append(f"{where} ({src['id']}): falta 'cita'")
            if not isinstance(src.get("verificada"), bool):
                errors.append(f"{where} ({src['id']}): 'verificada' debe ser true o false")

    data_files = sorted(p for p in DATA.rglob("*.json") if p != SOURCES_FILE)
    for path in data_files:
        rel = path.relative_to(ROOT)
        doc = load(path, errors)
        if doc is None:
            continue
        seen: set[str] = set()
        records = check_container(path, doc, errors)
        schema_check = SCHEMA_CHECKS.get(doc.get("esquema")) if isinstance(doc, dict) else None
        if schema_check:
            schema_check(rel, records, errors)
        for i, rec in enumerate(records):
            where = f"{rel}[{i}]"
            if not isinstance(rec, dict):
                errors.append(f"{where}: cada registro debe ser un objeto")
                continue
            rid = rec.get("id")
            if not isinstance(rid, str) or not rid:
                errors.append(f"{where}: falta 'id'")
            elif rid in seen:
                errors.append(f"{where}: id repetido '{rid}'")
            else:
                seen.add(rid)
            certainty = rec.get("certeza")
            if certainty not in VALID_CERTAINTY:
                errors.append(
                    f"{where} ({rid}): 'certeza' debe ser una de {sorted(VALID_CERTAINTY)}")
            document = rec.get("documento")
            if document is not None and (not isinstance(document, str) or not (ROOT / document).is_file()):
                errors.append(f"{where} ({rid}): 'documento' no existe: {document!r}")
            sources = rec.get("fuentes", [])
            if certainty != "equilibrio":
                if not isinstance(sources, list) or not sources:
                    errors.append(f"{where} ({rid}): necesita al menos una fuente en 'fuentes'")
                    continue
                for sid in sources:
                    if sid not in source_ids:
                        errors.append(f"{where} ({rid}): fuente desconocida '{sid}'")

    if errors:
        print("Datos NO válidos:")
        for err in errors:
            print("  -", err)
        return 1
    print(f"Datos válidos: {len(data_files)} archivo(s) de datos, {len(source_ids)} fuente(s).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
