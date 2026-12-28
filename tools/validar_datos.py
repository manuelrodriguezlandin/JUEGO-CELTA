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
    maximum age, and no more births a year than gestation allows; "agenda": the
    slots manana, tarde and velada (codes 0-2, 12 monthly minutes), dense codes
    in file order for places and activities (place 0 "casa" near home, activity
    0 "descansar" for any age, every slot, at home all year), known efforts,
    noises, slots, places and calendar tasks, tendencies above zero for the four
    age groups, evening activities with a near-home variant and an evening
    weight, combinations, demands and feasts that refer to what exists, a
    capacity curve from age 0 and every named parameter (AGENDA_PARAMETERS);
    "asamblea": every named parameter once with its unit and range
    (ASSEMBLY_PARAMETERS), the five indicators with their codes, one phrase for
    every reason the vote can show, one proposal for each kind 100-112 with
    known seasons, 1-3 parameters, one default option, and amounts and
    reductions in range that tell the options apart; "comida": every named
    parameter once (FOOD_PARAMETERS, dates "MM-DD"), consumption units from age 0
    going up, the four species with their amounts; "clima": every named parameter
    (CLIMATE_PARAMETERS), the eight weather events with codes, letters and dates,
    and one response per crop with the multipliers A-G and T in 0..1;
    "zonas" (ADR 0055): seven kinds and six errands with dense codes, known
    places and activities, one kind per (activity, place), sites on a place of
    their kinds, a "lugar_zona" for every place of a kind, every named
    parameter once (ZONES_PARAMETERS);
    "necesidades" (ADR 0047): every named parameter once (NEEDS_PARAMETERS),
    the word thresholds going down, one "dureza" in 0..1.5 for every activity
    of actividades.json (0 for "descansar"), the six places to sleep
    (NEEDS_SITES) and the twelve months with a mean temperature;
    "construccion" (ADR 0043): works, tasks, materials, sources, tools, sites,
    months 1-12, the norm 100 lists and every named parameter (check_construction);
    "habilidades" (ADR 0037): one "curva" and one "efectos_nivel" with their
    ranges (11 values per effect, monotonic, yield 1 at level 7), the skills
    with dense codes whose ids match SKILL_IDS, known aptitudes, tasks with a
    difficulty 1-10 and the typical yearly hours of "inicio"; "practica"
    records that refer to an activity, place and slots of actividades.json and
    to tasks of their skill, with shares that add up to 1.
    "vecinos", "conflictos" and "guerra" (ADR 0063): records with fixed dense
    codes (NEIGHBOUR_IDS, CONFLICT_*_IDS, STANCE_IDS, ROLE_IDS, WOUND_IDS),
    known classes, scales and sites, shares by scale adding up to 1, factors on
    known outcomes, one compensation per weight and one violence per scale, and
    every named parameter once with min <= max.

Exit code 0 when everything is valid, 1 otherwise. Uses only the standard library.
"""

from __future__ import annotations

import json
import re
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
        # E2s (ADR 0079): the seed dose of the crops of the food, mirrored by
        # galsim::seed_doses_from_json (sim/src/food.cpp).
        dose = rec.get("simiente_kg_ha")
        if dose is None:
            continue
        if rec.get("id") not in FOOD_CROP_IDS:
            errors.append(f"{where}: 'simiente_kg_ha' solo en los cultivos de la comida {sorted(FOOD_CROP_IDS)}")
            continue
        if not isinstance(dose, dict):
            errors.append(f"{where}: 'simiente_kg_ha' debe ser un objeto")
            continue
        value = dose.get("valor")
        rng = dose.get("rango")
        if not is_number(value) or not 0 < value <= 1000:
            errors.append(f"{where}: 'simiente_kg_ha.valor' debe estar en (0, 1000]")
        elif not (isinstance(rng, list) and len(rng) == 2 and all(is_number(x) for x in rng) and 0 < rng[0] <= value <= rng[1]):
            errors.append(f"{where}: 'simiente_kg_ha.rango' debe ser [mín, máx] con el valor dentro")
        if dose.get("certeza") not in VALID_CERTAINTY:
            errors.append(f"{where}: 'simiente_kg_ha.certeza' debe ser una de {sorted(VALID_CERTAINTY)}")
        if not isinstance(dose.get("fuentes"), list) or not dose.get("fuentes"):
            errors.append(f"{where}: 'simiente_kg_ha' necesita 'fuentes'")


FOOD_CROP_IDS = {"espelta", "cebada", "mijo", "panizo", "haba"}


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
        # The certainty of the energy can differ from that of the gathering (P1634).
        if "certeza_kcal" in rec:
            if "kcal_100g" not in rec:
                errors.append(f"{where}: 'certeza_kcal' sin 'kcal_100g'")
            if rec["certeza_kcal"] not in VALID_CERTAINTY:
                errors.append(f"{where}: 'certeza_kcal' debe ser una de {sorted(VALID_CERTAINTY)}")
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


# Named parameters of data/actividades.json -> unit. Mirrors kParameters in
# sim/src/agenda.cpp (a new parameter goes in both places).
AGENDA_PARAMETERS = {
    "edad_trabajo": "anios", "edad_adulta": "anios", "dias_final_embarazo": "dias",
    "dias_puerperio": "dias", "dias_parida": "dias", "dias_parida_sola": "dias", "dias_parida_dos": "dias", "dias_crianza": "dias", "edad_vive_con_hijos": "anios",
    "edad_cuida_ninos": "anios", "edad_cuida_hermanos_hasta": "anios", "exponente_tareas_fijas": "exponente", "capacidad_minima_fija": "proporcion",
    "dias_castro_nuevo": "dias", "edad_lleva_el_hogar": "anios", "parentesco_maximo_hogar": "generaciones",
    "umbral_combinar": "proporcion", "dias_duelo": "dias", "dias_duelo_faena": "dias",
    "edad_reunion_duelo": "anios", "parentesco_reunion_duelo": "generaciones",
}
AGENDA_SLOTS = ["manana", "tarde", "velada"]
AGENDA_TYPES = {"franja", "lugar", "actividad", "combinacion", "demanda", "fiesta", "capacidad", "parametro"}
AGENDA_EFFORTS = {"ninguno", "fuerza", "destreza"}
AGENDA_NOISES = {"no", "suave", "si"}
AGENDA_GROUPS = ("nina", "nino", "mujer", "hombre")
# Twin of the variant conditions of agenda_from_json (ADR 0026, 0043).
AGENDA_CONDITIONS = {"castro_nuevo", "obra_casa", "obra_reparacion", "obra"}
DAYS_IN_MONTH = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]


def task_months(file_name: str) -> dict[str, list]:
    """Months of each seasonal task of calendario.json (empty if unreadable)."""
    try:
        doc = json.loads((DATA / file_name).read_text(encoding="utf-8"))
        return {rec["id"]: rec.get("meses") for rec in doc["registros"]
                if isinstance(rec, dict) and isinstance(rec.get("id"), str)}
    except (OSError, json.JSONDecodeError, KeyError, TypeError):
        return {}


def text_id(value):
    """The value when it is text, else None: a list or a number where an id
    goes must give a readable error, not a TypeError on a set or dict lookup."""
    return value if isinstance(value, str) else None


def check_agenda(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::agenda_from_json (sim/src/agenda.cpp)."""
    tasks = ids_in("calendario.json")
    months_of_task = task_months("calendario.json")
    by_type: dict[str, list[tuple[str, dict]]] = {t: [] for t in AGENDA_TYPES}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = text_id(rec.get("tipo"))
        if kind not in AGENDA_TYPES:
            errors.append(f"{where}: 'tipo' debe ser uno de {sorted(AGENDA_TYPES)}")
            continue
        by_type[kind].append((where, rec))

    def slot_list(where, rec, key, allowed=None):
        listed = rec.get(key)
        if (not isinstance(listed, list) or not listed or len(set(map(str, listed))) != len(listed)
                or any(s not in AGENDA_SLOTS for s in listed)):
            errors.append(f"{where}: '{key}' debe ser una lista de franjas {AGENDA_SLOTS} sin repetir")
            return set()
        if allowed is not None and not set(listed) <= allowed:
            errors.append(f"{where}: '{key}' solo puede tener franjas de la actividad")
        return set(listed)

    slots = by_type["franja"]
    if [rec.get("id") for _, rec in slots] != AGENDA_SLOTS:
        errors.append(f"{rel}: las franjas deben ser exactamente {AGENDA_SLOTS}, en ese orden")
    for code, (where, rec) in enumerate(slots):
        if not is_int(rec.get("codigo")) or rec["codigo"] != code:
            errors.append(f"{where}: 'codigo' debe ser {code}")
        check_text(where, rec, "nombre", errors)
        minutes = rec.get("minutos_mes")
        if not isinstance(minutes, list) or len(minutes) != 12 or not all(is_int(m) and 1 <= m <= 720 for m in minutes):
            errors.append(f"{where}: 'minutos_mes' debe tener 12 enteros entre 1 y 720")

    places: dict[str, bool] = {}
    for code, (where, rec) in enumerate(by_type["lugar"]):
        if not is_int(rec.get("codigo")) or rec["codigo"] != code:
            errors.append(f"{where}: los códigos de lugar van seguidos desde 0, en el orden del archivo")
        check_text(where, rec, "id", errors)
        check_text(where, rec, "nombre", errors)
        if not isinstance(rec.get("cerca_de_casa"), bool):
            errors.append(f"{where}: 'cerca_de_casa' debe ser true o false")
        if text_id(rec.get("id")) is not None:
            places[rec["id"]] = rec.get("cerca_de_casa") is True
    if not by_type["lugar"] or by_type["lugar"][0][1].get("id") != "casa" or not places.get("casa"):
        errors.append(f"{rel}: el lugar 0 debe ser 'casa', cerca de casa")

    activities: dict[str, set] = {}
    efforts: dict[str, str] = {}
    for code, (where, rec) in enumerate(by_type["actividad"]):
        aid = text_id(rec.get("id"))
        if not is_int(rec.get("codigo")) or rec["codigo"] != code:
            errors.append(f"{where}: los códigos de actividad van seguidos desde 0, en el orden del archivo")
        check_text(where, rec, "id", errors)
        check_text(where, rec, "nombre", errors)
        if text_id(rec.get("esfuerzo")) not in AGENDA_EFFORTS:
            errors.append(f"{where}: 'esfuerzo' debe ser uno de {sorted(AGENDA_EFFORTS)}")
        efforts[aid] = rec.get("esfuerzo")
        if not (is_int(rec.get("edad_min")) and 0 <= rec["edad_min"] <= 120):
            errors.append(f"{where}: 'edad_min' debe ser un entero entre 0 y 120")
        tendency = rec.get("tendencia")
        if (not isinstance(tendency, dict)
                or not all(is_number(tendency.get(g)) and 0 < tendency[g] <= 100 for g in AGENDA_GROUPS)):
            errors.append(f"{where}: 'tendencia' necesita {list(AGENDA_GROUPS)} mayores que 0 y como mucho 100 "
                          "(costumbre, nunca prohibición)")
        own = slot_list(where, rec, "franjas")
        activities[aid] = own
        evening = rec.get("peso_velada")
        if "velada" in own:
            # 0: only by assignment (the night watch, ADR 0063 §16.1.1), never chosen freely.
            if not (is_number(evening) and 0 <= evening <= 1000):
                errors.append(f"{where}: una actividad de la velada necesita 'peso_velada' entre 0 y 1000")
        elif evening is not None:
            errors.append(f"{where}: 'peso_velada' solo en actividades de la velada")
        variants = rec.get("variantes")
        near = False
        all_year_home = False
        if not isinstance(variants, list) or not variants:
            errors.append(f"{where}: 'variantes' debe ser una lista no vacía")
            variants = []
        for v in variants:
            if not isinstance(v, dict) or text_id(v.get("lugar")) not in places:
                errors.append(f"{where}: variante con un 'lugar' desconocido")
                continue
            if not (is_number(v.get("peso")) and 0 <= v["peso"] <= 1000):
                errors.append(f"{where}: el 'peso' de una variante debe ser un número entre 0 y 1000")
            if "tarea" in v and "meses" in v:
                errors.append(f"{where}: una variante lleva 'tarea' o 'meses', no los dos")
            if "condicion" in v and v["condicion"] not in AGENDA_CONDITIONS:
                errors.append(f"{where}: la 'condicion' de una variante debe ser una de {sorted(AGENDA_CONDITIONS)}")
            if "tarea" in v and text_id(v["tarea"]) not in tasks:
                errors.append(f"{where}: tarea desconocida {v['tarea']!r} (calendario.json)")
            if "meses" in v:
                months = v["meses"]
                if (not isinstance(months, list) or not months or len(set(map(str, months))) != len(months)
                        or not all(is_int(m) and 1 <= m <= 12 for m in months)):
                    errors.append(f"{where}: 'meses' debe ser una lista de meses del 1 al 12 sin repetir")
            near = near or places[v["lugar"]]
            if v["lugar"] == "casa" and "tarea" not in v and "meses" not in v and is_number(v.get("peso")) and v["peso"] > 0:
                all_year_home = True
        if "velada" in own and not near:
            errors.append(f"{where}: una actividad de la velada necesita una variante cerca de casa")
        if text_id(rec.get("ruido")) not in AGENDA_NOISES:
            errors.append(f"{where}: 'ruido' debe ser uno de {sorted(AGENDA_NOISES)}")
        if code == 0 and (aid != "descansar" or rec.get("esfuerzo") != "ninguno" or rec.get("edad_min") != 0
                          or own != set(AGENDA_SLOTS) or not all_year_home):
            errors.append(f"{where}: la actividad 0 debe ser 'descansar': sin esfuerzo, a cualquier edad, "
                          "en todas las franjas y en casa todo el año")

    for where, rec in by_type["combinacion"]:
        primary, secondary = text_id(rec.get("principal")), text_id(rec.get("secundaria"))
        if primary not in activities or secondary not in activities:
            errors.append(f"{where}: 'principal' o 'secundaria' desconocida")
            continue
        if primary == secondary or secondary == "descansar":
            errors.append(f"{where}: la secundaria debe ser otra actividad, no descansar")
        slot_list(where, rec, "franjas", activities[primary])
        if not (is_number(rec.get("rendimiento")) and 0 < rec["rendimiento"] <= 1):
            errors.append(f"{where}: 'rendimiento' debe ser mayor que 0 y como mucho 1")

    demands = set()
    for where, rec in by_type["demanda"]:
        did = text_id(rec.get("id"))
        if did is None or not did.strip():
            errors.append(f"{where}: falta 'id'")
        elif did in demands:
            errors.append(f"{where}: demanda repetida")
        demands.add(did)
        activity = text_id(rec.get("actividad"))
        if activity not in activities or activity == "descansar":
            errors.append(f"{where}: 'actividad' desconocida (descansar no es una tarea)")
            continue
        slot_list(where, rec, "franjas", activities[activity])
        scope = rec.get("ambito")
        if scope == "casa":
            if not (is_int(rec.get("por_casa")) and 1 <= rec["por_casa"] <= 10):
                errors.append(f"{where}: 'por_casa' debe ser un entero entre 1 y 10")
            if text_id(rec.get("condicion")) not in ("siempre", "con_ninos"):
                errors.append(f"{where}: 'condicion' debe ser siempre o con_ninos")
            for flag in ("hogar", "brazos"):
                if flag in rec and not isinstance(rec[flag], bool):
                    errors.append(f"{where}: '{flag}' debe ser true o false")
            turn = rec.get("personas_por_turno")
            if turn is not None and not (is_int(turn) and 1 <= turn <= 100):
                errors.append(f"{where}: 'personas_por_turno' debe ser un entero entre 1 y 100")
        elif scope == "castro":
            if not (is_int(rec.get("casas_por_persona")) and 1 <= rec["casas_por_persona"] <= 1000):
                errors.append(f"{where}: 'casas_por_persona' debe ser un entero entre 1 y 1000")
            for key in ("personas_por_turno", "hogar", "brazos"):
                if key in rec:
                    errors.append(f"{where}: '{key}' solo en demandas de casa")
        else:
            errors.append(f"{where}: 'ambito' debe ser casa o castro")

    feast_days = set()
    if len(demands) > 32:
        errors.append(f"{rel}: como mucho 32 demandas")
    for where, rec in by_type["fiesta"]:
        month, day = rec.get("mes"), rec.get("dia")
        if "fin_de_tarea" in rec:
            # The last day of the last month of a calendar task.
            listed = months_of_task.get(text_id(rec["fin_de_tarea"]))
            if "mes" in rec or "dia" in rec:
                errors.append(f"{where}: una fiesta lleva 'fin_de_tarea' o 'mes' y 'dia', no los dos")
            if not isinstance(listed, list) or not listed or not all(is_int(m) and 1 <= m <= 12 for m in listed):
                errors.append(f"{where}: 'fin_de_tarea' debe ser una tarea de calendario.json con sus meses")
                continue
            month = max(listed)
            day = DAYS_IN_MONTH[month - 1]
        kept = rec.get("mantiene", [])
        if not isinstance(kept, list) or any(text_id(d) not in demands for d in kept) or len(set(map(str, kept))) != len(kept):
            errors.append(f"{where}: 'mantiene' debe ser una lista de ids de demanda, sin repetir")
        if not (is_int(month) and 1 <= month <= 12 and is_int(day) and 1 <= day <= DAYS_IN_MONTH[month - 1]):
            errors.append(f"{where}: 'mes' y 'dia' deben ser un día del calendario (sin 29 de febrero)")
        elif (month, day) in feast_days:
            errors.append(f"{where}: dos fiestas el mismo día")
        else:
            feast_days.add((month, day))
        activity, place = text_id(rec.get("actividad")), text_id(rec.get("lugar"))
        if activity not in activities or place not in places:
            errors.append(f"{where}: 'actividad' o 'lugar' desconocido")
        elif not places[place] or activities[activity] != set(AGENDA_SLOTS) or efforts.get(activity) == "fuerza":
            errors.append(f"{where}: una fiesta es cerca de casa, con una actividad de todas las franjas y sin fuerza")
        slots = rec.get("franjas", {})
        if not isinstance(slots, dict):
            errors.append(f"{where}: 'franjas' debe ser un objeto franja -> actividad y lugar")
            slots = {}
        for slot, plan in slots.items():
            if slot not in AGENDA_SLOTS or not isinstance(plan, dict):
                errors.append(f"{where}: 'franjas' nombra una franja desconocida ({slot})")
                continue
            act, plc = text_id(plan.get("actividad")), text_id(plan.get("lugar"))
            if act not in activities or plc not in places:
                errors.append(f"{where}: 'actividad' o 'lugar' desconocido en 'franjas'")
            elif slot not in activities[act] or efforts.get(act) == "fuerza":
                errors.append(f"{where}: la actividad de una franja de fiesta debe caber en esa franja y no pedir fuerza")

    previous = None
    for where, rec in by_type["capacidad"]:
        start = rec.get("edad_desde")
        if not (is_int(start) and 0 <= start <= 120) or (previous is None and start != 0) or (
                previous is not None and start <= previous):
            errors.append(f"{where}: las bandas de capacidad empiezan en 0 y van en edad creciente")
        previous = start if is_int(start) else previous
        for key in ("fuerza", "destreza"):
            if not (is_number(rec.get(key)) and 0 <= rec[key] <= 2):
                errors.append(f"{where}: '{key}' debe ser un número entre 0 y 2")
    if not by_type["capacidad"]:
        errors.append(f"{rel}: falta la curva de capacidad por edad")

    seen = {}
    for where, rec in by_type["parametro"]:
        pid = text_id(rec.get("id"))
        if pid not in AGENDA_PARAMETERS:
            errors.append(f"{where}: parámetro desconocido")
            continue
        seen[pid] = rec.get("valor")
        unit = AGENDA_PARAMETERS[pid]
        if rec.get("unidad") != unit:
            errors.append(f"{where}: 'unidad' debe ser {unit}")
        value = rec.get("valor")
        if unit == "proporcion":
            if not (is_number(value) and 0 <= value <= 1):
                errors.append(f"{where}: 'valor' debe ser una proporción entre 0 y 1")
        elif not (is_int(value) and 0 <= value <= 36500):
            errors.append(f"{where}: 'valor' debe ser un entero entre 0 y 36500")
    for missing in sorted(set(AGENDA_PARAMETERS) - set(seen)):
        errors.append(f"{rel}: falta el parámetro '{missing}'")
    if is_int(seen.get("edad_trabajo")) and is_int(seen.get("edad_adulta")) and seen["edad_trabajo"] >= seen["edad_adulta"]:
        errors.append(f"{rel}: 'edad_trabajo' debe ser menor que 'edad_adulta'")
    if "exponente_tareas_fijas" in seen and seen["exponente_tareas_fijas"] not in (1, 2) or isinstance(
            seen.get("exponente_tareas_fijas"), bool):
        errors.append(f"{rel}: 'exponente_tareas_fijas' debe ser 1 o 2")
    # P1637: the days of parida grow with the women of her house, inside the puerperio.
    order = [seen.get(k) for k in ("dias_parida_sola", "dias_parida", "dias_parida_dos", "dias_puerperio")]
    if all(is_int(v) for v in order) and not order[0] <= order[1] <= order[2] <= order[3]:
        errors.append(f"{rel}: debe ser dias_parida_sola <= dias_parida <= dias_parida_dos <= dias_puerperio")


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


# Named parameters of data/asamblea.json -> (unit, minimum, maximum, integer).
# Mirrors kParameters in sim/src/assembly.cpp (a new parameter goes in both
# places, with the same unit and range).
ASSEMBLY_PARAMETERS = {
    "propuestas_por_asamblea": ("propuestas", 1, 13, True),
    "peso_base": ("peso", 0, 10, False), "peso_edad": ("peso", 0, 10, False),
    "edad_peso_edad": ("anios", 16, 100, True),
    "peso_prestigio_maximo": ("peso", 0, 10, False), "prestigio_inicial": ("peso", 0, 10, False),
    "peso_por_casa_pariente": ("peso", 0, 10, False),
    "parentesco_casa_pariente": ("generaciones", 1, 8, True),
    "peso_parientes_maximo": ("peso", 0, 10, False), "peso_maximo": ("peso", 0, 100, False),
    "edad_minima_cabeza": ("anios", 12, 100, True),
    "voz_fraccion": ("proporcion", 0, 1, False), "umbral_sale": ("proporcion", 0, 1, False),
    "mayoria": ("proporcion", 0, 1, False), "arrastre_indecisas": ("factor", 0, 10, False),
    "banda_neutral": ("postura", 0, 0.99, False), "insistir_voz": ("factor", 1, 10, False),
    "insistir_coste_minimo": ("confianza", 0, 100, True), "insistir_coste_maximo": ("confianza", 0, 100, True),
    "confianza_inicial_minima": ("confianza", 0, 100, True),
    "confianza_inicial_maxima": ("confianza", 0, 100, True),
    "confianza_mucho": ("confianza", 0, 100, True), "confianza_bastante": ("confianza", 0, 100, True),
    "confianza_poco": ("confianza", 0, 100, True), "confianza_acierto": ("confianza", 0, 100, True),
    "confianza_error": ("confianza", -100, 0, True),
    "peso_razon_necesidad": ("factor", 0, 10, False), "peso_razon_esfuerzo": ("factor", 0, 10, False),
    "peso_razon_riesgo": ("factor", 0, 10, False), "peso_razon_solidaridad": ("factor", 0, 10, False),
    "peso_razon_confianza": ("factor", 0, 10, False), "inercia": ("postura", 0, 1, False),
    "esfuerzo_base": ("factor", 0, 10, False), "peso_aporte": ("factor", 0, 10, False),
    "cumplir_a_favor": ("probabilidad", 0, 1, False), "cumplir_pendiente_postura": ("factor", 0, 10, False),
    "cumplir_confianza": ("factor", 0, 10, False), "cumplir_minimo": ("probabilidad", 0, 1, False),
    "cumplir_maximo": ("probabilidad", 0, 1, False),
    "brazos_fuerza_minima": ("proporcion", 0, 1, False),
    "pocos_brazos_umbral": ("personas_por_brazo", 0, 100, False),
    "pocos_brazos_escala": ("personas_por_brazo", 0.01, 100, False),
    "ninos_edad": ("anios", 1, 18, True), "ninos_factor": ("factor", 0, 100, False),
    "sustituto_sin_techo": ("indicador", 0, 1, False), "sustituto_poca_comida": ("indicador", 0, 1, False),
    "sustituto_ganado": ("indicador", 0, 1, False),
    "poca_comida_semanas": ("semanas", 0, 52, False), "poca_comida_escala": ("semanas", 0.1, 52, False),
    "ganado_factor": ("factor", 0, 10, False),
}
ASSEMBLY_INDICATORS = ["sin_techo", "poca_comida", "pocos_brazos", "ninos", "ganado"]
ASSEMBLY_REASONS = {"necesidad", "esfuerzo", "riesgo", "solidaridad", "confianza", "inercia"}
ASSEMBLY_POLES = {"riesgo": {"atrevida", "prudente"},
                  "solidaridad": {"generosa", "celosa", "pedida", "pedida_2", "pedida_3", "lleva", "prepara"}}
# P1750: the phrases of the house asked for the 115 only go against.
ASSEMBLY_AGAINST_ONLY = {"pedida", "pedida_2", "pedida_3", "lleva", "prepara"}
ASSEMBLY_SEASONS = {"primavera", "verano", "otono", "invierno"}
ASSEMBLY_TYPES = {"parametro", "indicador", "frase", "propuesta"}


_PROPER_NAMES = None


def starts_with_name(where, text, errors):
    """P1310 (Iria): a reason of the assembly can go second in a doubt, after «pero», with its first
    letter in lower case: it never starts with a proper name (a person of nombres.json or a castro)."""
    global _PROPER_NAMES
    if not isinstance(text, str) or not text.strip():
        return
    if _PROPER_NAMES is None:
        _PROPER_NAMES = {"Castrolandín", "Alto", "Roma"}
        try:
            names = json.loads((DATA / "nombres.json").read_text(encoding="utf-8"))
            _PROPER_NAMES |= {r.get("nombre") for r in names.get("registros", []) if isinstance(r, dict)}
        except (OSError, ValueError):
            pass
    first = re.split(r"[\s,.;:¿?¡!]", text.strip(), maxsplit=1)[0]
    if first in _PROPER_NAMES:
        errors.append(f"{where}: una razón no empieza por un nombre propio («{first}»): tras «pero» iría en minúscula (P1310)")


def check_assembly(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::assembly_from_json (sim/src/assembly.cpp)."""
    seen_params: dict[str, float] = {}
    indicators: dict[str, int] = {}
    phrases: set[tuple] = set()
    kinds: set[int] = set()

    def in_range(value, lo, hi):
        return is_number(value) and lo <= value <= hi

    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        rid = rec.get("id")
        where = f"{rel}[{i}] ({rid})"
        kind = text_id(rec.get("tipo"))
        if kind not in ASSEMBLY_TYPES:
            errors.append(f"{where}: 'tipo' debe ser uno de {sorted(ASSEMBLY_TYPES)}")
            continue
        if kind == "parametro":
            if rid not in ASSEMBLY_PARAMETERS:
                errors.append(f"{where}: parámetro desconocido")
                continue
            unit, lo, hi, integer = ASSEMBLY_PARAMETERS[rid]
            if rec.get("unidad") != unit:
                errors.append(f"{where}: 'unidad' debe ser '{unit}'")
            value = rec.get("valor")
            if not in_range(value, lo, hi) or (integer and not is_int(value)):
                errors.append(f"{where}: 'valor' debe ser {'un entero' if integer else 'un número'} entre {lo} y {hi}")
            else:
                seen_params[rid] = value
        elif kind == "indicador":
            if rid not in ASSEMBLY_INDICATORS or rec.get("codigo") != ASSEMBLY_INDICATORS.index(rid):
                errors.append(f"{where}: los indicadores son {ASSEMBLY_INDICATORS} con códigos 0 a 4")
            else:
                indicators[rid] = rec["codigo"]
        elif kind == "frase":
            reason = text_id(rec.get("razon"))
            which = rec.get("cual")
            sign = rec.get("signo")
            if reason not in ASSEMBLY_REASONS:
                errors.append(f"{where}: 'razon' desconocida")
                continue
            allowed = (set(ASSEMBLY_INDICATORS) if reason == "necesidad" else ASSEMBLY_POLES.get(reason, {None}))
            if text_id(which) not in allowed and not (which is None and None in allowed):
                errors.append(f"{where}: 'cual' no vale para la razón '{reason}'")
            if sign not in (1, -1) or isinstance(sign, bool):
                errors.append(f"{where}: 'signo' debe ser 1 o -1")
            elif text_id(which) in ASSEMBLY_AGAINST_ONLY and sign != -1:
                errors.append(f"{where}: la frase '{which}' solo va en contra (signo -1)")
            check_text(where, rec, "texto", errors)
            starts_with_name(where, rec.get("texto"), errors)
            key = (reason, which if isinstance(which, str) else None, sign)
            if key in phrases:
                errors.append(f"{where}: frase repetida")
            phrases.add(key)
        else:
            check_proposal(where, rec, errors, kinds)

    for missing in sorted(set(ASSEMBLY_PARAMETERS) - set(seen_params)):
        errors.append(f"{rel}: falta el parámetro '{missing}'")
    for missing in [k for k in ASSEMBLY_INDICATORS if k not in indicators]:
        errors.append(f"{rel}: falta el indicador '{missing}'")
    for code in range(100, 113):
        if code not in kinds:
            errors.append(f"{rel}: falta la propuesta {code}")
    needed = [("inercia", None, -1)]
    for sign in (1, -1):
        needed += [("necesidad", k, sign) for k in ASSEMBLY_INDICATORS]
        needed += [(r, pole, sign) for r, poles in ASSEMBLY_POLES.items() for pole in sorted(poles)
                   if sign == -1 or pole not in ASSEMBLY_AGAINST_ONLY]
        needed += [("esfuerzo", None, sign), ("confianza", None, sign)]
    for key in needed:
        if key not in phrases:
            errors.append(f"{rel}: falta la frase {key}")
    p = seen_params
    for low, high in (("peso_base", "peso_maximo"), ("insistir_coste_minimo", "insistir_coste_maximo"),
                      ("confianza_inicial_minima", "confianza_inicial_maxima"), ("confianza_poco", "confianza_bastante"),
                      ("confianza_bastante", "confianza_mucho"), ("cumplir_minimo", "cumplir_maximo")):
        if low in p and high in p and p[low] > p[high]:
            errors.append(f"{rel}: '{low}' no puede ser mayor que '{high}'")


def check_proposal(where, rec, errors: list[str], kinds: set[int]) -> None:
    code = rec.get("codigo")
    if not is_int(code) or not (100 <= code <= 112 or code in (114, 115)):
        errors.append(f"{where}: 'codigo' debe ser un tipo de propuesta (100-112, 114, 115)")
    elif code in kinds:
        errors.append(f"{where}: 'codigo' repetido")
    else:
        kinds.add(code)
    check_text(where, rec, "nombre", errors)
    seasons = rec.get("estaciones")
    if (not isinstance(seasons, list) or not seasons or len(set(map(str, seasons))) != len(seasons)
            or any(s not in ASSEMBLY_SEASONS for s in seasons)):
        errors.append(f"{where}: 'estaciones' debe ser una lista sin repetir de {sorted(ASSEMBLY_SEASONS)}")
    params = rec.get("parametros")
    if not isinstance(params, list) or not 1 <= len(params) <= 3:
        errors.append(f"{where}: 'parametros' debe tener de 1 a 3 parámetros")
        return
    ranges = []
    for j, prm in enumerate(params):
        if not isinstance(prm, dict) or not isinstance(prm.get("nombre"), str) or not prm["nombre"].strip():
            errors.append(f"{where}: el parámetro {j} necesita 'nombre'")
            ranges.append(None)
            continue
        if "castro" in prm:
            if prm["castro"] != "vecino":
                errors.append(f"{where}: 'castro' solo puede ser 'vecino'")
            ranges.append(None)
        elif is_int(prm.get("minimo")) and is_int(prm.get("maximo")) and prm["minimo"] <= prm["maximo"]:
            ranges.append((prm["minimo"], prm["maximo"]))
            if "libre" in prm and prm["libre"] is not True:
                errors.append(f"{where}: 'libre' solo puede ser true")
        else:
            errors.append(f"{where}: el parámetro {j} necesita enteros 'minimo' <= 'maximo'")
            ranges.append(None)

    def amounts_ok(values, what):
        if not isinstance(values, list) or len(values) != len(ranges) or not all(is_int(v) for v in values):
            errors.append(f"{where}: '{what}' debe tener {len(ranges)} enteros")
            return False
        for v, rng in zip(values, ranges):
            if (rng is None and v < 1) or (rng is not None and not rng[0] <= v <= rng[1]):
                errors.append(f"{where}: '{what}' fuera de rango")
                return False
        return True

    def comparable(values):
        return tuple(v for v, prm in zip(values, params)
                     if not (isinstance(prm, dict) and ("castro" in prm or prm.get("libre") is True)))

    options = rec.get("opciones")
    if not isinstance(options, list) or not 2 <= len(options) <= 16:
        errors.append(f"{where}: 'opciones' debe tener de 2 a 16 opciones")
        return
    ids, amounts, defaults = set(), [], 0
    for j, opt in enumerate(options):
        at = f"{where} opción {j}"
        if not isinstance(opt, dict):
            errors.append(f"{at}: debe ser un objeto")
            continue
        oid = opt.get("id")
        if (not isinstance(oid, str) or not 1 <= len(oid) <= 8
                or any(not ("a" <= c <= "z" or "0" <= c <= "9") for c in oid)):
            errors.append(f"{at}: 'id' debe tener de 1 a 8 letras minúsculas o cifras")
        elif oid in ids:
            errors.append(f"{at}: 'id' repetido")
        ids.add(oid)
        check_text(at, opt, "texto", errors)
        # P1308: no option is called «a medias» (the reduced result is «rebajada»; the option, «Mitad y mitad»).
        if isinstance(opt.get("texto"), str) and re.match(r"\s*a medias\b", opt["texto"], re.IGNORECASE):
            errors.append(f"{at}: ninguna opción se llama «a medias» (P1308): {opt['texto']!r}")
        default = "por_defecto" in opt
        if default and opt["por_defecto"] is not True:
            errors.append(f"{at}: 'por_defecto' solo puede ser true")
        defaults += default
        if "parametros" not in opt:
            errors.append(f"{at}: falta 'parametros'")
            continue
        values = opt["parametros"]
        if values is not None and amounts_ok(values, "parametros"):
            amounts.append(comparable(values))
        if default:
            for k in ("rebaja", "texto_rebaja", "esfuerzo", "riesgo", "reparto", "necesidad", "razones"):
                if k in opt:
                    errors.append(f"{at}: la opción por defecto no lleva '{k}'")
            continue
        if values is None:
            errors.append(f"{at}: solo la opción por defecto puede tener 'parametros': null")
        if "rebaja" not in opt:
            errors.append(f"{at}: falta 'rebaja' (null si no tiene)")
        elif opt["rebaja"] is not None and amounts_ok(opt["rebaja"], "rebaja"):
            if isinstance(values, list) and comparable(opt["rebaja"]) == comparable(values):
                errors.append(f"{at}: la 'rebaja' es igual a la opción")
        if opt.get("rebaja") is not None:
            check_text(at, opt, "texto_rebaja", errors)
        elif "texto_rebaja" in opt:
            errors.append(f"{at}: 'texto_rebaja' sin 'rebaja'")
        for k in ("esfuerzo", "riesgo", "reparto"):
            if not is_number(opt.get(k)) or not -1 <= opt[k] <= 1:
                errors.append(f"{at}: '{k}' debe ser un número entre -1 y 1")
        need = opt.get("necesidad")
        if not isinstance(need, dict):
            errors.append(f"{at}: 'necesidad' debe ser un objeto")
        else:
            for k, v in need.items():
                if k not in ASSEMBLY_INDICATORS:
                    errors.append(f"{at}: indicador desconocido '{k}'")
                elif not is_number(v) or not -1 <= v <= 1:
                    errors.append(f"{at}: la necesidad debe estar entre -1 y 1")
        if "razones" in opt:  # P1010: las frases propias de la opción, las tres o ninguna
            own = opt["razones"]
            if (not isinstance(own, dict) or set(own) != {"a_favor", "en_contra", "sin_decidir"}
                    or any(not isinstance(v, str) or not v.strip() for v in own.values())):
                errors.append(f"{at}: 'razones' debe tener 'a_favor', 'en_contra' y 'sin_decidir' con texto")
            elif isinstance(own, dict):
                for k, v in own.items():
                    starts_with_name(f"{at}.razones.{k}", v, errors)
    if defaults != 1:
        errors.append(f"{where}: debe haber exactamente una opción 'por_defecto'")
    if len(set(amounts)) != len(amounts):
        errors.append(f"{where}: dos opciones tienen las mismas cantidades")
    rejections = rec.get("rechazos", [])
    if not isinstance(rejections, list) or any(not isinstance(r, str) or not r.strip() for r in rejections):
        errors.append(f"{where}: 'rechazos' debe ser una lista de textos")
    workdays = rec.get("jornadas_por_tramo", {})
    if (not isinstance(workdays, dict)
            or any(not k.isdigit() or not is_int(v) or v < 1 for k, v in workdays.items())):
        errors.append(f"{where}: 'jornadas_por_tramo' debe asociar tipos de obra a jornadas positivas")


DEATH_SEASONS = {"invierno", "primavera", "verano", "otono"}


def check_death_causes(rel, records: list, errors: list[str]) -> None:
    """Causes of a child's death as people would tell them (P104; loader
    death_causes_from_json in sim/src/death_causes.cpp)."""
    causes: dict[str, object] = {}
    for i, rec in enumerate(records):
        where = f"{rel}[{i}]"
        if not isinstance(rec, dict):
            continue
        kind = rec.get("tipo")
        if kind not in ("causa", "regla"):
            errors.append(f"{where}: 'tipo' debe ser causa o regla")
        elif kind == "causa":
            if "frase" not in rec:
                errors.append(f"{where}: falta 'frase' (null si no se dice causa)")
            elif rec["frase"] is not None and (not isinstance(rec["frase"], str) or not rec["frase"].strip()):
                errors.append(f"{where}: 'frase' debe ser un texto o null")
            causes[rec.get("id")] = rec.get("frase")
    if not causes.get("desconocida"):
        errors.append(f"{rel}: falta la causa 'desconocida' con su frase")
    rules = 0
    for i, rec in enumerate(records):
        where = f"{rel}[{i}]"
        if not isinstance(rec, dict) or rec.get("tipo") != "regla":
            continue
        rules += 1
        lo, hi = rec.get("edad_minima_dias"), rec.get("edad_maxima_dias")
        if not (is_int(lo) and is_int(hi) and 0 <= lo <= hi <= 150 * 365):
            errors.append(f"{where}: necesita 0 <= edad_minima_dias <= edad_maxima_dias <= 150 años")
        if "estaciones" in rec:
            seasons = rec["estaciones"]
            if (not isinstance(seasons, list) or not seasons or any(x not in DEATH_SEASONS for x in seasons)
                    or len(set(seasons)) != len(seasons)):
                errors.append(f"{where}: 'estaciones' debe ser una lista sin repetir de {sorted(DEATH_SEASONS)}")
        listed = rec.get("causas")
        if (not isinstance(listed, list) or not listed or any(c not in causes for c in listed)
                or len(set(listed)) != len(listed)):
            errors.append(f"{where}: 'causas' debe ser una lista sin repetir de causas del archivo")
    if rules == 0:
        errors.append(f"{rel}: falta al menos una 'regla'")


FOOD_PARAMETERS = {
    # id: (unit, lo, hi, kind) with kind "int", "num" or "fecha". Twin of
    # kFoodParameters in sim/src/food.cpp.
    "uc_embarazo_lactancia": ("unidades", 0, 1, "num"), "dias_lactancia": ("dias", 0, 1095, "int"),
    "semanas_iniciales": ("semanas", 0, 52, "num"), "semanas_iniciales_variacion": ("proporcion", 0, 1, "num"),
    "bellota_inicial_minima": ("semanas", 0, 52, "int"), "bellota_inicial_maxima": ("semanas", 0, 52, "int"),
    "parte_sembrada_inicial": ("proporcion", 0, 1, "num"), "ganado_inicial_minimo": ("proporcion", 0, 2, "num"),
    "ganado_inicial_maximo": ("proporcion", 0, 2, "num"), "parte_ovino": ("proporcion", 0, 1, "num"),
    "superficie_invierno_persona": ("ha", 0, 5, "num"), "superficie_primavera_persona": ("ha", 0, 5, "num"),
    "parte_mijo": ("proporcion", 0, 1, "num"), "kcal_por_kg": ("kcal", 1000, 6000, "num"),
    "fecha_partos": ("fecha", 0, 0, "fecha"), "fecha_siembra_haba": ("fecha", 0, 0, "fecha"),
    "fecha_siembra_mijos": ("fecha", 0, 0, "fecha"), "fecha_cosecha_invierno": ("fecha", 0, 0, "fecha"),
    "fecha_cosecha_haba": ("fecha", 0, 0, "fecha"), "fecha_cosecha_mijos": ("fecha", 0, 0, "fecha"),
    "fecha_seleccion_ganado": ("fecha", 0, 0, "fecha"), "fecha_siembra_invierno": ("fecha", 0, 0, "fecha"),
    "fecha_bellota": ("fecha", 0, 0, "fecha"), "fecha_matanza": ("fecha", 0, 0, "fecha"),
    "fecha_banquete_solsticio": ("fecha", 0, 0, "fecha"), "fecha_leche_desde": ("fecha", 0, 0, "fecha"),
    "fecha_leche_hasta": ("fecha", 0, 0, "fecha"), "fecha_escasez_desde": ("fecha", 0, 0, "fecha"),
    "fecha_escasez_hasta": ("fecha", 0, 0, "fecha"),
    "umbral_hambre": ("proporcion", 0, 1, "num"), "hambre_baja_dias": ("dias", 1, 365, "int"),
    "hambre_media_dias": ("dias", 1, 365, "int"), "hambre_larga_dias": ("dias", 1, 365, "int"),
    "trabajo_hambre_baja": ("factor", 0, 1, "num"), "trabajo_hambre_media": ("factor", 0, 1, "num"),
    "trabajo_racion_corta": ("factor", 0, 1, "num"), "racion_corta": ("proporcion", 0, 1, "num"),
    "mortalidad_hambre_k": ("factor", 0, 20, "num"), "edad_hambre_nino": ("anios", 0, 18, "int"),
    "edad_hambre_mayor": ("anios", 30, 120, "int"), "racion_propia": ("proporcion", 0.5, 1, "num"),
    "racion_propia_minima": ("proporcion", 0.5, 1, "num"),
    "margen_escasez_semanas": ("semanas", 0, 26, "int"), "dias_entre_escaseces": ("dias", 1, 365, "int"),
    "simiente_comestible": ("proporcion", 0, 1, "num"), "bellota_parte_racion": ("proporcion", 0, 1, "num"),
    "banquete_fin_siega_dias": ("dias", 0, 10, "int"), "fecha_primeros_pastos": ("fecha", 0, 0, "fecha"),
    "comida_primeros_pastos_dias": ("dias", 0, 5, "num"), "semanas_recien_llegado": ("semanas", 0, 52, "int"),
    "ayuda_dias": ("dias", 0, 60, "int"), "ayuda_semanas_minimas": ("semanas", 0, 52, "int"),
    "perdida_siega_todos": ("factor", 0, 3, "num"), "perdida_siega_sin_esfuerzo": ("factor", 0, 3, "num"),
    # The herd of the house (P693, P694).
    "dote_ganado": ("proporcion", 0.10, 0.20, "num"), "umbral_rehacer_rebano": ("proporcion", 0.5, 1, "num"),
    "dias_falta_rebano": ("dias", 0, 365, "int"),
    "umbral_excedente_rebano": ("proporcion", 1, 3, "num"),  # P704
    "margen_limite_rebano": ("proporcion", 0, 0.1, "num"),  # P754
    # E2b (economia.md §16.3): the forecast of the harvest.
    "prevision_percentil_bajo": ("percentil", 1, 49, "int"), "prevision_percentil_alto": ("percentil", 51, 99, "int"),
    "prevision_buena": ("proporcion", 1, 2, "num"), "prevision_ganado_bajo": ("proporcion", 0, 1, "num"),
    # E2c-2 (economia.md §16.4): help and debt between kin.
    "prestamo_semanas": ("semanas", 1, 52, "int"), "espera_pedir_dias": ("dias", 0, 365, "int"),
    "pedir_simiente_dias": ("dias", 0, 120, "int"),
    "deuda_conflicto_dias": ("dias", 1, 365, "int"),
    "deuda_max_semanas": ("semanas", 0, 104, "int"), "pedir_casas": ("casas", 0, 20, "int"),
    "si_grado1": ("proporcion", 0, 1, "num"),
    "perdon_si": ("proporcion", 0, 1, "num"),
    "prestigio_repartir": ("prestigio", 0, 20, "int"), "prestigio_repartir_corto": ("prestigio", 0, 20, "int"),
    "prestigio_repartir_tope": ("prestigio", 0, 50, "int"), "confianza_encargo_no_vuelve": ("confianza", 0, 20, "int"),
    "confianza_perdon_pedido": ("confianza", 0, 20, "int"), "coste_abrir_reserva": ("prestigio", 0, 50, "int"), "consejo_si": ("factor", 1, 3, "num"),
    "consejo_no": ("factor", 0, 1, "num"), "reciprocidad_dias": ("dias", 0, 3650, "int"),
    "espera_pedir_vida_dias": ("dias", 0, 365, "int"), "si_grado2": ("proporcion", 0, 1, "num"),
    "si_con_deuda_vencida": ("proporcion", 0, 1, "num"), "factor_generosa": ("proporcion", 0, 2, "num"),
    "factor_celosa": ("proporcion", 0, 2, "num"), "no_devuelve_celosa": ("proporcion", 0, 1, "num"),
    "plazo_dias": ("dias", 1, 3650, "int"), "perdon_anios": ("anios", 0, 20, "int"),
    "lazo_ayuda_anios": ("anios", 0, 20, "int"), "parentesco_lazo2": ("generaciones", 2, 8, "int"),
    # E3 (economia.md §17.8): the barter inside the castro.
    "trueque_dia_semana": ("dia", 0, 6, "int"), "anios_leche_valor": ("anios", 0, 10, "int"),
    "factor_simiente": ("factor", 1, 5, "num"), "necesidad_rojo": ("factor", 0, 10, "num"),
    "necesidad_ambar": ("factor", 0, 10, "num"), "necesidad_verde": ("factor", 0, 10, "num"),
    "necesidad_sobra": ("factor", 0, 10, "num"), "ganado_sobra": ("proporcion", 1, 5, "num"),
    "exigencia_base": ("factor", 0.5, 3, "num"), "exigencia_hambre": ("factor", 1, 3, "num"), "exigencia_generosa": ("factor", 0.5, 3, "num"),
    "exigencia_celosa": ("factor", 0.5, 3, "num"), "exigencia_grado2": ("factor", -1, 1, "num"),
    "exigencia_pleito": ("factor", -1, 1, "num"), "exigencia_vencida": ("factor", -1, 1, "num"),
    "exigencia_ruido": ("factor", 0, 0.5, "num"), "trueque_semanas": ("semanas", 1, 26, "int"),
    "trueque_minimo_dias": ("dias", 0, 60, "int"), "trueque_casas": ("casas", 0, 20, "int"),
    "trueque_por_semana": ("tratos", 0, 10, "int"), "trueque_suelo_ganado": ("proporcion", 0, 1, "num"),
    "palabra_paso": ("proporcion", 0, 0.2, "num"),
    "palabra_max": ("proporcion", 0, 0.5, "num"),
    "ofensa": ("proporcion", 0, 1, "num"), "confianza_ofensa": ("confianza", 0, 20, "int"),
    "paciencia_base": ("vueltas", 1, 10, "int"), "paciencia_min": ("vueltas", 1, 10, "int"),
    "paciencia_max": ("vueltas", 1, 10, "int"), "palabra_paciencia_nivel": ("nivel", 0, 10, "int"),
    "espera_trueque_vida_dias": ("dias", 0, 365, "int"),
    # E4a (economia.md §18-§19, ADR 0092): what the castro gives out.
    "aporte_tope": ("proporcion", 0, 1, "num"), "encabeza_parte": ("factor", 1, 2, "num"),
    "aporte_generosa": ("factor", 0.5, 2, "num"), "aporte_celosa": ("factor", 0.5, 2, "num"),
    "aporte_algo": ("proporcion", 0, 1, "num"), "aporte_mucho": ("proporcion", 0, 1, "num"),
    "aporte_salida_dias": ("dias", 1, 30, "int"), "aporte_escasez_dias": ("dias", 0, 120, "int"),
    "aporte_carga_kg": ("kg", 5, 100, "int"), "aporte_cabezas_portador": ("cabezas", 1, 20, "int"),
    "aporte_portadores_min": ("personas", 1, 10, "int"), "regalo_kcal_persona": ("kcal", 500, 5000, "int"),
    "regalo_dias_pequeno": ("dias", 0, 30, "int"), "regalo_dias_grande": ("dias", 0, 60, "int"),
    "regalo_recelo_pequeno": ("recelo", 0, 50, "int"), "regalo_recelo_bueno": ("recelo", 0, 50, "int"),
    "regalo_recelo_grande": ("recelo", 0, 50, "int"), "regalo_recelo_alto": ("recelo", 0, 100, "int"),
    "regalo_vuelta_min": ("proporcion", 0, 1, "num"), "regalo_vuelta_max": ("proporcion", 0, 1, "num"),
    "regalo_vuelta_hambre": ("hambre", 0, 100, "int"), "regalo_vuelta_dias": ("dias", 30, 730, "int"),
    "regalo_sin_vuelta_recelo": ("recelo", 0, 50, "int"), "banquete_dias": ("dias", 0, 10, "int"),
    "banquete_dias_castro": ("dias", 0, 10, "int"), "banquete_convidados_max": ("personas", 1, 100, "int"),
    "banquete_factor": ("factor", 1, 3, "num"), "banquete_parentesco": ("parentesco", 0, 20, "int"),
    "banquete_mes_desde": ("mes", 1, 12, "int"), "banquete_mes_hasta": ("mes", 1, 12, "int"),
    "prestigio_regalo_parte_1": ("proporcion", 0, 1, "num"), "prestigio_regalo_parte_2": ("proporcion", 0, 1, "num"),
    "prestigio_regalo_parte_3": ("proporcion", 0, 1, "num"), "prestigio_regalo_1": ("prestigio", 0, 20, "int"),
    "prestigio_regalo_2": ("prestigio", 0, 20, "int"), "prestigio_regalo_3": ("prestigio", 0, 20, "int"),
    "prestigio_regalo_tope": ("prestigio", 0, 50, "int"), "prestigio_regalo_acaparar": ("prestigio", 0, 20, "int"),
}
CLIMATE_PARAMETERS = {
    # Twin of kClimateParameters in sim/src/food.cpp.
    "p_normal_a_lluvioso": ("probabilidad", 0, 1, "num"), "p_lluvioso_sigue": ("probabilidad", 0, 1, "num"),
    "p_humedo_lluvioso": ("probabilidad", 0, 1, "num"), "p_humedo_normal": ("probabilidad", 0, 1, "num"),
    "p_helada_tardia": ("probabilidad", 0, 1, "num"), "p_ola_frio": ("probabilidad", 0, 1, "num"),
    "p_seco_normal": ("probabilidad", 0, 1, "num"), "p_seco_lluvioso": ("probabilidad", 0, 1, "num"),
    "p_tormenta": ("probabilidad", 0, 1, "num"), "parte_parcelas_tormenta": ("probabilidad", 0, 1, "num"),
    "ruido_cultivo": ("desviacion", 0, 0.5, "num"), "fecha_inicio_anio": ("fecha", 0, 0, "fecha"),
    "umbral_escasez": ("proporcion", 0, 1, "num"), "umbral_anio_malo": ("proporcion", 0, 1, "num"),
    # The weather of each day (weather.hpp; contract §23).
    "persistencia_lluvia": ("probabilidad", 0, 0.95, "num"), "lluvia_anio_lluvioso": ("factor", 0, 3, "num"),
    "lluvia_suceso_humedo": ("factor", 0, 3, "num"), "lluvia_verano_seco": ("factor", 0, 1, "num"),
    "lluvia_maxima": ("probabilidad", 0, 0.95, "num"), "orballo_frio": ("proporcion", 0, 1, "num"),
    "temporal_frio": ("proporcion", 0, 1, "num"), "orballo_calido": ("proporcion", 0, 1, "num"),
    "temporal_calido": ("proporcion", 0, 1, "num"), "tramo_orballo": ("probabilidad", 0, 1, "num"),
    "tramo_lluvia": ("probabilidad", 0, 1, "num"), "tramo_temporal": ("probabilidad", 0, 1, "num"),
}
FOOD_SPECIES = ["vacuno", "ovino", "caprino", "porcino"]
FOOD_SPECIES_FIELDS = {"partos_por_cabeza": 20, "leche_litros_por_parto": 5000, "kcal_por_litro": 3000,
                       "sacrificio_anual": 1, "kg_carne_por_cabeza": 1000, "kcal_por_kg_carne": 9000,
                       "crecimiento_maximo": 1}
CLIMATE_EVENTS = ["otono_lluvioso", "ola_de_frio", "helada_tardia", "primavera_lluviosa", "siega_lluviosa",
                  "verano_seco", "fin_verano_lluvioso", "tormenta"]
CLIMATE_CROPS = ["espelta", "cebada", "mijo", "panizo", "haba"]
MONTH_DAYS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]


def valid_date(value) -> bool:
    if not isinstance(value, str) or len(value) != 5 or value[2] != "-" or not (value[:2] + value[3:]).isdigit():
        return False
    month, day = int(value[:2]), int(value[3:])
    return 1 <= month <= 12 and 1 <= day <= MONTH_DAYS[month - 1]


def check_named_parameters(rel, where, rec, table, seen, errors) -> None:
    rid = rec.get("id")
    if rid not in table:
        errors.append(f"{where}: parámetro desconocido")
        return
    if rid in seen:
        errors.append(f"{where}: parámetro repetido")
    unit, lo, hi, kind = table[rid]
    if rec.get("unidad") != unit:
        errors.append(f"{where}: 'unidad' debe ser '{unit}'")
    value = rec.get("valor")
    if kind == "fecha":
        if not valid_date(value):
            errors.append(f"{where}: 'valor' debe ser una fecha \"MM-DD\"")
            return
    elif not is_number(value) or not lo <= value <= hi or (kind == "int" and not is_int(value)):
        errors.append(f"{where}: 'valor' debe ser {'un entero' if kind == 'int' else 'un número'} entre {lo} y {hi}")
        return
    seen[rid] = value


def check_food(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::food_from_json (sim/src/food.cpp), file comida.json."""
    seen: dict = {}
    species: set[str] = set()
    last_band = None
    last_weight = None
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, FOOD_PARAMETERS, seen, errors)
        elif kind == "unidad_consumo":
            start = rec.get("desde")
            if not is_int(start) or not 0 <= start <= 120:
                errors.append(f"{where}: 'desde' debe ser una edad de 0 a 120")
                continue
            if (last_band is None and start != 0) or (last_band is not None and start <= last_band):
                errors.append(f"{where}: las unidades de consumo empiezan en 0 y van subiendo")
            last_band = start
            for key in ("mujer", "hombre"):
                if not is_number(rec.get(key)) or not 0.1 <= rec[key] <= 2:
                    errors.append(f"{where}: '{key}' debe ser un número entre 0,1 y 2")
        elif kind == "peso_hambre":
            start = rec.get("desde")
            if not is_int(start) or not 0 <= start <= 120:
                errors.append(f"{where}: 'desde' debe ser una edad de 0 a 120")
                continue
            if (last_weight is None and start != 0) or (last_weight is not None and start <= last_weight):
                errors.append(f"{where}: los pesos del hambre empiezan en 0 y van subiendo")
            last_weight = start
            if not is_number(rec.get("peso")) or not 0 <= rec["peso"] <= 5:
                errors.append(f"{where}: 'peso' debe ser un número entre 0 y 5")
        elif kind == "especie":
            if rec.get("id") not in FOOD_SPECIES:
                errors.append(f"{where}: las especies son {FOOD_SPECIES}")
                continue
            if rec["id"] in species:
                errors.append(f"{where}: especie repetida")
            species.add(rec["id"])
            for key, hi in FOOD_SPECIES_FIELDS.items():
                if not is_number(rec.get(key)) or not 0 <= rec[key] <= hi:
                    errors.append(f"{where}: '{key}' debe ser un número entre 0 y {hi}")
        else:
            errors.append(f"{where}: 'tipo' debe ser parametro, unidad_consumo, peso_hambre o especie")
    for missing in sorted(set(FOOD_PARAMETERS) - set(seen)):
        errors.append(f"{rel}: falta el parámetro '{missing}'")
    for missing in [s for s in FOOD_SPECIES if s not in species]:
        errors.append(f"{rel}: falta la especie '{missing}'")
    if last_band is None:
        errors.append(f"{rel}: faltan las unidades de consumo")
    if last_weight is None:
        errors.append(f"{rel}: faltan los pesos del hambre por edad")
    p = seen
    for low, high in (("bellota_inicial_minima", "bellota_inicial_maxima"),
                      ("ganado_inicial_minimo", "ganado_inicial_maximo"),
                      ("hambre_baja_dias", "hambre_media_dias"), ("hambre_media_dias", "hambre_larga_dias"),
                      ("racion_propia_minima", "racion_propia"), ("fecha_leche_desde", "fecha_leche_hasta"),
                      ("fecha_escasez_desde", "fecha_escasez_hasta"),
                      # E3 (P1123): the need never rises with what a house has (E-M5).
                      ("necesidad_sobra", "necesidad_verde"), ("necesidad_verde", "necesidad_ambar"),
                      ("necesidad_ambar", "necesidad_rojo"),
                      # E4a (ADR 0092): the ranges of the gifts and the feast.
                      ("aporte_algo", "aporte_mucho"), ("regalo_dias_pequeno", "regalo_dias_grande"),
                      ("regalo_recelo_pequeno", "regalo_recelo_bueno"), ("regalo_recelo_bueno", "regalo_recelo_grande"),
                      ("regalo_vuelta_min", "regalo_vuelta_max"), ("banquete_mes_desde", "banquete_mes_hasta"),
                      ("prestigio_regalo_parte_1", "prestigio_regalo_parte_2"),
                      ("prestigio_regalo_parte_2", "prestigio_regalo_parte_3")):
        if low in p and high in p and p[low] > p[high]:
            errors.append(f"{rel}: '{low}' no puede ser mayor que '{high}'")


def check_climate(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::food_from_json (sim/src/food.cpp), file clima.json."""
    seen: dict = {}
    events: set[str] = set()
    crops: set[str] = set()
    day_months: set[int] = set()
    looks = False
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, CLIMATE_PARAMETERS, seen, errors)
        elif kind == "suceso":
            rid = rec.get("id")
            if rid not in CLIMATE_EVENTS or rec.get("codigo") != CLIMATE_EVENTS.index(rid):
                errors.append(f"{where}: los sucesos son {CLIMATE_EVENTS} con códigos 0 a 7")
                continue
            events.add(rid)
            if rec.get("letra") != "ABCDEFGT"[rec["codigo"]]:
                errors.append(f"{where}: 'letra' debe ser {'ABCDEFGT'[rec['codigo']]}")
            if not valid_date(rec.get("fecha")):
                errors.append(f"{where}: 'fecha' debe ser \"MM-DD\"")
            if not isinstance(rec.get("humedo"), bool):
                errors.append(f"{where}: 'humedo' debe ser true o false")
            months = rec.get("meses_lluvia")
            if months is not None and (not isinstance(months, list) or not months or
                                       any(not is_int(m) or not 1 <= m <= 12 for m in months)):
                errors.append(f"{where}: 'meses_lluvia' debe ser una lista de meses 1-12")
        elif kind == "dia_mes":
            month = rec.get("mes")
            if not is_int(month) or not 1 <= month <= 12:
                errors.append(f"{where}: 'mes' debe ser 1-12")
                continue
            if month in day_months:
                errors.append(f"{where}: mes repetido")
            day_months.add(month)
            for field in ("dias_lluvia", "dias_helada", "dias_calor"):
                if not is_number(rec.get(field)) or not 0 <= rec[field] <= 31:
                    errors.append(f"{where}: '{field}' debe estar entre 0 y 31")
            if not is_number(rec.get("viento")) or not 0 <= rec["viento"] <= 1:
                errors.append(f"{where}: 'viento' debe estar entre 0 y 1 (monte M1b, ADR 0075)")
        elif kind == "miradas":
            # P1194 (ADR 0079): the looks at the field, mirrored by parse_climate.
            if rec.get("id") != "prevision_miradas" or looks:
                errors.append(f"{where}: un solo registro 'miradas', prevision_miradas")
                continue
            looks = True
            days, weights = rec.get("dias"), rec.get("peso")
            if not (isinstance(days, list) and len(days) == 3 and all(is_int(x) and 1 <= x <= 300 for x in days)
                    and days[0] > days[1] > days[2]):
                errors.append(f"{where}: 'dias' debe ser una lista de tres días 1-300, de más a menos")
            if not (isinstance(weights, list) and len(weights) == 3 and all(is_number(x) and 0 <= x <= 1 for x in weights)
                    and sum(weights) <= 1):
                errors.append(f"{where}: 'peso' debe ser una lista de tres partes 0-1 que no pasen de 1")
        elif kind == "respuesta":
            crop = rec.get("cultivo")
            if crop not in CLIMATE_CROPS:
                errors.append(f"{where}: 'cultivo' debe ser uno de {CLIMATE_CROPS}")
                continue
            if crop in crops:
                errors.append(f"{where}: cultivo repetido")
            crops.add(crop)
            mult = rec.get("multiplicadores")
            if not isinstance(mult, dict) or any(not is_number(mult.get(k)) or not 0 <= mult[k] <= 1 for k in "ABCDEFGT"):
                errors.append(f"{where}: 'multiplicadores' necesita las letras A-G y T, entre 0 y 1")
        else:
            errors.append(f"{where}: 'tipo' debe ser parametro, suceso, dia_mes, miradas o respuesta")
    for missing in sorted(set(range(1, 13)) - day_months):
        errors.append(f"{rel}: falta el dia_mes del mes {missing}")
    if not looks:
        errors.append(f"{rel}: falta el registro 'prevision_miradas' (P1194)")
    for a, b in (("orballo_frio", "temporal_frio"), ("orballo_calido", "temporal_calido")):
        if a in seen and b in seen and seen[a] + seen[b] > 1:
            errors.append(f"{rel}: '{a}' + '{b}' no puede pasar de 1")
    for missing in sorted(set(CLIMATE_PARAMETERS) - set(seen)):
        errors.append(f"{rel}: falta el parámetro '{missing}'")
    for missing in [e for e in CLIMATE_EVENTS if e not in events]:
        errors.append(f"{rel}: falta el suceso '{missing}'")
    for missing in [c for c in CLIMATE_CROPS if c not in crops]:
        errors.append(f"{rel}: falta la respuesta de '{missing}'")
    if "umbral_anio_malo" in seen and "umbral_escasez" in seen and seen["umbral_anio_malo"] > seen["umbral_escasez"]:
        errors.append(f"{rel}: 'umbral_anio_malo' no puede ser mayor que 'umbral_escasez'")


# Fixed skill codes (galsim::skill_code in sim/include/galsim/skills.hpp): only appended.
SKILL_IDS = ["campo", "ganado", "molienda_cocina", "recoleccion", "hilar_tejer", "cesteria_cuerda", "piel",
             "alfareria", "madera", "construccion", "metal", "caza", "pesca", "curar", "palabra"]
SKILL_APTITUDES = {"manos", "fuerza_oficio", "monte", "gente"}
SKILL_TYPES = {"curva", "efectos_nivel", "habilidad", "practica"}
SKILL_EFFECTS = ("rendimiento", "desperdicio", "duracion", "riesgo", "combinar", "margen_destreza")


def check_skills(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::skills_from_json (sim/src/skills.cpp)."""
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"}
    places = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "lugar"}

    def num(where, obj, key, lo, hi, integer=False):
        value = obj.get(key) if isinstance(obj, dict) else None
        if not is_number(value) or not lo <= value <= hi or (integer and not is_int(value)):
            errors.append(f"{where}: '{key}' debe ser {'un entero' if integer else 'un número'} entre {lo} y {hi}")
            return None
        return value

    def sub(where, rec, key):
        value = rec.get(key)
        if not isinstance(value, dict):
            errors.append(f"{where}: falta el objeto '{key}'")
            return {}
        return value

    counts = {t: 0 for t in SKILL_TYPES}
    skills: dict[str, set] = {}
    code = 0
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = text_id(rec.get("tipo"))
        if kind not in SKILL_TYPES:
            errors.append(f"{where}: 'tipo' debe ser uno de {sorted(SKILL_TYPES)}")
            continue
        counts[kind] += 1
        if kind == "curva":
            num(where, rec, "razon_coste", 1.01, 3)
            slots = rec.get("horas_franja")
            if not isinstance(slots, list) or len(slots) != 3 or not all(is_number(h) and 0 < h <= 24 for h in slots):
                errors.append(f"{where}: 'horas_franja' debe tener 3 números entre 0 y 24")
            num(where, rec, "parte_secundaria", 0, 1)
            bands = rec.get("edad_aprendizaje")
            if (not isinstance(bands, list) or not bands or not all(isinstance(b, dict) for b in bands)
                    or bands[0].get("desde") != 0):
                errors.append(f"{where}: 'edad_aprendizaje' debe empezar en 'desde' 0")
            else:
                last = -1
                for b in bands:
                    start = num(where, b, "desde", 0, 120, True)
                    num(where, b, "factor", 0.01, 5)
                    if start is not None and start <= last:
                        errors.append(f"{where}: 'edad_aprendizaje' debe ir en edades crecientes")
                    last = start if start is not None else last
            routine = sub(where, rec, "rutina")
            num(where, routine, "hasta_dificultad_mas", 0, 10, True)
            nxt = num(where, routine, "siguiente", 0, 1)
            rest = num(where, routine, "resto", 0, 1)
            if nxt is not None and rest is not None and rest > nxt:
                errors.append(f"{where}: en 'rutina', 'resto' no puede pasar de 'siguiente'")
            forget = sub(where, rec, "olvido")
            num(where, forget, "gracia_dias", 0, 36500, True)
            num(where, forget, "dias_por_nivel", 1, 36500, True)
            num(where, forget, "max_niveles", 0, 10, True)
            num(where, forget, "recuperar", 1, 5)
            master = sub(where, rec, "maestro")
            num(where, master, "familia", 1, 5)
            num(where, master, "comunidad", 1, 5)
            num(where, master, "nivel_min", 1, 10, True)
            num(where, master, "diferencia_min", 1, 10, True)
            num(where, master, "aprendices_max", 1, 10, True)
            num(where, master, "coste_rendimiento", 0, 1)
            talent = sub(where, rec, "talento")
            lo = num(where, talent, "minimo", 0.1, 1)
            hi = num(where, talent, "maximo", 1, 3)
            num(where, talent, "herencia", 0, 1)
            constancy = sub(where, rec, "constancia")
            num(where, constancy, "minimo", 0.1, 1)
            num(where, constancy, "maximo", 1, 3)
            weights = sub(where, rec, "agenda")
            num(where, weights, "base", 0.01, 5)
            num(where, weights, "por_nivel", 0, 1)
            start = sub(where, rec, "inicio")
            dlo = num(where, start, "dedicacion_minima", 0, 5)
            dhi = num(where, start, "dedicacion_maxima", 0, 5)
            if dlo is not None and dhi is not None and dlo > dhi:
                errors.append(f"{where}: 'dedicacion_minima' no puede pasar de 'dedicacion_maxima'")
            num(where, start, "maestro", 1, 5)
            num(where, start, "edad_maestro", 0, 120, True)
            num(where, start, "curar_minimo", 0, 10, True)
        elif kind == "efectos_nivel":
            for key in SKILL_EFFECTS:
                values = rec.get(key)
                if not isinstance(values, list) or len(values) != 11 or not all(is_number(v) and v >= 0 for v in values):
                    errors.append(f"{where}: '{key}' debe tener 11 números (niveles 0 a 10), no negativos")
                    continue
                down = key in ("desperdicio", "riesgo")
                if any((b > a) if down else (b < a) for a, b in zip(values, values[1:])):
                    errors.append(f"{where}: '{key}' debe ser {'decreciente' if down else 'creciente'} con el nivel")
                if key in ("desperdicio", "combinar", "margen_destreza") and max(values) > 1:
                    errors.append(f"{where}: '{key}' es una proporción (0 a 1)")
                if key == "rendimiento" and values[7] != 1:
                    errors.append(f"{where}: el rendimiento del nivel 7 es la referencia (1)")
            quality = sub(where, rec, "calidad_pesos")
            parts = [num(where, quality, k, 0, 1) for k in ("nivel", "materia", "herramienta", "tiempo")]
            if all(p is not None for p in parts) and abs(sum(parts) - 1) > 1e-9:
                errors.append(f"{where}: 'calidad_pesos' debe sumar 1")
            num(where, rec, "tope_ventajas", 0, 1)
        elif kind == "habilidad":
            rid = rec.get("id")
            if rec.get("codigo") != code:
                errors.append(f"{where}: 'codigo' debe ser {code} (seguidos en el orden del archivo)")
            if code < len(SKILL_IDS) and rid != SKILL_IDS[code]:
                errors.append(f"{where}: el código {code} es fijo de '{SKILL_IDS[code]}'")
            code += 1
            check_text(where, rec, "nombre", errors)
            if rec.get("aptitud") not in SKILL_APTITUDES:
                errors.append(f"{where}: 'aptitud' debe ser una de {sorted(SKILL_APTITUDES)}")
            num(where, rec, "horas_nivel_1", 1, 10000, True)
            num(where, rec, "edad_inicio", 0, 30, True)
            num(where, rec, "peso_maestria", 0, 1)
            if "olvida" in rec and not isinstance(rec["olvida"], bool):
                errors.append(f"{where}: 'olvida' debe ser true o false")
            tasks = rec.get("tareas")
            names: set = set()
            if not isinstance(tasks, list) or not tasks:
                errors.append(f"{where}: 'tareas' debe ser una lista no vacía")
            else:
                for t in tasks:
                    tid = text_id(t.get("id")) if isinstance(t, dict) else None
                    if not tid or tid in names:
                        errors.append(f"{where}: cada tarea necesita un 'id' propio")
                        continue
                    names.add(tid)
                    num(f"{where} tarea {tid}", t, "dificultad", 1, 10, True)
            if isinstance(rid, str):
                skills[rid] = names
            start = sub(where, rec, "inicio")
            hours = sub(where, start, "horas_anio")
            for group in AGENDA_GROUPS:
                num(f"{where} inicio", hours, group, 0, 5000)
            if "especialistas" in start:
                spec = sub(where, start, "especialistas")
                share = sub(where, spec, "proporcion")
                for group in ("mujer", "hombre"):
                    num(f"{where} especialistas", share, group, 0, 1)
                num(f"{where} especialistas", spec, "horas_anio", 1, 5000)
    for kind in ("curva", "efectos_nivel"):
        if counts[kind] != 1:
            errors.append(f"{rel}: hace falta exactamente un registro '{kind}'")
    if code < len(SKILL_IDS):
        errors.append(f"{rel}: faltan habilidades de código fijo: {SKILL_IDS[code:]}")
    seen_practice: set = set()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict) or rec.get("tipo") != "practica":
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        activity = text_id(rec.get("actividad"))
        if activity not in activities:
            errors.append(f"{where}: 'actividad' desconocida en actividades.json")
        place = rec.get("lugar")
        if place is not None and text_id(place) not in places:
            errors.append(f"{where}: 'lugar' desconocido en actividades.json")
        slots = rec.get("franjas")
        if slots is not None and (not isinstance(slots, list) or not slots
                                  or any(s not in AGENDA_SLOTS for s in slots) or len(set(slots)) != len(slots)):
            errors.append(f"{where}: 'franjas' debe ser una lista de {AGENDA_SLOTS} sin repetir")
        skill = text_id(rec.get("habilidad"))
        if skill not in skills:
            errors.append(f"{where}: 'habilidad' desconocida")
            continue
        key = (activity, place, tuple(slots) if isinstance(slots, list) else None, skill)
        if key in seen_practice:
            errors.append(f"{where}: práctica repetida (misma actividad, lugar, franjas y habilidad)")
        seen_practice.add(key)
        num(where, rec, "parte", 0.01, 1)
        mix = rec.get("tareas")
        if not isinstance(mix, dict) or not mix:
            errors.append(f"{where}: 'tareas' debe ser un objeto tarea: parte")
            continue
        total = 0
        for tid, share in mix.items():
            if tid not in skills[skill]:
                errors.append(f"{where}: la tarea '{tid}' no es de '{skill}'")
            if not is_number(share) or not 0 < share <= 1:
                errors.append(f"{where}: la parte de '{tid}' debe estar entre 0 y 1")
            else:
                total += share
        if abs(total - 1) > 1e-9:
            errors.append(f"{where}: las partes de 'tareas' deben sumar 1")


# Twin of kBuildParameters in sim/src/construction.cpp: id -> (unit, lo, hi, kind).
CONSTRUCTION_PARAMETERS = {
    "horas_jornada": ("horas", 1, 16, "int"), "nivel_referencia": ("nivel", 0, 10, "int"),
    "cubierta_gotea": ("proporcion", 0, 1, "num"), "cubierta_sin_techo": ("proporcion", 0, 1, "num"),
    "cubierta_reparar": ("proporcion", 0, 1, "num"), "cubierta_reparar_urgente": ("proporcion", 0, 1, "num"),
    "cubierta_aceptar_reparacion": ("proporcion", 0, 1, "num"), "postes_torcidos": ("proporcion", 0, 1, "num"),
    "temporal_dano_minimo": ("proporcion", 0, 1, "num"), "temporal_dano_maximo": ("proporcion", 0, 1, "num"),
    "temporal_dano_buena": ("factor", 0, 1, "num"), "castro_viejo_semanas": ("semanas", 0, 52, "int"),
    "apretura_tolerada": ("factor", 1, 4, "num"), "prisa_baja_calidad": ("grados", 0, 4, "int"),
    "ayuda_parentesco_max": ("generaciones", 1, 8, "int"), "siembra_coste_norma": ("factor", 0, 1, "num"),
    "ventana_siembra_dias": ("dias", 1, 120, "int"), "inicial_minimo": ("proporcion", 0, 1, "num"),
    "inicial_maximo": ("proporcion", 0, 1, "num"), "calidad_corriente": ("nivel", 0, 10, "int"),
    "calidad_grado": ("niveles", 1, 5, "int"), "calidad_corriente_desde": ("nivel", 0, 10, "int"),
    "calidad_buena_desde": ("nivel", 0, 10, "int"), "calidad_fina_desde": ("nivel", 0, 10, "int"),
    "calidad_recordada_desde": ("nivel", 0, 10, "int"), "separacion_obras_dm": ("dm", 0, 1000, "int"),
    "croa_semieje_x_dm": ("dm", 10, 100000, "int"), "croa_semieje_y_dm": ("dm", 10, 100000, "int"),
    "obra_parada_dias": ("dias", 1, 120, "int"),
    # The site of a hut (construccion.md §5.8, P1484-P1488).
    "sitio_llano_pct": ("porcentaje", 0, 100, "num"), "sitio_cuesta_pct": ("porcentaje", 0, 100, "num"),
    "sitio_agua_cerca_min": ("minutos", 0, 60, "num"), "sitio_agua_lejos_min": ("minutos", 0, 60, "num"),
    "sitio_piedra_cerca_min": ("minutos", 0, 60, "num"), "sitio_piedra_lejos_min": ("minutos", 0, 60, "num"),
    "sitio_muchas_bocas": ("personas", 1, 100, "int"), "sitio_pocas_bocas": ("personas", 0, 100, "int"), "sitio_bueno_nota": ("nota", -10, 10, "int"),
    "sitio_malo_nota": ("nota", -10, 10, "int"), "sitio_allanar_jornadas": ("jornadas", 0, 20, "num"),
    "sitio_acarreo_jornadas": ("jornadas", 0, 100, "num"), "sitio_lena_abrigo_pct": ("porcentaje", 0, 40, "int"),
    "sitio_agua_turno_pct": ("porcentaje", 0, 20, "num"), "sitio_elegir_dias": ("dias", 1, 30, "int"),
    "sitio_mover_vuelve_pct": ("porcentaje", 0, 100, "int"),
}
# "abrigo_por" of a solar's "sitio" (paleoambiente.md §1.3): in favour and against.
SITE_SHELTER_FOR = {"sol", "muralla", "lluvia"}
SITE_SHELTER_AGAINST = {"borde", "sombra"}
CONSTRUCTION_TYPES = {"obra", "tarea", "material", "fuente", "herramienta", "solar", "meses", "norma", "parametro"}
CONSTRUCTION_CLASSES = {"casa", "abrigo", "reparacion", "comun"}
CONSTRUCTION_SCALES = {"fija", "perimetro", "superficie"}
CONSTRUCTION_EFFORTS = {"ninguno", "fuerza", "destreza"}
CONSTRUCTION_MONTHS = ("temporada_obra", "invierno")
CONSTRUCTION_COVER = "@cubierta"


def check_construction(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::construction_from_json (sim/src/construction.cpp), file construccion.json.
    Months are 1-12 here (as in actividades.json and calendario.json); the core keeps 0 = January (ADR 0043)."""
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"}
    places = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "lugar"}
    skills_doc = load(DATA / "habilidades.json", [])
    skill_tasks: dict[str, set] = {}
    for r in skills_doc.get("registros", []) if isinstance(skills_doc, dict) else []:
        if isinstance(r, dict) and r.get("tipo") == "habilidad":
            skill_tasks[r.get("id")] = {t.get("id") for t in r.get("tareas", []) if isinstance(t, dict)}
    epochs = epoch_ids()
    by_type: dict[str, list] = {t: [] for t in CONSTRUCTION_TYPES}
    for i, rec in enumerate(records):
        where = f"{rel}[{i}] ({rec.get('id') if isinstance(rec, dict) else '?'})"
        if not isinstance(rec, dict) or rec.get("tipo") not in CONSTRUCTION_TYPES:
            errors.append(f"{where}: 'tipo' debe ser uno de {sorted(CONSTRUCTION_TYPES)}")
            continue
        by_type[rec["tipo"]].append((where, rec))

    def num(where, obj, key, lo, hi, integer=False):
        value = obj.get(key) if isinstance(obj, dict) else None
        if not is_number(value) or not lo <= value <= hi or (integer and not is_int(value)):
            errors.append(f"{where}: '{key}' debe ser {'un entero' if integer else 'un número'} entre {lo} y {hi}")
            return None
        return value

    def months(where, rec):
        m = rec.get("meses")
        if not isinstance(m, list) or not m or any(not is_int(x) or not 1 <= x <= 12 for x in m) or len(set(m)) != len(m):
            errors.append(f"{where}: 'meses' debe ser una lista de meses 1-12 sin repetir")

    ids: dict[str, set] = {}
    for kind in ("obra", "tarea", "material", "fuente", "herramienta"):
        ids[kind] = set()
        for code, (where, rec) in enumerate(by_type[kind], start=1):
            if rec.get("codigo") != code:
                errors.append(f"{where}: los códigos de {kind} van seguidos desde 1, en el orden del archivo")
            check_text(where, rec, "nombre", errors)
            ids[kind].add(rec.get("id"))

    for where, rec in by_type["herramienta"]:
        if rec.get("habilidad") not in skill_tasks:
            errors.append(f"{where}: 'habilidad' desconocida")
    for where, rec in by_type["fuente"]:
        if rec.get("lugar") not in places:
            errors.append(f"{where}: 'lugar' desconocido en actividades.json")
        dist = rec.get("distancia_m")
        if not isinstance(dist, dict) or not dist:
            errors.append(f"{where}: 'distancia_m' debe ser un objeto castro -> metros")
        else:
            for castro in dist:
                num(where, dist, castro, 0, 100000, True)
    for where, rec in by_type["material"]:
        if rec.get("fuente") not in ids["fuente"]:
            errors.append(f"{where}: 'fuente' desconocida")
        check_text(where, rec, "unidad", errors)
        num(where, rec, "carga_kg", 1, 200)
        num(where, rec, "duracion", 0.1, 2)
        if "del_monton" in rec and not isinstance(rec["del_monton"], bool):
            errors.append(f"{where}: 'del_monton' debe ser true o false (P511)")
        months(where, rec)
    tasks = {}
    for where, rec in by_type["tarea"]:
        tasks[rec.get("id")] = rec
        num(where, rec, "jornadas", 0.01, 500)
        if rec.get("escala") not in CONSTRUCTION_SCALES:
            errors.append(f"{where}: 'escala' debe ser una de {sorted(CONSTRUCTION_SCALES)}")
        req = rec.get("requiere")
        if not isinstance(req, list) or any(r not in ids["tarea"] or r == rec.get("id") for r in req):
            errors.append(f"{where}: 'requiere' debe ser una lista de otras tareas")
        if rec.get("habilidad") not in skill_tasks:
            errors.append(f"{where}: 'habilidad' desconocida")
        elif rec.get("tarea_habilidad") not in skill_tasks[rec["habilidad"]]:
            errors.append(f"{where}: 'tarea_habilidad' no es una tarea de {rec['habilidad']} en habilidades.json")
        if rec.get("esfuerzo") not in CONSTRUCTION_EFFORTS:
            errors.append(f"{where}: 'esfuerzo' debe ser uno de {sorted(CONSTRUCTION_EFFORTS)}")
        num(where, rec, "edad_min", 0, 120, True)
        num(where, rec, "max_personas", 1, 50, True)
        if rec.get("lugar") not in places and rec.get("lugar") != CONSTRUCTION_COVER:
            errors.append(f"{where}: 'lugar' desconocido en actividades.json (o '@cubierta')")
        tools = rec.get("herramientas")
        if not isinstance(tools, list) or any(t not in ids["herramienta"] for t in tools):
            errors.append(f"{where}: 'herramientas' debe ser una lista de herramientas conocidas")
        mats = rec.get("materiales")
        if not isinstance(mats, list):
            errors.append(f"{where}: 'materiales' debe ser una lista")
        else:
            for m in mats:
                if not isinstance(m, dict) or (m.get("material") not in ids["material"] and m.get("material") != CONSTRUCTION_COVER):
                    errors.append(f"{where}: material desconocido en 'materiales'")
                else:
                    num(where, m, "cantidad", 0.01, 100000)
        num(where, rec, "parte_acarreo", 0, 1)
    for where, rec in by_type["obra"]:
        cls = rec.get("clase")
        if cls not in CONSTRUCTION_CLASSES:
            errors.append(f"{where}: 'clase' debe ser una de {sorted(CONSTRUCTION_CLASSES)}")
        check_id_list(where, rec, "epocas", epochs, "época", errors)
        work_tasks = rec.get("tareas")
        if not isinstance(work_tasks, list) or not work_tasks or len(work_tasks) > 16 or len(set(work_tasks)) != len(work_tasks) \
                or any(t not in tasks for t in work_tasks):
            errors.append(f"{where}: 'tareas' debe ser una lista de 1 a 16 tareas conocidas sin repetir")
            continue
        for pos, t in enumerate(work_tasks):
            for r in tasks[t].get("requiere", []):
                if r in work_tasks and work_tasks.index(r) > pos:
                    errors.append(f"{where}: la tarea {t!r} va antes que su requisito {r!r}")
        covers = rec.get("cubiertas")
        if not isinstance(covers, list) or any(c not in ids["material"] for c in covers):
            errors.append(f"{where}: 'cubiertas' debe ser una lista de materiales")
            covers = []
        if covers and rec.get("cubierta_defecto") not in covers:
            errors.append(f"{where}: 'cubierta_defecto' debe ser una de 'cubiertas'")
        uses_cover = any(tasks[t].get("lugar") == CONSTRUCTION_COVER or any(
            isinstance(m, dict) and m.get("material") == CONSTRUCTION_COVER for m in tasks[t].get("materiales", []))
            for t in work_tasks)
        if uses_cover and not covers and cls != "reparacion":
            errors.append(f"{where}: una tarea usa '@cubierta' y la obra no tiene 'cubiertas'")
        for key in ("techo_tras", "habitable_tras"):
            listed = rec.get(key)
            if not isinstance(listed, list) or any(t not in work_tasks for t in listed):
                errors.append(f"{where}: '{key}' debe ser una lista de tareas de la obra")
        for key in ("sitio_allanar", "sitio_acarreo"):  # P1484: the tasks that take a solar's extra workdays
            if key in rec and (cls != "casa" or rec[key] not in work_tasks):
                errors.append(f"{where}: '{key}' debe ser una tarea de una obra de clase casa")
        keep = rec.get("sitio_mover_guarda")  # P1604: what a moved hut keeps of the wood and the clay
        if keep is not None and (cls != "casa" or not isinstance(keep, list) or any(t not in work_tasks for t in keep)):
            errors.append(f"{where}: 'sitio_mover_guarda' debe ser una lista de tareas de una obra de clase casa")
        if cls in ("casa", "abrigo"):
            if not rec.get("habitable_tras"):
                errors.append(f"{where}: una casa o un abrigo necesita 'habitable_tras'")
            med = rec.get("medidas", {}).get("diametro_interior_m") if isinstance(rec.get("medidas"), dict) else None
            lo = num(where, med or {}, "minimo", 1, 20)
            hi = num(where, med or {}, "maximo", 1, 20)
            dflt = num(where, med or {}, "defecto", 1, 20)
            if None not in (lo, hi, dflt) and not lo <= dflt <= hi:
                errors.append(f"{where}: 'medidas' necesita minimo <= defecto <= maximo")
            num(where, rec, "capacidad_m2_persona", 0.5, 20)
        if cls == "casa":
            comp = rec.get("componentes")
            for key in ("cubierta", "postes"):
                c = comp.get(key) if isinstance(comp, dict) else None
                if not isinstance(c, dict):
                    errors.append(f"{where}: falta el componente {key!r}")
                    continue
                y = num(where, c, "anios", 1, 200)
                lo = num(where, c, "minimo", 1, 200)
                hi = num(where, c, "maximo", 1, 200)
                if None not in (y, lo, hi) and not lo <= y <= hi:
                    errors.append(f"{where}: el componente {key!r} necesita minimo <= anios <= maximo")
                if not isinstance(c.get("tareas"), list) or not c["tareas"] or any(t not in work_tasks for t in c["tareas"]):
                    errors.append(f"{where}: las 'tareas' del componente {key!r} deben ser de la obra")
        if cls == "abrigo":
            life = rec.get("vida_dias")
            lo = num(where, life or {}, "minimo", 1, 3650, True)
            hi = num(where, life or {}, "maximo", 1, 3650, True)
            if None not in (lo, hi) and lo > hi:
                errors.append(f"{where}: 'vida_dias' necesita minimo <= maximo")
    for kind in ("casa", "abrigo", "reparacion"):
        if not any(rec.get("clase") == kind for _, rec in by_type["obra"]):
            errors.append(f"{rel}: falta una obra de clase {kind!r}")
    for where, rec in by_type["solar"]:
        check_text(where, rec, "castro", errors)
        num(where, rec, "x_dm", -100000, 100000, True)
        num(where, rec, "y_dm", -100000, 100000, True)
        num(where, rec, "diametro_max_dm", 1, 1000, True)
        if "desde_anio" in rec:  # P1603: the year of the castro from which it is offered
            num(where, rec, "desde_anio", 1, 100, True)
        site = rec.get("sitio")  # P1488: baked by tools/render/lugares_terreno.py --hornear-sitios
        if not isinstance(site, dict):
            errors.append(f"{where}: falta el objeto 'sitio' (pendiente, abrigo, agua y piedra; P1488)")
            continue
        num(where, site, "pendiente_pct", 0, 100)
        shelter = num(where, site, "abrigo", -2, 2, True)
        num(where, site, "agua_min", 0, 600)
        num(where, site, "piedra_min", 0, 600)
        by = site.get("abrigo_por")
        if by is not None and shelter is not None and not (
                (by in SITE_SHELTER_FOR and shelter > 0) or (by in SITE_SHELTER_AGAINST and shelter < 0)):
            errors.append(f"{where}: 'abrigo_por' es sol, muralla o lluvia con abrigo > 0, o borde o sombra con abrigo < 0")
        if site.get("certeza") not in VALID_CERTAINTY:
            errors.append(f"{where}: 'sitio.certeza' debe ser una de {sorted(VALID_CERTAINTY)}")
    seen_months = set()
    for where, rec in by_type["meses"]:
        if rec.get("id") not in CONSTRUCTION_MONTHS:
            errors.append(f"{where}: los meses son {list(CONSTRUCTION_MONTHS)}")
        seen_months.add(rec.get("id"))
        months(where, rec)
    for m in CONSTRUCTION_MONTHS:
        if m not in seen_months:
            errors.append(f"{rel}: faltan los meses {m!r}")
    if len(by_type["norma"]) != 1 or by_type["norma"][0][1].get("id") != "norma_techo":
        errors.append(f"{rel}: hace falta un registro 'norma' con id norma_techo")
    else:
        where, rec = by_type["norma"][0]
        check_id_list(where, rec, "reasignables", activities, "actividad", errors)
        check_id_list(where, rec, "campo", set(rec.get("reasignables") or []), "actividad reasignable", errors)
    seen: dict = {}
    for where, rec in by_type["parametro"]:
        check_named_parameters(rel, where, rec, CONSTRUCTION_PARAMETERS, seen, errors)
    for pid in CONSTRUCTION_PARAMETERS:
        if pid not in seen:
            errors.append(f"{rel}: falta el parámetro {pid!r}")
    if seen.get("sitio_llano_pct", 0) > seen.get("sitio_cuesta_pct", 100) or \
            seen.get("sitio_agua_cerca_min", 0) > seen.get("sitio_agua_lejos_min", 60) or \
            seen.get("sitio_piedra_cerca_min", 0) > seen.get("sitio_piedra_lejos_min", 60) or \
            seen.get("sitio_malo_nota", -1) >= seen.get("sitio_bueno_nota", 2):
        errors.append(f"{rel}: sitio_llano_pct <= sitio_cuesta_pct, cerca <= lejos y sitio_malo_nota < sitio_bueno_nota")
    if seen.get("inicial_minimo", 0) > seen.get("inicial_maximo", 1) or \
            seen.get("temporal_dano_minimo", 0) > seen.get("temporal_dano_maximo", 1):
        errors.append(f"{rel}: los mínimos deben ser <= los máximos")
    if not seen.get("cubierta_sin_techo", 0) <= seen.get("cubierta_reparar_urgente", 1) <= seen.get("cubierta_reparar", 1):
        errors.append(f"{rel}: cubierta_sin_techo <= cubierta_reparar_urgente <= cubierta_reparar")
    bands = [seen.get(k, 0) for k in ("calidad_corriente_desde", "calidad_buena_desde", "calidad_fina_desde", "calidad_recordada_desde")]
    if bands != sorted(bands) or len(set(bands)) != len(bands):
        errors.append(f"{rel}: los umbrales de calidad deben ir subiendo")


# Twin of kNeedsParameters in sim/src/needs.cpp: id -> (unit, lo, hi, kind).
NEEDS_PARAMETERS = {
    "nivel_inicial": ("puntos", 50, 100, "num"), "coste_hora": ("puntos", 1, 6, "num"),
    "recuperacion_noche": ("proporcion", 0.2, 0.9, "num"), "recuperacion_descanso_hora": ("proporcion", 0, 0.1, "num"),
    "recuperacion_hambre_baja": ("proporcion", 0.3, 1, "num"), "recuperacion_hambre_media": ("proporcion", 0.3, 1, "num"),
    "coste_menores": ("factor", 0, 1, "num"), "edad_coste_completo": ("anios", 6, 16, "int"),
    "umbral_algo": ("puntos", 0, 100, "num"), "umbral_cansada": ("puntos", 0, 100, "num"),
    "umbral_muy": ("puntos", 0, 100, "num"), "umbral_agotada": ("puntos", 0, 100, "num"),
    "umbral_rinde": ("puntos", 0, 100, "num"), "factor_cansada": ("factor", 0, 1, "num"),
    "factor_muy": ("factor", 0, 1, "num"), "factor_agotada": ("factor", 0, 1, "num"),
    "calidad_menos_muy": ("grados", 0, 4, "int"), "calidad_menos_agotada": ("grados", 0, 4, "int"),
    "descanso_peso_cansada": ("factor", 1, 10, "num"), "parte_almuerzo": ("proporcion", 0, 1, "num"),
    "noche_bajo_media": ("grados", 2, 8, "num"), "correccion_epoca": ("grados", -1.5, 0.5, "num"),
    "ola_frio_c": ("grados", 0, 10, "num"), "ola_frio_dias": ("dias", 1, 30, "int"),
    "ropa_c": ("grados", 0, 8, "num"), "lecho_c": ("grados", 0, 5, "num"),
    "confort_c": ("grados", 10, 20, "num"), "frio_calidad_k": ("factor", 0, 0.2, "num"),
    "frio_calidad_min": ("proporcion", 0, 1, "num"), "umbral_noche_fria": ("grados", 1, 15, "int"),
    "riesgo_muy": ("factor", 1, 10, "num"), "riesgo_agotada": ("factor", 1, 10, "num"),
    "riesgo_hambre": ("factor", 1, 10, "num"),
    # Stage A2a (ADR 0049; contract §24-§29).
    "empapar_orballo_min": ("minutos", 1, 600, "int"),
    "empapar_lluvia_min": ("minutos", 1, 600, "int"),
    "empapar_temporal_min": ("minutos", 1, 600, "int"),
    "bosque_empapar_factor": ("factor", 1, 10, "int"),
    "abrigo_empapar_factor": ("factor", 1, 20, "int"),
    "secar_hogar_min": ("minutos", 1, 600, "int"),
    "secar_abrigo_min": ("minutos", 1, 600, "int"),
    "secar_raso_min": ("minutos", 1, 1440, "int"),
    "mojado_frio_c": ("grados", 0, 10, "num"),
    "aguante_mojado_min": ("minutos", 1, 1440, "int"),
    "exceso_max_h": ("horas", 1, 24, "int"),
    "vuelta_min": ("minutos", 0, 600, "int"),
    "factor_orballo": ("factor", 0, 1, "num"),
    "factor_lluvia": ("factor", 0, 1, "num"),
    "factor_temporal": ("factor", 0, 1, "num"),
    "factor_helada": ("factor", 0, 1, "num"),
    "factor_calor": ("factor", 0, 1, "num"),
    "calor_dureza_min": ("factor", 0, 1.5, "num"),
    "calor_dureza_factor": ("factor", 1, 3, "num"),
    "catarro_base_fria": ("probabilidad", 0, 0.1, "num"),
    "catarro_base_templada": ("probabilidad", 0, 0.1, "num"),
    "catarro_base_calida": ("probabilidad", 0, 0.1, "num"),
    "k_mojado": ("probabilidad", 0, 1, "num"),
    "mojado_templada": ("factor", 0, 1, "num"),
    "mojado_calida": ("factor", 0, 1, "num"),
    "p_contagio": ("probabilidad", 0, 1, "num"),
    "contagio_apretados": ("factor", 1, 5, "num"),
    "vulnerable_hambre_baja": ("factor", 1, 5, "num"),
    "vulnerable_hambre_media": ("factor", 1, 5, "num"),
    "vulnerable_hambre_larga": ("factor", 1, 5, "num"),
    "vulnerable_muy_cansada": ("factor", 1, 5, "num"),
    "vulnerable_agotada": ("factor", 1, 5, "num"),
    "vulnerable_menor": ("factor", 1, 5, "num"),
    "edad_menor": ("anios", 1, 10, "int"),
    "edad_madura": ("anios", 30, 70, "int"),
    "edad_vieja": ("anios", 40, 90, "int"),
    "frio_catarro": ("factor", 1, 5, "num"),
    "fuego_pobre_c": ("grados", 0, 10, "num"),
    "fuego_pobre_catarro": ("factor", 1, 5, "num"),
    "fuego_pobre_secar": ("factor", 1, 10, "num"),
    "sin_lena_c": ("grados", 0, 15, "num"),
    "frio_catarro_mucho": ("factor", 1, 5, "num"),
    "umbral_noche_muy_fria": ("grados", 1, 20, "int"),
    "catarro_dias_min": ("dias", 1, 30, "int"),
    "catarro_dias_max": ("dias", 1, 30, "int"),
    "dias_contagio": ("dias", 0, 30, "int"),
    "dias_inmunidad": ("dias", 0, 365, "int"),
    "p_calentura": ("probabilidad", 0, 1, "num"),
    "calentura_vulnerable": ("factor", 1, 5, "num"),
    "calentura_vieja": ("factor", 1, 5, "num"),
    "calentura_dias_min": ("dias", 1, 10, "int"),
    "calentura_dias_max": ("dias", 1, 10, "int"),
    "factor_tos": ("factor", 0, 1, "num"),
    "p_complicacion": ("probabilidad", 0, 1, "num"),
    "complicacion_bebe": ("factor", 1, 20, "num"),
    "complicacion_nino": ("factor", 1, 20, "num"),
    "complicacion_madura": ("factor", 1, 20, "num"),
    "complicacion_vieja": ("factor", 1, 20, "num"),
    "complicacion_hambre_media": ("factor", 1, 10, "num"),
    "complicacion_hambre_larga": ("factor", 1, 10, "num"),
    "complicacion_agotada": ("factor", 1, 10, "num"),
    "complicacion_frio_mojada": ("factor", 1, 10, "num"),
    "complicacion_sin_cuidado": ("factor", 1, 10, "num"),
    "complicacion_salir": ("factor", 1, 10, "num"),
    "coste_velar": ("puntos", 0, 50, "num"),
    "pecho_dias_min": ("dias", 1, 60, "int"),
    "pecho_dias_max": ("dias", 1, 60, "int"),
    "convalecencia_dias": ("dias", 0, 90, "int"),
    "convalecencia_factor": ("factor", 0, 1, "num"),
    "letal_menor": ("probabilidad", 0, 1, "num"),
    "letal_adulta": ("probabilidad", 0, 1, "num"),
    "letal_madura": ("probabilidad", 0, 1, "num"),
    "letal_vieja": ("probabilidad", 0, 1, "num"),
    "letal_sin_cuidado": ("factor", 1, 5, "num"),
    "letal_frio_mojada": ("factor", 1, 5, "num"),
    "curar_maximo": ("proporcion", 0, 1, "num"),
    "parte_respiratoria_0": ("proporcion", 0, 1, "num"),
    "parte_respiratoria_1": ("proporcion", 0, 1, "num"),
    "parte_respiratoria_5": ("proporcion", 0, 1, "num"),
    "parte_respiratoria_50": ("proporcion", 0, 1, "num"),
    "parte_respiratoria_65": ("proporcion", 0, 1, "num"),
    "animo_racha_desde": ("dias", 0, 30, "int"),
    "animo_racha_max": ("puntos", 0, 10, "int"),
    "animo_harta": ("dias", 1, 60, "int"),
    "animo_mojada": ("puntos", -10, 0, "int"),
    "animo_empapada": ("puntos", -10, 0, "int"),
    "animo_noche_fria": ("puntos", -10, 0, "int"),
    "animo_noche_muy_fria": ("puntos", -10, 0, "int"),
    "animo_helada": ("puntos", -10, 0, "int"),
    "animo_calor": ("puntos", -10, 0, "int"),
    "animo_sol": ("puntos", 0, 5, "int"),
    "animo_sol_racha": ("dias", 1, 30, "int"),
    "animo_templado": ("puntos", 0, 5, "int"),
    "animo_calentura": ("puntos", -10, 0, "int"),
    "animo_pecho": ("puntos", -10, 0, "int"),
}
NEEDS_SITES = ("cabana_acabada", "cabana_habitable", "con_parientes", "castro_viejo", "abrigo", "al_raso")
NEEDS_RAIN = ("a_cubierto", "aplaza", "vuelve", "sigue")  # needs_code::kCovered... (contract §25.1)
NEEDS_HEALTH_SEASONS = ("fria", "templada", "calida")    # needs_code::kSeasonCold... (§27.2)
NEEDS_ORDERED = (("catarro_dias_min", "catarro_dias_max"), ("calentura_dias_min", "calentura_dias_max"),
                 ("pecho_dias_min", "pecho_dias_max"), ("edad_menor", "edad_madura"), ("edad_madura", "edad_vieja"),
                 ("umbral_noche_fria", "umbral_noche_muy_fria"))


def check_needs(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::needs_from_json (sim/src/needs.cpp), file necesidades.json."""
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = [r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"]
    seen: dict = {}
    hardness: dict = {}
    sites: set = set()
    months: set = set()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        rid = rec.get("id")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, NEEDS_PARAMETERS, seen, errors)
        elif kind == "dureza":
            if rid not in activities:
                errors.append(f"{where}: actividad desconocida en actividades.json")
            elif rid in hardness:
                errors.append(f"{where}: dureza repetida")
            value = rec.get("valor")
            if not is_number(value) or not 0 <= value <= 1.5:
                errors.append(f"{where}: 'valor' debe estar entre 0 y 1,5")
            else:
                hardness[rid] = value
            for key in ("lluvia", "orballo", "temporal"):
                if key == "temporal" and key not in rec:
                    continue  # optional: as with "lluvia" (P412)
                if rec.get(key) not in NEEDS_RAIN:
                    errors.append(f"{where}: '{key}' debe ser una de {list(NEEDS_RAIN)}")
        elif kind == "dormir":
            if rid not in NEEDS_SITES:
                errors.append(f"{where}: los sitios de dormir son {list(NEEDS_SITES)}")
            elif rid in sites:
                errors.append(f"{where}: sitio repetido")
            sites.add(rid)
            for key, lo, hi in (("calidad", 0, 1), ("abrigo_c", 0, 20), ("camino_dureza", 0, 1.5)):
                if not is_number(rec.get(key)) or not lo <= rec[key] <= hi:
                    errors.append(f"{where}: '{key}' debe estar entre {lo} y {hi}")
            if not is_int(rec.get("camino_min")) or not 0 <= rec["camino_min"] <= 240:
                errors.append(f"{where}: 'camino_min' debe ser un entero entre 0 y 240")
            if not isinstance(rec.get("lecho"), bool):
                errors.append(f"{where}: 'lecho' debe ser true o false")
        elif kind == "temperatura":
            month = rec.get("mes")
            if not is_int(month) or not 1 <= month <= 12:
                errors.append(f"{where}: 'mes' debe ser 1-12")
            elif month in months:
                errors.append(f"{where}: mes repetido")
            else:
                months.add(month)
            if not is_number(rec.get("media_c")) or not -20 <= rec["media_c"] <= 40:
                errors.append(f"{where}: 'media_c' debe estar entre -20 y 40")
            if rec.get("salud") not in NEEDS_HEALTH_SEASONS:
                errors.append(f"{where}: 'salud' debe ser una de {list(NEEDS_HEALTH_SEASONS)}")
        else:
            errors.append(f"{where}: 'tipo' desconocido")
    for pid in NEEDS_PARAMETERS:
        if pid not in seen:
            errors.append(f"{rel}: falta el parámetro {pid!r}")
    for aid in activities:
        if aid not in hardness:
            errors.append(f"{rel}: falta la dureza de {aid!r}")
    if hardness.get("descansar", 0) != 0:
        errors.append(f"{rel}: descansar no puede cansar (dureza 0)")
    for site in NEEDS_SITES:
        if site not in sites:
            errors.append(f"{rel}: falta el sitio de dormir {site!r}")
    if len(months) != 12:
        errors.append(f"{rel}: faltan meses de 'temperatura'")
    t = [seen.get(k, 0) for k in ("umbral_algo", "umbral_cansada", "umbral_muy", "umbral_agotada")]
    if not t[0] > t[1] > t[2] > t[3]:
        errors.append(f"{rel}: umbral_algo > umbral_cansada > umbral_muy > umbral_agotada")
    if seen.get("umbral_rinde", 100) < seen.get("umbral_muy", 0):
        errors.append(f"{rel}: umbral_rinde debe ser >= umbral_muy")
    if not seen.get("factor_cansada", 1) >= seen.get("factor_muy", 1) >= seen.get("factor_agotada", 0):
        errors.append(f"{rel}: factor_cansada >= factor_muy >= factor_agotada")
    if seen.get("calidad_menos_muy", 0) > seen.get("calidad_menos_agotada", 4):
        errors.append(f"{rel}: calidad_menos_muy <= calidad_menos_agotada")
    for low, high in NEEDS_ORDERED:
        if low in seen and high in seen and seen[low] > seen[high]:
            errors.append(f"{rel}: '{low}' no puede ser mayor que '{high}'")
    if seen.get("dias_contagio", 0) > seen.get("catarro_dias_min", 30) or \
            seen.get("calentura_dias_max", 0) > seen.get("catarro_dias_min", 30):
        errors.append(f"{rel}: dias_contagio y calentura_dias_max no pueden pasar de catarro_dias_min")


ZONES_PARAMETERS = {
    # id: (unidad, mínimo, máximo, tipo) — twin of kParameters in sim/src/zones.cpp
    "max_zonas": ("zonas", 1, 64, "int"),
    "dias_max_encargo": ("dias", 1, 30, "int"),
    "edad_min_encargo": ("anios", 6, 30, "int"),
    "edad_max_encargo": ("anios", 30, 100, "int"),
    "si_mucha_confianza": ("proporcion", 0, 1, "num"),
    "si_bastante_confianza": ("proporcion", 0, 1, "num"),
    "si_poca_confianza": ("proporcion", 0, 1, "num"),
    "si_sin_confianza": ("proporcion", 0, 1, "num"),
    "dias_encargo_casa_estacion": ("dias", 1, 92, "int"),
    "dias_despues_max": ("dias", 0, 90, "int"),
    "minutos_lejos": ("minutos", 1, 240, "int"),
    "minutos_campo_lejos": ("minutos", 1, 240, "int"),
    "minutos_zona_lejos": ("minutos", 1, 240, "int"),
    "no_campo_lejos": ("proporcion", 0, 1, "num"),
    "hectareas_campo_casa": ("hectareas", 0, 20, "num"),
    "meses_siega_desde": ("mes", 1, 12, "int"),
    "meses_siega_hasta": ("mes", 1, 12, "int"),
    "lena_aviso_dias": ("dias", 0, 60, "int"),
    "lena_reaccion_casas": ("casas", 1, 20, "int"),
    "lena_inicial_dias": ("dias", 0, 60, "int"),
    "monton_sobra_cargas": ("cargas", 50, 200, "int"),
    "lena_sobra_dias": ("dias", 300, 450, "int"),
    "acopio_vuelve_pct": ("porcentaje", 50, 95, "int"),
}


def check_zones(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::zones_from_json (sim/src/zones.cpp), file zonas.json (ADR 0055)."""
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    places = [r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "lugar"]
    activities = [r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"]
    kinds: list = []
    kind_places: dict = {}
    kind_of: dict = {}
    sites = 0
    zone_places: set = set()
    errands: list = []
    errand_recs: list = []
    seen: dict = {}
    movable = False

    def months_ok(value) -> bool:
        return isinstance(value, list) and value and all(is_int(m) and 1 <= m <= 12 for m in value)

    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "tipo_zona":
            if rec.get("codigo") != len(kinds):
                errors.append(f"{where}: 'codigo' debe seguir el orden del archivo desde 0")
            kinds.append(rec.get("id"))
            check_text(where, rec, "nombre", errors)
            lugares = rec.get("lugares")
            acts = rec.get("actividades")
            if not isinstance(lugares, list) or not lugares or any(p not in places for p in lugares):
                errors.append(f"{where}: 'lugares' debe ser una lista de lugares de actividades.json")
                lugares = []
            if not isinstance(acts, list) or not acts or any(a not in activities for a in acts):
                errors.append(f"{where}: 'actividades' debe ser una lista de actividades de actividades.json")
                acts = []
            kind_places[rec.get("id")] = set(lugares)
            for a in acts:
                for p in lugares:
                    if (a, p) in kind_of:
                        errors.append(f"{where}: dos tipos de zona para {a} en {p}")
                    kind_of[(a, p)] = rec.get("id")
            if rec.get("mando") not in ("directo", "casa"):
                errors.append(f"{where}: 'mando' debe ser directo o casa")
            if not months_ok(rec.get("meses")):
                errors.append(f"{where}: 'meses' debe ser una lista de meses 1-12")
            franjas = rec.get("franjas")
            if not isinstance(franjas, list) or not franjas or any(f not in ("manana", "tarde") for f in franjas):
                errors.append(f"{where}: las franjas de una zona son manana y tarde")
            gmax = rec.get("gente_max")
            if not is_int(gmax) or not 0 <= gmax <= 20:
                errors.append(f"{where}: 'gente_max' debe ser un entero 0-20")
                gmax = 20
            if not is_int(rec.get("gente")) or not 0 <= rec.get("gente") <= gmax:
                errors.append(f"{where}: 'gente' debe ser un entero 0-gente_max")
            if not is_int(rec.get("edad_min")) or not 0 <= rec.get("edad_min") <= 40:
                errors.append(f"{where}: 'edad_min' debe ser un entero 0-40")
            unit = rec.get("unidad")
            if unit not in ("kcal", "cargas", "jornadas"):
                errors.append(f"{where}: 'unidad' debe ser kcal, cargas o jornadas")
            if unit in ("kcal", "cargas"):
                rate = rec.get("por_hora")
                if not (isinstance(rate, list) and len(rate) == 2 and all(is_number(v) for v in rate)
                        and 0 <= rate[0] <= rate[1] <= 100000 and rate[1] > 0):
                    errors.append(f"{where}: 'por_hora' debe ser [mínimo, máximo] con 0 <= mínimo <= máximo y máximo > 0")
            factor = rec.get("factor_mes")
            if factor is not None and not (isinstance(factor, list) and len(factor) == 12
                                           and all(is_number(v) and 0 <= v <= 10 for v in factor)):
                errors.append(f"{where}: 'factor_mes' debe tener 12 números 0-10")
            model = rec.get("modelo")
            if model is not None:
                if model not in ("logistico", "rebrote") or unit == "jornadas":
                    errors.append(f"{where}: 'modelo' debe ser logistico o rebrote, con kcal o cargas")
                ok = (is_number(rec.get("reserva_ha")) and 0 < rec.get("reserva_ha") <= 10000000
                      and is_number(rec.get("inicio")) and 0 < rec.get("inicio") <= 1
                      and is_number(rec.get("crecimiento")) and 0 <= rec.get("crecimiento") <= 2
                      and is_number(rec.get("cupo")) and 0 <= rec.get("cupo") <= 1
                      and is_number(rec.get("umbral_resiente")) and 0 <= rec.get("umbral_resiente") <= 1)
                if not ok:
                    errors.append(f"{where}: reserva_ha > 0, inicio 0-1, crecimiento 0-2, cupo 0-1 y umbral_resiente 0-1")
            if "bellota_sitios" in rec:
                site_ids = {r.get("id") for r in records if r.get("tipo") == "sitio"}
                bs = rec.get("bellota_sitios")
                rng_ok = lambda v, lo, hi: (isinstance(v, list) and len(v) == 2 and all(is_number(x) for x in v)
                                            and lo <= v[0] <= v[1] <= hi)
                if (not isinstance(bs, list) or not bs or any(s not in site_ids for s in bs)
                        or not months_ok(rec.get("bellota_meses"))
                        or not rng_ok(rec.get("bellota_por_hora"), 0, 100000)
                        or not rng_ok(rec.get("bellota_anio"), 0, 5)
                        or not is_int(rec.get("bellota_max_semanas")) or not 0 <= rec.get("bellota_max_semanas") <= 52):
                    errors.append(f"{where}: bellota (P512): bellota_sitios conocidos, bellota_meses, bellota_por_hora y "
                                  "bellota_anio [mín, máx], bellota_max_semanas 0-52")
            if "meses_consumo_alto" in rec:
                if not months_ok(rec.get("meses_consumo_alto")) or not all(
                        is_number(rec.get(k)) and 0 <= rec.get(k) <= 100 for k in ("consumo_casa_alto", "consumo_casa_bajo")):
                    errors.append(f"{where}: consumo de leña: meses_consumo_alto, consumo_casa_alto y consumo_casa_bajo")
        elif kind == "sitio":
            if rec.get("codigo") != sites:
                errors.append(f"{where}: 'codigo' debe seguir el orden de los sitios desde 0")
            sites += 1
            check_text(where, rec, "nombre", errors)
            if rec.get("lugar") not in places:
                errors.append(f"{where}: lugar desconocido")
            if not is_int(rec.get("minutos")) or not 0 <= rec.get("minutos") <= 240:
                errors.append(f"{where}: 'minutos' debe ser un entero 0-240")
            if not (is_number(rec.get("hectareas")) and 0 < rec.get("hectareas") <= 100000
                    and is_number(rec.get("calidad")) and 0 < rec.get("calidad") <= 5):
                errors.append(f"{where}: 'hectareas' > 0 y 'calidad' en (0, 5]")
            tipos = rec.get("tipos")
            if not isinstance(tipos, list) or not tipos:
                errors.append(f"{where}: faltan 'tipos'")
            else:
                for t in tipos:
                    if t not in kind_places:
                        errors.append(f"{where}: tipo de zona desconocido '{t}' (los tipos van antes que los sitios)")
                    elif rec.get("lugar") not in kind_places[t]:
                        errors.append(f"{where}: el tipo {t} no se hace en ese lugar")
            # ADR 0063 §12.3: with whom the site is shared or borders (codes of vecinos.json).
            for key in ("compartido_con", "linda_castro", "por_rio"):
                lst = rec.get(key)
                if not isinstance(lst, list) or len(set(map(str, lst))) != len(lst if isinstance(lst, list) else []):
                    errors.append(f"{where}: '{key}' debe ser una lista de vecinos sin repetir")
                    continue
                for n in lst:
                    if n not in NEIGHBOUR_IDS:
                        errors.append(f"{where}: vecino desconocido '{n}' en '{key}'")
            if isinstance(rec.get("por_rio"), list) and isinstance(rec.get("linda_castro"), list):
                if not set(rec["por_rio"]) <= set(rec["linda_castro"]):
                    errors.append(f"{where}: 'por_rio' solo con vecinos de 'linda_castro'")
        elif kind == "lugar_zona":
            place = rec.get("lugar")
            if place not in places or place in zone_places:
                errors.append(f"{where}: lugar desconocido o repetido")
            zone_places.add(place)
            if not is_int(rec.get("minutos")) or not 0 <= rec.get("minutos") <= 240:
                errors.append(f"{where}: 'minutos' debe ser un entero 0-240")
            if not (is_number(rec.get("calidad")) and 0 < rec.get("calidad") <= 5
                    and is_number(rec.get("hectareas")) and 0 <= rec.get("hectareas") <= 100000):
                errors.append(f"{where}: 'calidad' en (0, 5] y 'hectareas' >= 0")
            check_text(where, rec, "en", errors)
        elif kind == "encargo":
            if rec.get("codigo") != len(errands):
                errors.append(f"{where}: 'codigo' debe seguir el orden de los encargos desde 0")
            errands.append(rec.get("id"))
            errand_recs.append((where, rec))
            check_text(where, rec, "nombre", errors)
            if rec.get("actividad") not in activities:
                errors.append(f"{where}: actividad desconocida")
            if "tipo_zona" in rec and rec.get("tipo_zona") not in kinds:
                errors.append(f"{where}: tipo_zona desconocido")
            lugares = rec.get("lugares")
            if not isinstance(lugares, list) or not lugares or any(p not in places for p in lugares):
                errors.append(f"{where}: 'lugares' debe ser una lista de lugares de actividades.json")
            if not is_int(rec.get("edad_min")) or not 0 <= rec.get("edad_min") <= 40:
                errors.append(f"{where}: 'edad_min' debe ser un entero 0-40")
        elif kind == "vista":
            if rec.get("lugar") not in places:
                errors.append(f"{where}: lugar desconocido")
            check_text(where, rec, "texto", errors)
            if "encargo" in rec and rec.get("encargo") not in errands:
                errors.append(f"{where}: encargo desconocido (los encargos van antes que las vistas)")
            if "meses" in rec and not months_ok(rec.get("meses")):
                errors.append(f"{where}: 'meses' debe ser una lista de meses 1-12")
        elif kind == "movibles":
            movable = True
            acts = rec.get("actividades")
            if not isinstance(acts, list) or not acts or any(a not in activities for a in acts):
                errors.append(f"{where}: 'actividades' debe ser una lista de actividades de actividades.json")
            elif any(activities.index(a) >= 32 for a in acts):
                errors.append(f"{where}: actividad movible con código >= 32")
            fijas = rec.get("fijas", [])
            if not isinstance(fijas, list) or any(
                    not isinstance(f, dict) or f.get("actividad") not in activities or not months_ok(f.get("meses"))
                    for f in fijas):
                errors.append(f"{where}: 'fijas' debe ser una lista de {{actividad, meses 1-12}}")
        elif kind == "parametro":
            check_named_parameters(rel, where, rec, ZONES_PARAMETERS, seen, errors)
        else:
            errors.append(f"{where}: tipo desconocido")
    for pid in ZONES_PARAMETERS:
        if pid not in seen:
            errors.append(f"{rel}: falta el parámetro {pid}")
    if len(kinds) != 7:
        errors.append(f"{rel}: deben ser 7 tipos de zona")
    if len(errands) != 6:
        errors.append(f"{rel}: deben ser 6 encargos")
    if not movable:
        errors.append(f"{rel}: falta el registro 'movibles'")
    if seen.get("meses_siega_desde", 1) > seen.get("meses_siega_hasta", 12):
        errors.append(f"{rel}: meses_siega_desde > meses_siega_hasta")
    for kid, kplaces in kind_places.items():
        for p in kplaces:
            if p not in zone_places:
                errors.append(f"{rel}: falta el lugar_zona de {p} (tipo {kid})")
    for where, rec in errand_recs:
        if "tipo_zona" not in rec:
            continue
        for p in rec.get("lugares") or []:
            if kind_of.get((rec.get("actividad"), p)) != rec.get("tipo_zona"):
                errors.append(f"{where}: el encargo no hace el trabajo de su tipo_zona en {p}")
    # The mountain (ADR 0075; twin of parse_site and zones_from_json in sim/src/zones.cpp), all optional.
    site_recs = {r.get("id"): r for r in records if isinstance(r, dict) and r.get("tipo") == "sitio"}
    if len(site_recs) > 32:
        errors.append(f"{rel}: como mucho 32 sitios")
    for sid, r in site_recs.items():
        where = f"{rel} ({sid})"
        linda = r.get("linda_con", [])
        if not isinstance(linda, list) or any(not isinstance(s, str) or not s for s in linda) \
                or len(set(linda)) != len(linda) or sid in linda:
            errors.append(f"{where}: 'linda_con' debe ser una lista de sitios sin repetir (y no él mismo)")
            continue
        for other in linda:
            if other not in site_recs:
                errors.append(f"{where}: 'linda_con' con un sitio desconocido '{other}'")
            elif sid not in (site_recs[other].get("linda_con") or []):
                errors.append(f"{rel}: 'linda_con' no es simétrico: {sid} y {other}")
        for key in ("junto_casas", "ladera", "acelera"):
            if key in r and not isinstance(r[key], bool):
                errors.append(f"{where}: '{key}' debe ser true o false")
        if "cortafuegos_m" in r and not (is_int(r["cortafuegos_m"]) and 0 <= r["cortafuegos_m"] <= 600):
            errors.append(f"{where}: 'cortafuegos_m' debe ser un entero 0-600 (sin quemas de dos días en M1)")
        if "anios_sin_trabajo" in r and not (is_int(r["anios_sin_trabajo"]) and 0 <= r["anios_sin_trabajo"] <= 100):
            errors.append(f"{where}: 'anios_sin_trabajo' debe ser un entero 0-100")


LIFE_PARAMETERS = {
    "edad_minima_llevar": ("anios", 6, 20, "int"), "edad_minima_abordar": ("anios", 3, 20, "int"),
    "max_abordajes_dia": ("abordajes", 0, 3, "int"), "dias_enfermedad_reciente": ("dias", 0, 30, "int"),
    "semanas_escasez": ("semanas", 0, 52, "num"), "semanas_sobra": ("semanas", 0, 104, "num"),
    "p_cuidame": ("probabilidad", 0, 1, "num"), "p_asamblea": ("probabilidad", 0, 1, "num"),
    "p_como_esta": ("probabilidad", 0, 1, "num"), "p_comida": ("probabilidad", 0, 1, "num"),
    "p_ayuda": ("probabilidad", 0, 1, "num"), "p_charla": ("probabilidad", 0, 1, "num"),
    "charlas_que_cortan": ("charlas", 0, 3, "int"),
    "aviso_comida_dias_ultimo": ("dias", 0, 120, "int"),
    "aviso_comida_rearme": ("dias", 0, 365, "int"),
    "ayuda_dias_misma_persona": ("dias", 0, 60, "int"),
    "ayuda_max_semana": ("peticiones", 0, 7, "int"),
    "ayuda_parentesco_max": ("generaciones", 0, 4, "int"),
    "como_esta_rearme": ("dias", 0, 30, "int"),
    "charla_dias_misma_persona": ("dias", 0, 30, "int"),
    "charlas_casa_dia": ("charlas", 0, 3, "int"),
    "comida_dias_misma_casa": ("dias", 0, 120, "int"),
    "visita_viene_prob": ("probabilidad", 0, 1, "fixed"),
    "visita_viene_semana_max": ("visitas", 0, 7, "int"),
    "visita_viene_confianza": ("confianza", 0, 100, "int"),
    "visita_viene_dias_nacimiento": ("dias", 0, 60, "int"),
    "visita_viene_dias_convalecencia": ("dias", 0, 30, "int"),
    "visita_viene_confianza_nacimiento": ("confianza", 0, 100, "int"),
    "embarazo_se_sabe_dias": ("dias", 0, 280, "int"),
    "embarazo_se_nota_dias": ("dias", 0, 280, "int"),
    "embarazo_se_mueve_dias": ("dias", 0, 280, "int"),
    "como_esta_embarazo_dias": ("dias", 1, 60, "int"),
}
LIFE_LISTS = {"ayuda_actividades"}


def check_life(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::life_from_json (sim/src/life.cpp), file vida.json (ADR 0053)."""
    seen: dict = {}
    lists: set = set()
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        if rec.get("tipo") == "lista":
            # ayuda_actividades (P546): known activities of actividades.json, not descansar, not repeated.
            if rec.get("id") not in LIFE_LISTS:
                errors.append(f"{where}: lista desconocida")
                continue
            if rec.get("id") in lists:
                errors.append(f"{where}: lista repetida")
            lists.add(rec.get("id"))
            values = rec.get("valores")
            if not isinstance(values, list):
                errors.append(f"{where}: falta la lista 'valores'")
                continue
            names: set = set()
            for v in values:
                if v not in activities:
                    errors.append(f"{where}: actividad desconocida en actividades.json: {v!r}")
                elif v == "descansar":
                    errors.append(f"{where}: 'descansar' no es una tarea con la que ayudar")
                elif v in names:
                    errors.append(f"{where}: actividad repetida {v!r}")
                names.add(v)
            continue
        if rec.get("tipo") != "parametro":
            errors.append(f"{where}: 'tipo' debe ser 'parametro' o 'lista'")
            continue
        check_named_parameters(rel, where, rec, LIFE_PARAMETERS, seen, errors)
    for rid in LIFE_PARAMETERS:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    for rid in LIFE_LISTS - lists:
        errors.append(f"{rel}: falta la lista {rid}")
    if seen.get("semanas_sobra", 0) < seen.get("semanas_escasez", 0):
        errors.append(f"{rel}: semanas_sobra no puede ser menor que semanas_escasez")
    if not (seen.get("embarazo_se_nota_dias", 0) <= seen.get("embarazo_se_mueve_dias", 0) <= seen.get("embarazo_se_sabe_dias", 0)):
        errors.append(f"{rel}: embarazo_se_nota_dias <= embarazo_se_mueve_dias <= embarazo_se_sabe_dias")


# Twin of kTalkParameters in sim/src/talk.cpp (M2, conversacion.md §8.1, §13).
TALK_PARAMETERS = {
    "p_charla_sin_tema": ("probabilidad", 0, 1, "num"), "p_compania": ("probabilidad", 0, 1, "num"), "max_peticiones_dia": ("peticiones", 0, 3, "int"),
    "mult_casa": ("factor", 0, 10, "num"), "mult_pariente": ("factor", 0, 10, "num"),
    "mult_ya_sabido": ("factor", 0, 1, "num"), "mult_mayor": ("factor", 0, 10, "num"),
    "mult_afectado": ("factor", 0, 10, "num"), "mult_confianza": ("factor", 0, 10, "num"),
    "mult_faena": ("factor", 0, 1, "num"), "mult_obra_sin_suceso": ("factor", 0, 1, "num"),
    "dias_sin_repetir": ("dias", 1, 60, "int"), "voces_por_hecho": ("voces", 1, 3, "int"), "tope_confianza_charla": ("puntos", 0, 20, "int"),
    "max_sabido": ("cosas", 1, 256, "int"), "dias_memoria": ("dias", 1, 3650, "int"),
    "dias_memoria_agravio": ("dias", 1, 3650, "int"), "max_compromisos": ("compromisos", 0, 10, "int"),
    "confianza_cumplir": ("puntos", 0, 20, "int"), "confianza_incumplir": ("puntos", -20, 0, "int"),
    "dias_perdon": ("dias", 0, 365, "int"), "dias_misma_frase": ("dias", 0, 60, "int"),
    "umbral_habladora": ("caracter", 0, 1, "num"), "umbral_audacia": ("caracter", 0, 1, "num"),
    "peso_texto_caracter": ("factor", 0, 20, "num"), "dias_tras_siembra": ("dias", 0, 120, "int"),
    "cosecha_buena": ("proporcion", 0, 5, "num"), "cosecha_mala": ("proporcion", 0, 5, "num"),
    "bellota_buena": ("factor", 0, 5, "num"), "bellota_mala": ("factor", 0, 5, "num"),
    "comida_margen": ("proporcion", 0, 5, "num"), "bellota_casa_semanas": ("semanas", 0, 52, "int"),
    "simiente_dias": ("dias", 0, 365, "int"), "obra_a_medias": ("milesimas", 0, 1000, "int"),
    "obra_casi": ("milesimas", 0, 1000, "int"), "no_comida_dias": ("dias", 0, 365, "int"),
    "lluvia_franjas": ("franjas", 1, 3, "int"), "faena_dias": ("dias", 0, 60, "int"),
    "hambre_baja_dias": ("dias", 1, 120, "int"), "hambre_media_dias": ("dias", 1, 365, "int"),
    "escasez_sin_ayuda_dias": ("dias", 0, 365, "int"), "fiesta_parte_min": ("proporcion", 0, 1, "num"),
    "pocos_brazos": ("personas", 0, 10, "int"),
    "dias_chisme_persona": ("dias", 0, 365, "int"),
    "herencia_dias_respeto": ("dias", 0, 60, "int"), "mult_fuera_castro": ("factor", 0, 10, "num"),
    "dias_misma_frase_hecho": ("dias", 0, 60, "int"), "rumor_dias_min": ("dias", 0, 30, "int"),
    "rumor_dias_max": ("dias", 0, 30, "int"),
}
# Iria (§12.11): a «Hoy» with a perfect («hemos dejado», «ha muerto»); twin of the generator's.
def TODAY_PERFECT(body):
    return bool(re.search(r"\bHoy\b", body)) and bool(
        re.search(r"\b(he|has|ha|hemos|habéis|han)\s+[a-záéíóúñ]+(ado|ido|to|cho|sto)\b", body))


# Twin of kTalkConditions in sim/include/galsim/talk.hpp (conversacion-frases.md §12): only append.
# P1355: the holes that name someone; a template's text without any is «sin_sujeto» (twin of
# SUBJECT_HOLES in tools/charla_desde_frases.py).
TALK_SUBJECT_HOLES = ("{persona}", "{los_de}", "{los_de2}", "{casa}", "{fuera}", "{fuera2}", "{muerto}", "{los_de_ofendida}",
                      "{madre}", "{nino}", "{pareja}", "{otra_persona}", "{pariente_suyo}", "{pariente}", "{pastor}", "{lugar}",
                      "{sitio}", "{a_zona}")
TALK_CONDITIONS = [
    "callada", "habladora", "audaz", "timida", "en_siega", "en_siembra", "tras_siembra", "en_primavera",
    "en_otono", "otono_invierno", "helada_tardia", "mijo_sembrado", "panizo_sembrado", "cultivo_escanda",
    "cosecha_buena", "cosecha_mala", "bellota_buena", "bellota_mala", "comida_va_bien", "comida_va_justa",
    "comida_no_llega", "mal_de_pecho", "catarro_sin_mal_de_pecho", "alguien_cuida", "se_saltan_comidas",
    "casa_con_bellota", "hay_menores_en_casa", "tras_simiente_comida", "tu_casa_encabezas", "criatura_vive",
    "union_con_otro_castro", "hablas_con_la_pareja", "tiene_pariente_en_castro", "mayor_60", "menor_de_un_ano",
    "causa_fondo_mayor", "causa_fondo_menor", "causa_parto_criatura_vive", "causa_parto_criatura_muere",
    "causa_hambre", "causa_mal_de_pecho", "causa_violencia", "casa_habitable", "casa_acabada",
    "obra_casi_acabada", "obra_a_medias", "obra_empezada", "propone_tu_persona", "zona_lena", "zona_pasto",
    "zona_caza", "zona_pesca", "zona_recoleccion", "zona_piedra_barro", "tras_un_no", "casa_sin_escasez",
    "pariente_con_menos_nivel", "no_palabra", "contagiado_adulto", "lo_vio", "se_dice", "actividad_con_haz",
    "luna_nueva", "luna_llena",
    "con_queja", "sin_queja", "pariente_ofendida", "pastor_nino", "con_dote", "con_pago", "deslinde",
    "arreglo_herencia", "se_apaga", "juramento", "ruptura", "herencia_pariente", "herencia_castro",
    "apartada_con_ninos", "lado_propio", "sin_lado",
    "nace_vivo",
    # P957: who speaks is not of the house and worked on that work that day
    "echo_una_mano",
    "de_la_casa",
    "ajena",
    "ajena_de_oidas",
    # QA 2 of M2 (Q2-3): who speaks is of her own house (topic 1)
    "de_tu_casa",
    # M2b (Iria, 19-12-2026)
    "con_fuera", "castro_viejo", "herido_pariente",
    # Iria (QA 4 of the food, 2c-3): the fact's house does not reach the harvest (core count)
    "casa_no_llega",
]
CHARACTER_CONDITIONS = {"callada", "habladora", "audaz", "timida"}
# Twin of kTalkSourceNames in sim/include/galsim/talk.hpp: only append.
TALK_SOURCES = [
    "sin_tema", "tiempo_dia", "cosecha", "tiempo_anio", "faena", "anio_bellota", "catarro", "en_cama", "escasez",
    "hambre_dias", "agotamiento", "nacimiento", "union", "muerte", "obra_tarea_hecha", "obra_dano", "obra_estado",
    "casa_bajo_techo", "obra_sin_material", "asamblea", "encargo_visto", "zona_cambia", "lo_que_ha_pasado",
    "no_comida", "no_ayuda", "fiesta", "tarea_dejada", "compromiso_roto", "no_a_peticion", "habilidad", "contagio",
    "simiente", "agotamiento_repetido", "no_obra", "no_encargo", "pedir_cuidar", "pedir_obra", "lena", "ayuda",
    "pleito", "pleito_cerrado", "apartada", "se_va", "hablan_de_irse", "robo_vecinos", "herido", "matanza",
    "herencia_ganado", "robo_casa",
]
# guia-de-habla.md §3.8 (P457): words that never enter the mouth of someone of the
# castro (error) and those a person has to look at (warning). Whole words, without
# case or accents, with plurals and feminines; "mas" only without the accent (Iria, 10).
SPEECH_ERRORS = [
    "adios", "dios", "bendito", "bendecir", "milagro", "pecado", "infierno", "diablo", "demonio", "angel", "rezar",
    "padrino", "madrina", "compadre", "comadre", "ahijado", "navidad", "pascua", "carnaval", "cuaresma", "san juan",
    "todos los santos", "jesus", "moro", "ojala", "alcalde", "alguacil", "arroba", "celemin", "quintal", "aceite",
    "lunes", "martes", "miercoles", "jueves", "viernes", "sabado", "domingo", "semana", "quincena", "enero",
    "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre",
    "diciembre", "minuto", "reloj", "siglo", "decada", "antes de cristo", "metro", "kilometro", "kilo", "litro",
    "hectarea", "legua", "milla", "fanega", "ferrado", "por ciento", "dinero", "sueldo", "salario", "mercado",
    "escribir", "escrito", "firmar", "papel", "libro", "carta", "patata", "maiz", "judia", "tomate", "pimiento",
    "arroz", "azucar", "naranja", "limon", "cafe", "gallina", "gato", "castana", "horreo", "acero", "polvora",
    "boton", "pantalon", "infeccion", "microbio", "virus", "tumor", "cancer", "depresion", "estres", "celta",
    "galaico", "gallego", "galicia", "espana", "portugal", "patria", "nacion", "tribu", "clan", "rey", "principe",
    "vasallo", "caudillo", "jefe", "esclavo", "druida", "bardo", "samain", "beltane", "trisquel", "lug", "lugus",
    "runa", "bandua", "nabia", "reue", "cosus", "ith", "mouro", "meiga", "santa compana", "alto do castro",
    "castrolandin", "cuntis", "umia", "meira", "xinzo", "montesandeu", "castroloureiro", "a aurela", "sebil",
    "castrovite", "orazo", "a estrada", "cileni", "capori", "vale", "ok", "guay", "empero",
]
SPEECH_WARNINGS = [
    "hora", "segundo", "grado", "vara", "banco", "interes", "moneda", "roma", "leer", "apuntar", "gallo", "castano",
    "vino", "cielo", "cura", "santo", "noble", "senor", "tio", "aldea", "cristal", "vos",
]


def _plain(text: str) -> str:
    import unicodedata
    return "".join(c for c in unicodedata.normalize("NFD", text.lower()) if unicodedata.category(c) != "Mn")


def _speech_hits(text: str, words) -> list:
    plain = _plain(text)
    hits = []
    for w in words:
        # Whole word, with plurals and feminines (-s, -es, -a, -as).
        if re.search(r"(?<![a-zñ])" + re.escape(w) + r"(s|es|a|as)?(?![a-zñ])", plain):
            hits.append(w)
    return hits


def check_talk(rel, doc: dict, errors: list[str]) -> None:
    """Rules mirrored by galsim::talk_from_json (sim/src/talk.cpp), file charla.json (M2)."""
    seen: dict = {}
    for i, rec in enumerate(doc.get("registros") or []):
        if isinstance(rec, dict):
            check_named_parameters(rel, f"{rel}.registros[{i}] ({rec.get('id')})", rec, TALK_PARAMETERS, seen, errors)
    for rid in TALK_PARAMETERS:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    if seen.get("obra_casi", 0) < seen.get("obra_a_medias", 0):
        errors.append(f"{rel}: obra_casi no puede ser menor que obra_a_medias")
    if seen.get("rumor_dias_max", 0) < seen.get("rumor_dias_min", 0):
        errors.append(f"{rel}: rumor_dias_max no puede ser menor que rumor_dias_min")
    # The words of the rhythm (§12.9, P949-P952, P957, P966): optional; lists of non-empty strings.
    rhythm = doc.get("ritmo")
    if rhythm is not None:
        if not isinstance(rhythm, dict):
            errors.append(f"{rel}: 'ritmo' debe ser un objeto")
        else:
            # §12.13-§12.14: lists read by position have a fixed size (twin of talk.cpp and the generator).
            fixed = {"cumplido_visita": 2, "aviso_alba_p976": 2, "aviso_alba_cambio": 2, "pista_alba": 2, "comida_respuesta": 2,
                     "visita_plan": 3, "visita_llegada": 3, "visita_donde": 10, "visita_balde": 4, "gracias_visita": 5,
                     "obra_sin_tarea": 2, "motivo_obra": 4, "alba_en_balde": 6, "noche_en_balde": 2, "motivo_balde": 3,
                     "corte_visita": 2, "pista_corte_visita": 1, "pista_alba_visita": 1, "visita_rota": 2, "respuesta_puerperio": 1,
                     "coletilla_lactante": 1, "cumplido_obra": 1, "viene_llegada": 3, "muerte_criatura_parte": 2,
                     "muerte_criatura_propia": 4, "coletilla_dote": 4, "pista_velada_ocupada": 2,
                     "pista_velada_asamblea": 1, "alba_en_balde_asamblea": 2, "muerte_criatura_cuenta_propia": 2,
                     "nacimiento_propio": 2, "respuesta_robo_vecinos": 2, "respuesta_robo_casa": 6, "replica_robo_sabe": 7,
                     "replica_robo_ahora": 6, "respuesta_robo_quedado": 1, "replica_robo_quedado": 16, "respuesta_cerrado": 2, "replica_cerrado_como": 3,
                     "respuesta_no_cerrado": 2, "respuesta_con_fuera": 2, "respuesta_parte": 3, "respuesta_tu_casa": 2,
                     "replica_tu_lado": 3, "respuesta_pide": 3, "pide_no_encabezas": 3, "te_dan": 4, "devolver_ya": 1, "perdonar": 1, "deuda_10b": 3, "replica_cerrado_como_deuda": 3}
            lists = ("velada_entrada", "reproche_motivo", "cumplido", "gracias", "velada_obra", "aviso_alba",
                     "velada_casa_obra", "comida_replica_1", "comida_replica_2", "comida_replica_3", "gracias_luto",
                     "viene_enfermo", "viene_nacimiento", "viene_luto", "viene_ti_llegada",
                     "viene_ti_enfermo", "respuesta_misma_casa", "robo_vecino_replica", "replica_no_cerrado",
                     "replica_con_fuera", "replica_parte", "pide_grano", "pide_simiente", "replica_pide_si", "replica_pide_mitad", "replica_pide_no", "devuelven", "devuelven_parte", "gracias_devuelto", "replica_devolver_ya", "replica_perdonar", "te_perdonan", "deuda_10a", "deuda_10c", "deuda_10d") + tuple(fixed)
            for key in lists:
                v = rhythm.get(key, [])
                if not isinstance(v, list) or any(not isinstance(t, str) or not t for t in v):
                    errors.append(f"{rel}: ritmo.{key} debe ser una lista de frases")
                elif key in fixed and v and len(v) != fixed[key]:
                    errors.append(f"{rel}: ritmo.{key} lleva {fixed[key]} frases (orden fijo)")
            if "aviso_dejaras" in rhythm and not isinstance(rhythm["aviso_dejaras"], str):
                errors.append(f"{rel}: ritmo.aviso_dejaras debe ser una frase")
            unknown = set(rhythm) - set(lists) - {"aviso_dejaras"}
            if unknown:
                errors.append(f"{rel}: ritmo con claves desconocidas {sorted(unknown)}")
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = {r.get("id") for r in agenda_records if isinstance(r, dict) and r.get("tipo") == "actividad"}
    for a in doc.get("con_haz") or []:
        if a not in activities:
            errors.append(f"{rel}: con_haz: actividad desconocida {a!r}")
    texts_to_check = []

    def check_text(where, t, template_text=False):
        if isinstance(t, str):
            body, cond = t, None
        elif isinstance(t, dict):
            body, cond = t.get("texto"), t.get("si")
        else:
            errors.append(f"{where}: cada texto es una cadena o {{texto, si}}")
            return None
        if not isinstance(body, str) or not body.strip():
            errors.append(f"{where}: texto vacío")
            return None
        if cond is not None and cond not in TALK_CONDITIONS:
            errors.append(f"{where}: condición desconocida {cond!r}")
        if re.search(r"\d", re.sub(r"\{[a-z_]+\d\}", "", body)):  # {los_de2}, {fuera2} are holes
            errors.append(f"{where}: un texto no lleva cifras: {body!r}")
        if isinstance(t, dict) and "primera_vez" in t and t["primera_vez"] is not True:
            errors.append(f"{where}: 'primera_vez' solo puede ser true")
        if isinstance(t, dict) and "no_a_tu_casa" in t and t["no_a_tu_casa"] is not True:
            errors.append(f"{where}: 'no_a_tu_casa' solo puede ser true")
        if isinstance(t, dict) and "sin_respuesta" in t and t["sin_respuesta"] is not True:
            errors.append(f"{where}: 'sin_respuesta' solo puede ser true")
        # P1355 (Q2-12): «testigo» and «oidas» from §15.1 of the bank, never both; «sin_sujeto» is
        # marked by the generator on every text that names nobody (twin of SUBJECT_HOLES there).
        for mark in ("testigo", "oidas", "sin_sujeto"):
            if isinstance(t, dict) and mark in t and t[mark] is not True:
                errors.append(f"{where}: '{mark}' solo puede ser true")
        if isinstance(t, dict) and t.get("testigo") and t.get("oidas"):
            errors.append(f"{where}: 'testigo' y 'oidas' no van juntas (P1355)")
        if template_text:
            no_subject = not any(h in body for h in TALK_SUBJECT_HOLES)
            if no_subject != bool(isinstance(t, dict) and t.get("sin_sujeto")):
                errors.append(f"{where}: 'sin_sujeto' {'falta' if no_subject else 'sobra'} (P1355; lo marca charla_desde_frases.py): {body!r}")
        # Iria (§12.11): «Hoy» with «he/hemos + participio» needs its pair told later
        # («despues», with «Ayer» and the preterite) or «solo_hoy».
        later = t.get("despues") if isinstance(t, dict) else None
        only = t.get("solo_hoy") if isinstance(t, dict) else None
        if later is not None and (not isinstance(later, str) or not later.startswith("Ayer ")):
            errors.append(f"{where}: 'despues' es una frase que empieza por «Ayer »")
        if only is not None and only is not True:
            errors.append(f"{where}: 'solo_hoy' solo puede ser true")
        if TODAY_PERFECT(body) and later is None and only is None:
            errors.append(f"{where}: «Hoy» con «he/hemos + participio» sin su pareja «despues» ni «solo_hoy»: {body!r}")
        texts_to_check.append((where, body))
        return cond

    def check_answers(where, answers):
        if not isinstance(answers, list) or len(answers) != 3:
            errors.append(f"{where}: hacen falta exactamente 3 respuestas")
            return
        if sum(1 for a in answers if isinstance(a, dict) and a.get("por_defecto") is True) != 1:
            errors.append(f"{where}: exactamente una respuesta 'por_defecto'")
        for k, a in enumerate(answers):
            if not isinstance(a, dict) or not a.get("id") or not a.get("textos"):
                errors.append(f"{where}[{k}]: cada respuesta lleva 'id' y 'textos'")
                continue
            for j, t in enumerate(a["textos"]):
                check_text(f"{where}[{k}].textos[{j}]", t)
                if isinstance(t, dict) and "sin_respuesta" in t:
                    errors.append(f"{where}[{k}].textos[{j}]: 'sin_respuesta' solo en los textos de una plantilla (P1290)")
            if "cerrada_si" in a and a["cerrada_si"] not in TALK_CONDITIONS:
                errors.append(f"{where}[{k}]: 'cerrada_si' con condición desconocida {a['cerrada_si']!r} (P1289)")
            for j, r in enumerate(a.get("replicas") or []):
                if r.get("si") and r["si"] not in TALK_CONDITIONS:
                    errors.append(f"{where}[{k}].replicas[{j}]: condición desconocida {r['si']!r}")
                for t in r.get("textos") or []:
                    check_text(f"{where}[{k}].replicas[{j}]", t)

    codes = set()
    groups_of = {}  # P1289: topic code -> ids of its groups
    answer_texts = {}  # RC3 (P1354): (topic code, group id or None) -> the words of its answer 1
    for i, t in enumerate(doc.get("temas") or []):
        where = f"{rel}.temas[{i}] ({t.get('id')})"
        code = t.get("codigo")
        if not is_int(code) or not 0 <= code <= 10 or code in codes:
            errors.append(f"{where}: 'codigo' 0-10, una vez cada uno")
        codes.add(code)
        check_answers(f"{where}.respuestas", t.get("respuestas"))
        groups = t.get("grupos", [])
        if not isinstance(groups, list) or len(groups) > 16:
            errors.append(f"{where}: 'grupos' es una lista de 16 como mucho (P1289)")
            groups = []
        ids_g = [g.get("id") for g in groups if isinstance(g, dict)]
        if len(ids_g) != len(groups) or any(not g for g in ids_g) or len(set(ids_g)) != len(ids_g):
            errors.append(f"{where}: cada grupo lleva un 'id' propio (P1289)")
        for g in groups:
            if isinstance(g, dict):
                check_answers(f"{where}.grupos[{g.get('id')}].respuestas", g.get("respuestas"))
        groups_of[code] = set(ids_g)
        # RC3: the words of the first answer of each group (None: the topic's own).
        for gid, answers in [(None, t.get("respuestas"))] + [(g.get("id"), g.get("respuestas")) for g in groups if isinstance(g, dict)]:
            if isinstance(answers, list) and answers and isinstance(answers[0], dict):
                answer_texts[(code, gid)] = [x if isinstance(x, str) else x.get("texto") for x in answers[0].get("textos") or []]
        if "contigo" in t:
            if code != 7:
                errors.append(f"{where}: solo el tema 7 lleva 'contigo'")
            check_answers(f"{where}.contigo.respuestas", (t.get("contigo") or {}).get("respuestas"))
    if codes != set(range(11)):
        errors.append(f"{rel}: faltan temas (0-10)")
    ids = set()
    for i, tpl in enumerate(doc.get("plantillas") or []):
        where = f"{rel}.plantillas[{i}] ({tpl.get('id')})"
        if tpl.get("id") in ids:
            errors.append(f"{where}: id repetido")
        ids.add(tpl.get("id"))
        if tpl.get("tema") not in range(11):
            errors.append(f"{where}: 'tema' 0-10")
        if tpl.get("fuente") not in TALK_SOURCES:
            errors.append(f"{where}: fuente desconocida {tpl.get('fuente')!r}")
        own = tpl.get("si")
        if own is not None and own not in TALK_CONDITIONS:
            errors.append(f"{where}: condición desconocida {own!r}")
        texts = tpl.get("textos") or []
        conds = [check_text(f"{where}.textos[{j}]", t, True) for j, t in enumerate(texts)]
        # P1289: the group of answers is one of its topic's; P1290: «sin_respuesta» only with a topic.
        if "grupo_respuesta" in tpl and tpl["grupo_respuesta"] not in groups_of.get(tpl.get("tema"), set()):
            errors.append(f"{where}: 'grupo_respuesta' {tpl['grupo_respuesta']!r} no es un grupo de su tema (P1289)")
        # RC3 (P1354): the 1 of the answers never repeats the template nor gives it a tone it has not:
        # not the gossip's answers to the praise (8a), not «¿Y la vuestra cómo viene?» to 1b and 1e.
        first_words = answer_texts.get((tpl.get("tema"), tpl.get("grupo_respuesta")), [])
        if tpl.get("clave") == "8a" and "¿Quién te lo ha dicho?" in first_words:
            errors.append(f"{where}: el elogio (8a) con las respuestas del chisme (RC3, P1354)")
        if tpl.get("clave") in ("1b", "1e") and "¿Y la vuestra cómo viene?" in first_words:
            errors.append(f"{where}: {tpl.get('clave')} con «¿Y la vuestra cómo viene?» (RC3, P1354)")
        if tpl.get("tema") == 0 and any(isinstance(t, dict) and t.get("sin_respuesta") for t in texts):
            errors.append(f"{where}: 'sin_respuesta' en una plantilla sin tema (P1290)")
        # P925: «primera_vez» only in topics 2, 3, 4, 6, 7 and 10 (10h, Iria), and never on every text.
        firsts = sum(1 for t in texts if isinstance(t, dict) and t.get("primera_vez") is True)
        if firsts and tpl.get("tema") not in (2, 3, 4, 6, 7, 10):
            errors.append(f"{where}: 'primera_vez' solo en los temas 2, 3, 4, 6, 7 y 10 (P925)")
        if firsts and firsts == len(texts):
            errors.append(f"{where}: con 'primera_vez' en todos los textos, la segunda voz no tendría qué decir (P925)")
        # P1153, P1180: «no_a_tu_casa» only in the quejas of «lo que ha pasado» (7h-7l); to the face
        # each case (con queja, sin queja) keeps at least 5 texts (the three common ones count).
        faces = [t for t in texts if isinstance(t, dict) and t.get("no_a_tu_casa") is True]
        if faces and tpl.get("fuente") != "lo_que_ha_pasado":
            errors.append(f"{where}: 'no_a_tu_casa' solo en las plantillas de «lo que ha pasado» (P1153)")
        if faces:
            for case in ("con_queja", "sin_queja"):
                n = sum(1 for t, c in zip(texts, conds) if c in (None, case) and not (isinstance(t, dict) and t.get("no_a_tu_casa")))
                if n < 5:
                    errors.append(f"{where}: a la cara, {case} necesita al menos 5 textos (P1180), tiene {n}")
        # P457: 6 texts to enter. Counted as Iria counts them (all the texts of the
        # template); the stricter count of conversacion.md §12.2 (without condition,
        # of character or the template's own) only warns.
        # P1464: 10g is one template of the bank split by the step of the theft case (like 1j by
        # the year): its texts count together.
        shared = sum(len(t.get("textos") or []) for t in doc.get("plantillas") or []
                     if isinstance(t, dict) and tpl.get("clave") == "10g" and t.get("clave") == "10g")
        if max(len(texts), shared) < 6:
            errors.append(f"{where}: necesita al menos 6 textos (P457), tiene {len(texts)}")
        # Iria (§12.11): «de_la_casa» splits by who speaks (the house's 6 in the first person;
        # the others, «ajena» and the 4th); it counts as without condition.
        strict = sum(1 for c in conds if c is None or c == own or c in CHARACTER_CONDITIONS or c == "de_la_casa")
        if strict < 6 and tpl.get("clave") != "2b":
            print(f"  aviso: {where}: {strict} textos sin condición (o de carácter o propia); §12.2 pide 6")
    for where, body in texts_to_check:
        for w in _speech_hits(body, SPEECH_ERRORS):
            errors.append(f"{where}: palabra de la guía de habla §3.8 (error) «{w}»: {body!r}")
        if re.search(r"(?<![a-zñáéíóú])mas(?![a-zñáéíóú])", body.lower()):
            print(f"  aviso: {where}: «mas» sin tilde: {body!r}")
        for w in _speech_hits(body, [x for x in SPEECH_WARNINGS if x != "mas"]):
            print(f"  aviso: {where}: palabra de la guía §3.8 (aviso) «{w}»: {body!r}")


PRESTIGE_PARAMETERS = {
    "prestigio_inicial": ("prestigio", 0, 100, "int"), "prestigio_casa_bien": ("prestigio", 0, 20, "int"),
    "prestigio_casa_mal": ("prestigio", 0, 20, "int"), "mandar_min": ("prestigio", 0, 100, "int"),
    "mandar_max": ("prestigio", 0, 100, "int"), "mandar_razon_fuerte": ("prestigio", 0, 100, "int"),
    "imponer_min": ("prestigio", 0, 100, "int"), "imponer_max": ("prestigio", 0, 100, "int"),
    "rango_te_escuchan": ("confianza", 0, 100, "int"), "rango_te_siguen": ("confianza", 0, 100, "int"),
    "rango_mandas": ("confianza", 0, 100, "int"), "confianza_casa_bien": ("confianza", 0, 20, "int"),
    "confianza_casa_mal": ("confianza", 0, 20, "int"), "confianza_mandar": ("confianza", 0, 50, "int"),
    "confianza_imponer": ("confianza", 0, 50, "int"), "estaciones_voz_rival": ("estaciones", 1, 12, "int"),
    "encargos_casa_cargada": ("encargos", 1, 100, "int"),
    "confianza_mandar_parientes": ("porcentaje", 0, 100, "int"), "voz_rival_rencor": ("confianza", 0, 100, "int"),
    "techo_pasivo": ("prestigio", 0, 100, "int"),
    # E2e (P671, modos-de-juego §4.10.2 bis): causes 11, 15 and 16.
    "reservas_casa": ("prestigio", 0, 20, "int"), "reservas_margen": ("prestigio", 0, 20, "int"),
    "reservas_tope": ("prestigio", 0, 100, "int"), "acaparar": ("prestigio", 0, 50, "int"),
    "acaparar_dias": ("dias", 7, 91, "int"), "acaparar_tope": ("prestigio", 0, 100, "int"),
    "hambre_evitable": ("prestigio", 0, 100, "int"), "invierno_sin_prever": ("prestigio", 0, 100, "int"),
    # Calidad 0082 e (P1348-P1350): passive trust cap, goals of the year and concord.
    "techo_pasivo_confianza": ("confianza", 50, 64, "int"), "meta_prestigio": ("prestigio", 0, 20, "int"),
    "meta_confianza": ("confianza", 0, 10, "int"), "metas_ofrecidas": ("metas", 1, 3, "int"),
    "meta_mes_techo": ("mes", 1, 12, "int"), "meta_mes_siega": ("mes", 1, 12, "int"),
    "meta_lena_dias": ("dias", 1, 730, "int"), "meta_reserva_dias": ("dias", 1, 365, "int"),
    "meta_ganado_pct": ("porcentaje", 1, 200, "int"), "meta_saber_nivel": ("nivel", 1, 10, "int"),
    "meta_saber_edad_min": ("anios", 0, 100, "int"), "meta_saber_edad_max": ("anios", 0, 100, "int"),
    "concordia_pleito": ("puntos", 0, 20, "int"), "concordia_aviso": ("puntos", 0, 20, "int"),
    "concordia_deuda": ("puntos", 0, 20, "int"), "concordia_hambre": ("puntos", 0, 20, "int"),
    "concordia_confianza_baja": ("confianza", 0, 100, "int"), "concordia_puntos_baja": ("puntos", 0, 20, "int"),
    "concordia_confianza_muy_baja": ("confianza", 0, 100, "int"), "concordia_puntos_muy_baja": ("puntos", 0, 20, "int"),
    "concordia_tensa": ("puntos", 1, 50, "int"), "concordia_mala": ("puntos", 1, 50, "int"),
}


def check_prestige(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::prestige_from_json (sim/src/prestige.cpp), file mando.json (ADR 0062)."""
    seen: dict = {}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        if rec.get("tipo") != "parametro":
            errors.append(f"{where}: 'tipo' debe ser 'parametro'")
            continue
        check_named_parameters(rel, where, rec, PRESTIGE_PARAMETERS, seen, errors)
    for rid in PRESTIGE_PARAMETERS:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    if len(seen) == len(PRESTIGE_PARAMETERS):
        if seen["mandar_min"] > seen["mandar_max"]:
            errors.append(f"{rel}: mandar_min no puede ser mayor que mandar_max")
        if seen["imponer_min"] > seen["imponer_max"]:
            errors.append(f"{rel}: imponer_min no puede ser mayor que imponer_max")
        if seen["meta_saber_edad_min"] > seen["meta_saber_edad_max"]:
            errors.append(f"{rel}: meta_saber_edad_min no puede ser mayor que meta_saber_edad_max")
        if seen["concordia_confianza_muy_baja"] > seen["concordia_confianza_baja"]:
            errors.append(f"{rel}: concordia_confianza_muy_baja no puede ser mayor que concordia_confianza_baja")
        if seen["concordia_tensa"] >= seen["concordia_mala"]:
            errors.append(f"{rel}: concordia_tensa debe ser menor que concordia_mala")
        if not seen["rango_te_escuchan"] < seen["rango_te_siguen"] < seen["rango_mandas"]:
            errors.append(f"{rel}: los umbrales de rango deben subir (te_escuchan < te_siguen < mandas)")

ARRIVAL_PARAMETERS = {
    # id: (unidad, mínimo, máximo, tipo) — twin of kArrivalParameters in sim/src/arrivals.cpp (ADR 0091)
    "llegada_salida_base": ("proporcion", 0, 1, "num"), "llegada_empuje_hambre": ("factor", 1, 10, "num"),
    "llegada_empuje_arruinada": ("factor", 1, 10, "num"), "llegada_pleito_base": ("proporcion", 0, 1, "num"),
    "llegada_pleito_sangre": ("proporcion", 0, 1, "num"), "llegada_cuota_parentesco": ("proporcion", 0, 1, "num"),
    "llegada_cuota_min": ("proporcion", 0, 1, "num"), "llegada_cuota_max": ("proporcion", 0, 1, "num"),
    "llegada_cuota_fama_alta": ("factor", 0, 5, "num"), "llegada_cuota_fama_baja": ("factor", 0, 5, "num"),
    "llegada_cuota_comida_escasez": ("factor", 0, 5, "num"), "llegada_cuota_comida_poco": ("factor", 0, 5, "num"),
    "llegada_cuota_comida_justo": ("factor", 0, 5, "num"), "llegada_cuota_comida_bien": ("factor", 0, 5, "num"),
    "llegada_cuota_comida_sobra": ("factor", 0, 5, "num"), "llegada_cuota_concordia_buena": ("factor", 0, 5, "num"),
    "llegada_cuota_concordia_tensa": ("factor", 0, 5, "num"), "llegada_cuota_concordia_mala": ("factor", 0, 5, "num"),
    "llegada_cuota_robo_nuestro": ("factor", 0, 1, "num"), "llegada_cuota_robo_nuestro_dias": ("dias", 1, 3650, "int"),
    "llegada_arruinada_dias": ("dias", 1, 3650, "int"), "llegada_tope_anio": ("peticiones", 1, 12, "int"),
    "llegada_casa_anios": ("anios", 0, 50, "int"), "llegada_votar_min_dias": ("dias", 0, 90, "int"),
    "llegada_escasez_dias": ("dias", 1, 365, "int"), "llegada_pariente_suma": ("generaciones", 1, 8, "int"),
    "llegada_parentesco_edad": ("anios", 16, 80, "int"), "llegada_sola_edad_min": ("anios", 16, 60, "int"),
    "llegada_sola_edad_max": ("anios", 16, 80, "int"), "llegada_pleito_hombre": ("proporcion", 0, 1, "num"),
    "llegada_pareja_edad_min": ("anios", 16, 60, "int"), "llegada_pareja_edad_max": ("anios", 16, 60, "int"),
    "llegada_pareja_diferencia_max": ("anios", 0, 30, "int"), "llegada_madre_edad_min": ("anios", 16, 60, "int"),
    "llegada_madre_edad_max": ("anios", 16, 60, "int"), "llegada_casa_edad_min": ("anios", 16, 60, "int"),
    "llegada_casa_edad_max": ("anios", 16, 60, "int"), "llegada_viejo_edad_min": ("anios", 40, 90, "int"),
    "llegada_viejo_edad_max": ("anios", 40, 90, "int"), "llegada_crio_edad_max": ("anios", 0, 15, "int"),
    "llegada_madre_hijo_min": ("anios", 16, 30, "int"), "acoger_escala": ("proporcion", 0, 1, "num"),
    "acoger_puntos_casa": ("puntos", 0, 10, "int"), "acoger_puntos_pariente": ("puntos", 0, 10, "int"),
    "acoger_puntos_brazos": ("puntos", 0, 10, "int"), "acoger_puntos_caracter": ("puntos", 0, 10, "int"),
    "acoger_puntos_causa_hambre": ("puntos", 0, 10, "int"), "acoger_puntos_causa_pleito": ("puntos", 0, 10, "int"),
    "acoger_puntos_recelo": ("puntos", 0, 10, "int"), "acoger_puntos_muchos": ("puntos", 0, 10, "int"),
    "acoger_puntos_despensa_escasez": ("puntos", -10, 10, "int"), "acoger_puntos_despensa_poco": ("puntos", -10, 10, "int"),
    "acoger_puntos_despensa_justo": ("puntos", -10, 10, "int"), "acoger_puntos_despensa_bien": ("puntos", -10, 10, "int"),
    "acoger_puntos_despensa_sobra": ("puntos", -10, 10, "int"), "acoger_brazos_personas": ("personas", 1, 500, "int"),
    "acoger_recelo_umbral": ("recelo", 0, 100, "int"), "acoger_muchos": ("personas", 2, 20, "int"),
    "acoger_reclama_pleito": ("proporcion", 0, 1, "num"), "acoger_recelo": ("recelo", 0, 50, "int"),
    "rechazar_recelo": ("recelo", 0, 50, "int"), "rechazar_recelo_sin_jugador": ("recelo", 0, 50, "int"),
    "acoger_prestigio": ("prestigio", 0, 20, "int"), "rechazar_prestigio": ("prestigio", 0, 20, "int"),
    "acoger_confianza": ("confianza", 0, 20, "int"), "rechazar_confianza": ("confianza", 0, 20, "int"),
    "de_aqui_anios": ("anios", 1, 20, "int"), "de_aqui_edad": ("anios", 0, 18, "int"),
    "vuelta_hambre": ("hambre", 0, 100, "int"), "vuelta_prob": ("proporcion", 0, 1, "num"),
    "vuelta_mes": ("mes", 1, 12, "int"),
    "sitio_comida_dias_max": ("dias", 30, 180, "int"),
}
ARRIVAL_CAUSES = ("hambre", "arruinada", "arruinada_fuego", "pleito", "parentesco", "sin_causa", "huerfano")
ARRIVAL_REASONS = ("casa", "pariente", "despensa", "brazos", "caracter", "causa", "recelo", "muchos")
ARRIVAL_STATES = ("escasez", "poco", "justo", "bien", "sobra")
ARRIVAL_PLACES = ("alto_do_castro", "meira", "xinzo", "montesandeu", "castroloureiro", "castrovite")


def check_arrivals(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::arrivals_from_json (sim/src/arrivals.cpp), file llegadas.json (ADR 0091)."""
    seen: dict = {}
    groups: set = set()
    brings: set = set()
    places: set = set()
    phrases: set = set()
    motive_seen = False
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, ARRIVAL_PARAMETERS, seen, errors)
        elif kind == "grupo":
            cause = rec.get("causa")
            if cause not in ARRIVAL_CAUSES or cause in ("arruinada_fuego", "huerfano"):
                errors.append(f"{where}: 'causa' de un grupo desconocida")
                continue
            if cause in groups:
                errors.append(f"{where}: causa repetida")
            groups.add(cause)
            values = [rec.get(k) for k in ("sola", "pareja", "madre", "casa")]
            if not all(is_int(v) and 0 <= v <= 100 for v in values):
                errors.append(f"{where}: 'sola', 'pareja', 'madre' y 'casa' deben ser enteros de 0 a 100")
            elif sum(values) != 100:
                errors.append(f"{where}: los grupos deben sumar 100")
        elif kind == "motivo_registro":
            # P1741, twin of the "motivo_registro" record of arrivals_from_json.
            if motive_seen:
                errors.append(f"{where}: motivos repetidos")
            motive_seen = True
            weights = [rec.get(k) for k in ("busca", "viuda", "hermanos", "nadie", "pareja")]
            if not all(is_int(v) and 0 <= v <= 100 for v in weights):
                errors.append(f"{where}: 'busca', 'viuda', 'hermanos', 'nadie' y 'pareja' deben ser enteros de 0 a 100")
            elif weights[0] == 0:
                errors.append(f"{where}: 'busca' debe pesar")
            ages = [rec.get(k) for k in ("viuda_edad_min", "hermanos_edad_min", "hermanos_edad_max", "nadie_edad_min")]
            if not all(is_int(v) and 16 <= v <= 80 for v in ages):
                errors.append(f"{where}: las edades de los motivos deben ser enteros de 16 a 80")
            elif ages[1] > ages[2]:
                errors.append(f"{where}: hermanos_edad_min no puede ser mayor que hermanos_edad_max")
        elif kind == "trae":
            cause = rec.get("causa")
            if cause not in ARRIVAL_CAUSES or cause == "arruinada_fuego":
                errors.append(f"{where}: 'causa' desconocida")
                continue
            if cause in brings:
                errors.append(f"{where}: causa repetida")
            brings.add(cause)
            if not is_int(rec.get("dias_comida")) or not 0 <= rec["dias_comida"] <= 365:
                errors.append(f"{where}: 'dias_comida' debe ser un entero de 0 a 365")
        elif kind == "lugar":
            v = rec.get("vecino")
            if v not in ARRIVAL_PLACES:
                errors.append(f"{where}: 'vecino' debe ser un castro que pueda mandar gente")
                continue
            if v in places:
                errors.append(f"{where}: vecino repetido")
            places.add(v)
            for k in ("de_donde", "a_donde"):
                if not isinstance(rec.get(k), str) or not rec[k].strip():
                    errors.append(f"{where}: falta '{k}'")
        elif kind == "razon":
            r = rec.get("razon")
            if r not in ARRIVAL_REASONS:
                errors.append(f"{where}: 'razon' desconocida")
                continue
            if rec.get("signo") not in (1, -1) or isinstance(rec.get("signo"), bool):
                errors.append(f"{where}: 'signo' debe ser 1 o -1")
                continue
            which = rec.get("cual")
            if which is not None and (r != "despensa" or which not in ARRIVAL_STATES):
                errors.append(f"{where}: 'cual' solo para los estados de la despensa")
            if not isinstance(rec.get("texto"), str) or not rec["texto"].strip():
                errors.append(f"{where}: falta 'texto'")
            phrases.add((r, which, rec.get("signo")))
        else:
            errors.append(f"{where}: 'tipo' desconocido")
    for rid in ARRIVAL_PARAMETERS:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    for c in ("hambre", "arruinada", "pleito", "parentesco", "sin_causa"):
        if c not in groups:
            errors.append(f"{rel}: faltan los grupos de {c}")
        if c not in brings:
            errors.append(f"{rel}: falta lo que trae {c}")
    if "huerfano" not in brings:
        errors.append(f"{rel}: falta lo que trae un huérfano")
    if not motive_seen:
        errors.append(f"{rel}: falta llegada_motivo_registro (P1741)")
    for v in ARRIVAL_PLACES:
        if v not in places:
            errors.append(f"{rel}: faltan las palabras de {v}")
    def has(r, which, sign):
        return (r, which, sign) in phrases or (r, None, sign) in phrases
    for r, sign in (("casa", 1), ("pariente", 1), ("brazos", 1), ("recelo", -1), ("muchos", -1),
                    ("caracter", 1), ("caracter", -1), ("causa", 1), ("causa", -1)):
        if not has(r, None, sign):
            errors.append(f"{rel}: falta la frase de la razón {r} ({sign:+d})")
    if len(seen) == len(ARRIVAL_PARAMETERS):
        for st in ARRIVAL_STATES:
            points = seen[f"acoger_puntos_despensa_{st}"]
            if points != 0 and not has("despensa", st, 1 if points > 0 else -1):
                errors.append(f"{rel}: falta la frase de la despensa «{st}»")
        if seen["llegada_cuota_min"] > seen["llegada_cuota_max"]:
            errors.append(f"{rel}: llegada_cuota_min no puede ser mayor que llegada_cuota_max")
        for a, b in (("llegada_sola_edad_min", "llegada_sola_edad_max"), ("llegada_pareja_edad_min", "llegada_pareja_edad_max"),
                     ("llegada_madre_edad_min", "llegada_madre_edad_max"), ("llegada_casa_edad_min", "llegada_casa_edad_max"),
                     ("llegada_viejo_edad_min", "llegada_viejo_edad_max")):
            if seen[a] > seen[b]:
                errors.append(f"{rel}: {a} no puede ser mayor que {b}")
        for a in ("llegada_pareja_edad_min", "llegada_madre_edad_min", "llegada_casa_edad_min"):
            if seen[a] < seen["llegada_madre_hijo_min"]:
                errors.append(f"{rel}: {a} debe ser al menos llegada_madre_hijo_min")


MOUNTAIN_PARAMETERS = {
    # id: (unidad, mínimo, máximo, tipo) — twin of kParameters in sim/src/mountain.cpp (ADR 0075)
    "etapa1_dias": ("dias", 1, 3650, "int"), "etapa2_dias": ("dias", 1, 7300, "int"),
    "etapa3_anios_min": ("anios", 1, 40, "int"), "etapa3_anios_max": ("anios", 1, 40, "int"),
    "acelera_factor": ("proporcion", 0, 1, "num"), "trozo_ha": ("hectareas", 1, 1000, "num"),
    "trozos_max": ("trozos", 1, 6, "int"), "carga_freno": ("cabezas_ha", 0, 10, "num"),
    "carga_freno_cabras": ("cabezas_ha", 0, 10, "num"), "carga_vecino": ("cabezas_ha", 0, 10, "num"),
    "rozadores": ("personas", 1, 8, "int"), "rozar_edad_min": ("anios", 6, 40, "int"),
    "rozar_edad_max": ("anios", 30, 100, "int"),
    "jornadas_ha_1": ("jornadas", 0, 500, "num"), "jornadas_ha_2": ("jornadas", 0, 500, "num"),
    "jornadas_ha_3": ("jornadas", 0, 500, "num"), "jornadas_ha_4": ("jornadas", 0, 500, "num"),
    "cosecha_etapa1": ("proporcion", 0, 1, "num"),
    "pasto_etapa_0": ("proporcion", 0, 2, "num"), "pasto_etapa_1": ("proporcion", 0, 2, "num"),
    "pasto_etapa_2": ("proporcion", 0, 2, "num"), "pasto_etapa_3": ("proporcion", 0, 2, "num"),
    "pasto_castro_min": ("proporcion", 0, 2, "num"), "pasto_castro_max": ("proporcion", 0, 2, "num"),
    "senda_abierta_dias": ("dias", 1, 31, "int"), "senda_tapada_dias": ("dias", 31, 3650, "int"),
    "senda_cerrada_dias": ("dias", 31, 7300, "int"), "senda_bosque_factor": ("proporcion", 1, 5, "num"),
    "senda_factor_estrecha": ("proporcion", 1, 5, "num"), "senda_factor_tapada": ("proporcion", 1, 5, "num"),
    "senda_factor_cerrada": ("proporcion", 1, 5, "num"),
    # M1b, the burn (monte.md §10.6-§10.7)
    "quema_mes_desde": ("mes", 1, 12, "int"), "quema_mes_hasta": ("mes", 1, 12, "int"),
    "dias_secos_min": ("dias", 0, 30, "int"), "sequia_dias": ("dias", 1, 60, "int"),
    "gente_min": ("personas", 1, 12, "int"), "gente_buena": ("personas", 1, 12, "int"),
    "gente_max": ("personas", 1, 12, "int"), "gente_casa": ("personas", 1, 12, "int"),
    "pasto_quemado": ("proporcion", 1, 3, "num"), "pasto_desde_dia": ("dias", 0, 120, "int"),
    "pasto_hasta_mes": ("mes", 1, 12, "int"), "pasto_hasta_dia": ("dia", 1, 31, "int"),
    "caza_factor": ("proporcion", 0, 1, "num"), "caza_dias": ("dias", 0, 365, "int"),
    "campo_monte_reabrir": ("proporcion", 0, 1, "num"), "suelo_quemas": ("quemas", 2, 3, "int"),
    "suelo_dias": ("dias", 1, 7300, "int"), "suelo_perdida": ("proporcion", 0, 1, "num"),
    "suelo_tope": ("proporcion", 0, 1, "num"), "costumbre_anios_min": ("anios", 1, 40, "int"),
    "vecino_quema_prob": ("proporcion", 0, 1, "num"), "senda_jornadas_10min": ("jornadas", 0, 50, "num"),
    "rozadores_orden": ("personas", 1, 8, "int"),
    # M1c, the fire that escapes (monte.md §10.6-§10.7)
    "escape_base": ("proporcion", 0, 1, "num"),
    "escape_combustible_0": ("factor", 0, 5, "num"), "escape_combustible_1": ("factor", 0, 5, "num"),
    "escape_combustible_2": ("factor", 0, 5, "num"), "escape_combustible_3": ("factor", 0, 5, "num"),
    "escape_bosque": ("factor", 0, 5, "num"), "escape_tejado": ("factor", 0, 5, "num"),
    "escape_vecino": ("factor", 0, 5, "num"), "escape_viento": ("factor", 1, 10, "num"),
    "escape_sequia": ("factor", 1, 10, "num"), "escape_poca_gente": ("factor", 1, 10, "num"),
    "escape_mucha_gente": ("factor", 0, 1, "num"), "escape_sin_cortafuegos": ("factor", 1, 10, "num"),
    "escape_segunda_vuelta": ("factor", 0, 1, "num"), "escape_por_rio": ("factor", 0, 1, "num"),
    "gente_poca": ("personas", 1, 12, "int"),
    "siembra_perdida_min": ("proporcion", 0, 1, "num"), "siembra_perdida_max": ("proporcion", 0, 1, "num"),
    "bosque_lena_perdida": ("proporcion", 0, 1, "num"),
    "prestigio_escape": ("puntos", -100, 0, "int"), "confianza_escape": ("puntos", -100, 0, "int"),
    "peso_campo_sembrado": ("peso", 1, 4, "int"), "peso_campo": ("peso", 1, 4, "int"),
    "peso_tejado": ("peso", 1, 4, "int"), "peso_vecino_monte": ("peso", 1, 4, "int"),
    "peso_vecino_campo": ("peso", 1, 4, "int"),
}
MOUNTAIN_MONTH_DAYS = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
MOUNTAIN_SPECIES = ["vacuno", "ovino", "caprino", "porcino", "caballo"]  # twin of mountain_code::kSpeciesIds


def check_mountain(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::mountain_from_json (sim/src/mountain.cpp), file monte.json (ADR 0075)."""
    seen: dict = {}
    species: set = set()
    months = names = False
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, MOUNTAIN_PARAMETERS, seen, errors)
        elif kind == "meses":
            if rec.get("id") != "meses_rozar" or months:
                errors.append(f"{where}: un solo registro 'meses', meses_rozar")
            months = True
            m = rec.get("meses")
            if not isinstance(m, list) or not m or not all(is_int(x) and 1 <= x <= 12 for x in m):
                errors.append(f"{where}: 'meses' debe ser una lista de meses 1-12")
        elif kind == "especie_monte":
            if rec.get("id") not in MOUNTAIN_SPECIES or rec.get("id") in species:
                errors.append(f"{where}: especie desconocida o repetida")
            species.add(rec.get("id"))
            if not all(is_number(rec.get(k)) and 0 <= rec.get(k) <= 5 for k in ("cabeza", "freno")):
                errors.append(f"{where}: 'cabeza' y 'freno' deben ser números 0-5")
        elif kind == "nombres_trozo":
            if rec.get("id") != "nombres_trozo" or names:
                errors.append(f"{where}: un solo registro 'nombres_trozo'")
            names = True
            for key, n in (("dos", 2), ("tres", 3), ("muchos", 6)):
                v = rec.get(key)
                if not isinstance(v, list) or len(v) != n or not all(isinstance(s, str) and 0 < len(s) <= 64 for s in v):
                    errors.append(f"{where}: '{key}' debe tener {n} nombres")
        else:
            errors.append(f"{where}: tipo desconocido")
    for pid in MOUNTAIN_PARAMETERS:
        if pid not in seen:
            errors.append(f"{rel}: falta el parámetro {pid}")
    for sp in MOUNTAIN_SPECIES:
        if sp not in species:
            errors.append(f"{rel}: falta la especie {sp}")
    if not months:
        errors.append(f"{rel}: falta meses_rozar")
    if not names:
        errors.append(f"{rel}: falta nombres_trozo")
    if len(seen) == len(MOUNTAIN_PARAMETERS):
        if seen["etapa1_dias"] >= seen["etapa2_dias"]:
            errors.append(f"{rel}: etapa1_dias debe ser menor que etapa2_dias")
        if seen["etapa3_anios_min"] > seen["etapa3_anios_max"]:
            errors.append(f"{rel}: etapa3_anios_min no puede ser mayor que etapa3_anios_max")
        if seen["etapa3_anios_min"] * 365 <= seen["etapa2_dias"]:
            errors.append(f"{rel}: la etapa 3 debe llegar después de la 2")
        if seen["acelera_factor"] <= 0:
            errors.append(f"{rel}: acelera_factor debe ser mayor que 0")
        if seen["rozar_edad_min"] > seen["rozar_edad_max"]:
            errors.append(f"{rel}: rozar_edad_min no puede ser mayor que rozar_edad_max")
        if seen["quema_mes_desde"] > seen["quema_mes_hasta"]:
            errors.append(f"{rel}: quema_mes_desde no puede ser mayor que quema_mes_hasta")
        if not seen["gente_min"] <= seen["gente_buena"] <= seen["gente_max"]:
            errors.append(f"{rel}: debe ser gente_min <= gente_buena <= gente_max")
        if seen["gente_casa"] > seen["gente_max"] or seen["gente_casa"] < seen["gente_min"]:
            errors.append(f"{rel}: gente_casa debe estar entre gente_min y gente_max")
        if seen["dias_secos_min"] >= seen["sequia_dias"]:
            errors.append(f"{rel}: dias_secos_min debe ser menor que sequia_dias")
        if seen["pasto_hasta_dia"] > MOUNTAIN_MONTH_DAYS[seen["pasto_hasta_mes"] - 1]:
            errors.append(f"{rel}: pasto_hasta_dia no cabe en su mes")
        if seen["suelo_perdida"] > seen["suelo_tope"]:
            errors.append(f"{rel}: suelo_perdida no puede pasar de suelo_tope")
        if seen["siembra_perdida_min"] > seen["siembra_perdida_max"]:
            errors.append(f"{rel}: siembra_perdida_min no puede pasar de siembra_perdida_max")
        if not seen["gente_min"] <= seen["gente_poca"] <= seen["gente_buena"]:
            errors.append(f"{rel}: gente_poca debe estar entre gente_min y gente_buena")
        if seen["pasto_castro_min"] > seen["pasto_castro_max"]:
            errors.append(f"{rel}: pasto_castro_min no puede ser mayor que pasto_castro_max")
        if seen["senda_tapada_dias"] >= seen["senda_cerrada_dias"]:
            errors.append(f"{rel}: senda_tapada_dias debe ser menor que senda_cerrada_dias")
        if not seen["senda_factor_estrecha"] <= seen["senda_factor_tapada"] <= seen["senda_factor_cerrada"]:
            errors.append(f"{rel}: los senda_factor_* deben subir")
        if seen["carga_freno_cabras"] > seen["carga_freno"]:
            errors.append(f"{rel}: carga_freno_cabras no puede ser mayor que carga_freno")


# ADR 0063 (C1 + G1), stage 1. Twins of conflict_data.hpp / conflict_data.cpp.
NEIGHBOUR_IDS = ["alto_do_castro", "meira", "xinzo", "montesandeu", "castroloureiro", "castrovite",
                 "fuera_costa", "fuera_norte", "fuera_sur", "fuera_monte"]
CONFLICT_CAUSE_IDS = ["ganado_ajeno", "lindes", "trabajo", "injurias", "parejas", "herencia", "caza_lena_pesca",
                      "fuego", "robo", "venganza"]
CONFLICT_TRIGGER_IDS = {"pastoreo_sembrado", "campos_mismo_sitio", "obra_eludida", "fiesta", "cortejo", "herencia",
                        "zona_ajena", "quema_escapada", "robo_vecino", "conflicto_previo"}
CONFLICT_OUTCOME_IDS = ["apagarse", "arreglo", "compensacion", "juramento", "apartar", "pelea", "ruptura", "se_va",
                        "desafio", "zanjado", "recuperado"]
CONFLICT_FACTOR_IDS = ["parentesco", "testigos", "sin_testigos", "regalo", "fuerza_queja", "fuerza_ambas", "hambre",
                       "reincidencia", "reincidencia_tercera", "audaz", "prudente", "invierno_lejos", "hablado",
                       "robaban", "robaban_tarde", "prueba", "mintieron"]
STANCE_IDS = ["tranquilos", "atentos", "en_peligro", "cercados"]
ROLE_IDS = ["los_que_salen", "puerta", "vigias", "guarda_ganado", "refugio", "cura", "aviso", "encabeza"]
WOUND_IDS = ["golpe", "corte", "pinchazo"]
SEQUEL_IDS = ["cojera", "mano_torpe", "pecho_flojo", "cicatriz"]  # stage 4b (P666, P773)
SCALES = ("A", "B", "C")

NEIGHBOUR_PARAMETERS = {
    "hambre_umbral": ("hambre", 0, 100, "int"),
    "hambre_variacion": ("hambre", 0, 100, "int"),
    "robo_anio_emparentado": ("robos_anio", 0, 20, "num"),
    "robo_anio_comarca": ("robos_anio", 0, 20, "num"),
    "robo_anio_comarca_tope": ("robos_anio", 0, 20, "num"),
    "robo_anio_fuera": ("robos_anio", 0, 20, "num"),
    "robo_hambre": ("multiplicador", 0, 5, "num"),
    "robo_cuentas": ("multiplicador", 0, 5, "num"),
    "robo_estacion": ("multiplicador", 0, 5, "num"),
    "robo_parentesco": ("multiplicador", 0, 5, "num"),
    "parentesco_alto": ("parentesco", 0, 100, "int"),
    "robo_fama_alta": ("multiplicador", 0, 5, "num"),
    "fama_alta": ("fama", 0, 100, "int"),
    "robo_fama_baja": ("multiplicador", 0, 5, "num"),
    "fama_baja": ("fama", 0, 100, "int"),
    "robo_regalo": ("multiplicador", 0, 5, "num"),
    "robo_convite": ("multiplicador", 0, 5, "num"),
    "robo_regalo_pequeno": ("multiplicador", 0, 5, "num"),
    "robo_regalo_grande": ("multiplicador", 0, 5, "num"),
    "robo_dias_entre": ("dias", 0, 3650, "int"),
    "fama_inicial": ("fama", 0, 100, "int"),
    "fama_subir": ("fama", 0, 100, "int"),
    "fama_bajar": ("fama", 0, 100, "int"),
    "fama_vuelta_mes": ("fama", 0, 100, "int"),
    "parentesco_boda": ("parentesco", 0, 100, "int"),
    "parentesco_olvido_anios": ("anios", 0, 100, "int"),
    "boda_anio": ("bodas_anio", 0, 20, "num"),
    "boda_recelo_max": ("recelo", 0, 100, "int"),
    # CF18 (conflictos.md §18, ADR 0094): the weddings with the neighbours of records.
    "boda_fuera_anio": ("bodas_anio", 0, 1, "num"),
    "boda_fuera_espera_anios": ("anios", 0, 10, "int"),
    "boda_fuera_edad_max_mujer": ("anios", 18, 60, "int"),
    "boda_fuera_edad_max_hombre": ("anios", 18, 70, "int"),
    "boda_entre_vecinos_anio": ("bodas_anio", 0, 1, "num"),
    "lazo_edad_max": ("anios", 18, 100, "int"),
    "banquete_boda": ("multiplicador", 1, 5, "num"),
    "banquete_boda_dias": ("dias", 0, 3650, "int"),
    "conflictos_abiertos_max": ("conflictos", 1, 10, "int"),
    "tamano_hambre_anio": ("parte", 0, 1, "num"),
    "hambre_anio_normal": ("hambre", 0, 100, "int"),
    "hambre_anio_escaso": ("hambre", 0, 100, "int"),
    "hambre_anio_malo": ("hambre", 0, 100, "int"),
    "hambre_primavera": ("hambre", 0, 100, "int"),
    "hambre_siega": ("hambre", 0, 100, "int"),
    "robo_entre_vecinos": ("robos_anio", 0, 20, "num"),
}

CONFLICT_PARAMETERS = {
    "objetivo_anio_a": ("conflictos_anio", 0, 20, "num"),
    "objetivo_anio_b": ("conflictos_anio", 0, 20, "num"),
    "objetivo_anio_c": ("conflictos_anio", 0, 20, "num"),
    "m1_dias_min": ("dias", 0, 3650, "int"),
    "m1_dias_max": ("dias", 0, 3650, "int"),
    "m2_dias_min": ("dias", 0, 3650, "int"),
    "m2_dias_max": ("dias", 0, 3650, "int"),
    "m3_dias_min": ("dias", 0, 3650, "int"),
    "m3_dias_max": ("dias", 0, 3650, "int"),
    "olvido_leve_anios_min": ("anios", 0, 100, "int"),
    "olvido_leve_anios_max": ("anios", 0, 100, "int"),
    "olvido_grave_anios_min": ("anios", 0, 100, "int"),
    "olvido_grave_anios_max": ("anios", 0, 100, "int"),
    "reincidencia_anios": ("anios", 0, 100, "int"),
    "mediar_te_oyen": ("multiplicador", 0, 5, "num"),
    "mediar_te_escuchan": ("multiplicador", 0, 5, "num"),
    "mediar_te_siguen": ("multiplicador", 0, 5, "num"),
    "mediar_mandas": ("multiplicador", 0, 5, "num"),
    "mediar_pelea": ("multiplicador", 0, 5, "num"),
    "mediar_prestigio_bien": ("prestigio", 0, 100, "int"),
    "mediar_prestigio_mal": ("prestigio", 0, 100, "int"),
    "razon_confianza_min": ("confianza", 0, 100, "int"),
    "razon_confianza_max": ("confianza", 0, 100, "int"),
    "razon_confianza_testigos": ("confianza", 0, 100, "int"),
    "razon_error_prestigio": ("prestigio", 0, 100, "int"),
    "razon_queja_compensacion": ("multiplicador", 0, 5, "num"),
    "razon_senalada_arreglo": ("multiplicador", 0, 5, "num"),
    "razon_senalada_compensacion": ("multiplicador", 0, 5, "num"),
    "zanjar_precio_leve": ("prestigio", 0, 100, "int"),
    "zanjar_precio_medio": ("prestigio", 0, 100, "int"),
    "zanjar_precio_grave": ("prestigio", 0, 100, "int"),
    "zanjar_precio_vida": ("prestigio", 0, 100, "int"),
    "zanjar_confianza_acata": ("confianza", 0, 100, "int"),
    "zanjar_confianza_dificil": ("confianza", 0, 100, "int"),
    "zanjar_negativa_media": ("parte", 0, 1, "num"),
    "zanjar_negativa_dificil": ("parte", 0, 1, "num"),
    "zanjar_confianza_negativa": ("confianza", 0, 100, "int"),
    "zanjar_paga_si_niega": ("parte", 0, 1, "num"),
    "convidar_prestigio_min": ("prestigio", 0, 100, "int"),
    "convidar_prestigio_max": ("prestigio", 0, 100, "int"),
    "muerto_orden_prestigio": ("prestigio", 0, 100, "int"),
    "asamblea_parte_postura": ("postura", 0, 1, "num"),
    "asamblea_pariente_postura": ("postura", 0, 1, "num"),
    "asamblea_parte_confianza": ("factor", 0, 1, "num"),
    "asamblea_parte_arrastre": ("factor", 0, 1, "num"),
    "venganza_mes": ("parte", 0, 1, "num"),
    "venganza_fuerte": ("multiplicador", 0, 5, "num"),
    "venganza_mediacion": ("multiplicador", 0, 5, "num"),
    "irse_plazo_dias": ("dias", 0, 3650, "int"),
    "vecino_media_prob": ("parte", 0, 1, "num"),
    "vecino_media_mult": ("multiplicador", 0, 5, "num"),
    "vecino_media_recelo_max": ("recelo", 0, 100, "int"),
    "hambre_frecuencia": ("multiplicador", 0, 5, "num"),
    "herido_edad_min": ("anios", 0, 100, "int"),
    "herido_edad_max": ("anios", 0, 100, "int"),
    "muertes_violentas_permil": ("por_mil_anio", 0, 10, "num"),
    "devolucion_pelea": ("parte", 0, 1, "num"),
    "compensacion_robo_menores": ("cabezas", 0, 10, "int"),
    "regalo_mediador_dias": ("dias", 0, 30, "int"),
    "hambre_robado": ("hambre", 0, 100, "int"),
    "venganza_pago_menores": ("cabezas", 0, 10, "int"),
    "queja_leve_base": ("parte", 0, 1, "num"),
    "queja_leve_audacia": ("parte", 0, 1, "num"),
    "pastor_nino_edad": ("anios", 0, 100, "int"),
    "ganado_ajeno_prob": ("parte", 0, 1, "num"),
    "ganado_ajeno_nino": ("multiplicador", 0, 10, "num"),
    "ganado_ajeno_linde": ("parte", 0, 1, "num"),
    "dano_ganado_dias": ("dias", 0, 365, "int"),
    "lindes_prob": ("parte", 0, 1, "num"),
    "lindes_vecino_prob": ("parte", 0, 1, "num"),
    "deslinde_anios": ("anios", 0, 100, "int"),
    "trabajo_parte_min": ("parte", 0, 1, "num"),
    "trabajo_prob": ("parte", 0, 1, "num"),
    "injurias_fiesta_prob": ("parte", 0, 1, "num"),
    "herencia_prob": ("parte", 0, 1, "num"),
    "lena_exceso": ("multiplicador", 0, 10, "num"),
    "lena_prob": ("parte", 0, 1, "num"),
    "caza_vecino_prob": ("parte", 0, 1, "num"),
    "regalo_leve_dias": ("dias", 0, 365, "int"),
    "compensacion_2_dias": ("dias", 0, 365, "int"),
    "apartar_dias": ("dias", 1, 3650, "int"),
    "abiertos_castro_max": ("conflictos", 1, 20, "int"),
    # Stage 4a (ADR 0063 §16.3).
    "fama_fuerza": ("multiplicador", 0, 5, "num"),
    "fuerza_ventaja": ("multiplicador", 1, 10, "num"),
    "fuerza_fuerte_a": ("personas", 0, 100, "num"),
    "fuerza_fuerte_bc": ("personas", 0, 1000, "num"),
    "violencia_fondo_hombres": ("parte", 0, 1, "num"),
    "violencia_fondo_resto": ("parte", 0, 1, "num"),
    # QA 1 of 3b (ADR 0063 §18.1, P800-P804).
    "se_va_desde_dias": ("dias", 0, 3650, "int"),
    "se_va_escalera_mult": ("multiplicador", 0, 10, "num"),
    "pelea_par_dias": ("dias", 0, 3650, "int"),
    "injuria_persona_dias": ("dias", 0, 3650, "int"),
    "ganado_ajeno_rearme": ("multiplicador", 0, 1, "num"),
    "ganado_ajeno_rearme_dias": ("dias", 0, 365, "int"),
    "se_va_escalera_anios": ("anios", 0, 50, "int"),
    "se_va_escalera_dias_min": ("dias", 0, 3650, "int"),
    # The leaving announced (ADR 0063 §18.9, P942-P943).
    "se_va_aviso_prob": ("parte", 0, 1, "num"),
    "se_va_aviso_marcha": ("parte", 0, 1, "num"),
    # 0085 §3, la investigación (conflictos.md §17.4–§17.5; P1413–P1417).
    "rastro_seguir": ("parte", 0, 1, "num"),
    "rastro_caza_nivel": ("nivel", 0, 10, "int"),
    "rastro_caza": ("multiplicador", 0, 5, "num"),
    "rastro_lluvia": ("parte", 0, 1, "num"),
    "rastro_roca": ("multiplicador", 0, 1, "num"),
    "testigo_noche_habla": ("parte", 0, 1, "num"),
    "testigo_dias": ("dias", 0, 365, "int"),
    "testigo_dia": ("parte", 0, 1, "num"),
    "testigo_nombre": ("parte", 0, 1, "num"),
    "res_vista_semana": ("parte", 0, 1, "num"),
    "contacto_max": ("multiplicador", 1, 10, "int"),
    "rumor_dias_min": ("dias", 0, 3650, "int"),
    "rumor_dias_max": ("dias", 0, 3650, "int"),
    "rumor_dia": ("parte", 0, 1, "num"),
    "rumor_cierto": ("parte", 0, 1, "num"),
    "preguntar_dias": ("dias", 1, 365, "int"),
    "preguntar_mult": ("multiplicador", 1, 10, "num"),
    "investigacion_dias": ("dias", 30, 3650, "int"),
    "cede_sin_prueba": ("parte", 0, 1, "num"),
    "cede_fuerza_ventaja": ("multiplicador", 1, 10, "num"),
    "cede_fuerza_mult": ("multiplicador", 1, 10, "num"),
    "acusar_niega_recelo": ("recelo", 0, 100, "int"),
    "acusar_falso_peso": ("peso", 1, 4, "int"),
    "acusar_falso_recelo": ("recelo", 0, 100, "int"),
    "acepta_ver_inocente": ("parte", 0, 1, "num"),
    "acepta_ver_culpable": ("parte", 0, 1, "num"),
    "ver_limpio_recelo": ("recelo", -100, 0, "int"),
    "negarse_sospecha": ("peso", 0, 10, "int"),
    "dejarlo_recelo": ("recelo", 0, 100, "int"),
    "sin_jugador_acusar": ("peso", 1, 50, "int"),
    "sin_jugador_dejar_dias": ("dias", 1, 3650, "int"),
    # Tras la primera medida (conflictos.md §17.13; P1429, P1432).
    "acusar_falso_fama": ("fama", 0, 100, "int"),
    "testigo_noche_falla": ("parte", 0, 1, "num"),
    # Tras la QA 1 del robo (ADR 0063 §21.5.4 y §21.5.7, P1443, P1446).
    "preguntar_res": ("parte", 0, 1, "num"),
    "preguntar_limpio": ("parte", 0, 1, "num"),
    "preguntar_limpio_falso": ("parte", 0, 1, "num"),
    "acusar_sin_nada_peso": ("peso", 1, 4, "int"),
    "cede_pronto_dias": ("dias", 0, 365, "int"),
    "cede_pronto": ("parte", 0, 1, "num"),
    "ver_pedir_recelo": ("recelo", 0, 100, "int"),
    "cede_negado_mult": ("multiplicador", 1, 10, "num"),
    "cede_tope": ("parte", 0, 1, "num"),
}

WAR_PARAMETERS = {
    "ladrones_min": ("personas", 0, 50, "int"),
    "ladrones_max": ("personas", 0, 50, "int"),
    "robo_vacas_min": ("cabezas", 0, 50, "int"),
    "robo_vacas_max": ("cabezas", 0, 50, "int"),
    "robo_menores_min": ("cabezas", 0, 50, "int"),
    "robo_menores_max": ("cabezas", 0, 50, "int"),
    "robo_peso_vaca": ("peso", 0, 10, "int"),
    "robo_peso_menor": ("peso", 0, 10, "int"),
    "deteccion_base": ("parte", 0, 1, "num"),
    "deteccion_pastor": ("parte", 0, 1, "num"),
    "deteccion_perro": ("multiplicador", 0, 5, "num"),
    "deteccion_recinto": ("parte", 0, 1, "num"),
    "exito_recinto": ("multiplicador", 0, 5, "num"),
    "oidos_se_llevan": ("parte", 0, 1, "num"),
    "jovenes_parte": ("parte", 0, 1, "num"),
    "alcance_base": ("parte", 0, 1, "num"),
    "alcance_franja": ("parte", 0, 1, "num"),
    "alcance_minutos_punto": ("minutos", 1, 60, "int"),
    "alcance_min": ("parte", 0, 1, "num"),
    "alcance_max": ("parte", 0, 1, "num"),
    "partida_max": ("personas", 0, 50, "int"),
    "salir_ya_min": ("personas", 0, 50, "int"),
    "salir_ya_max": ("personas", 0, 50, "int"),
    "asustar_ventaja": ("multiplicador", 0, 5, "num"),
    "asustar_huyen": ("parte", 0, 1, "num"),
    "hablar_devuelven": ("parte", 0, 1, "num"),
    "asaltos_max": ("asaltos", 1, 10, "int"),
    "sorpresa": ("multiplicador", 0, 5, "num"),
    "caza_divisor": ("niveles", 1, 20, "int"),
    "caza_vecino_min": ("nivel", 0, 10, "int"),
    "caza_vecino_max": ("nivel", 0, 10, "int"),
    "huida_animo": ("parte", 0, 1, "num"),
    "huida_heridos": ("parte", 0, 1, "num"),
    "defensa_prestigio_min": ("prestigio", 0, 100, "int"),
    "defensa_prestigio_max": ("prestigio", 0, 100, "int"),
    "pedir_base_mujer": ("parte", 0, 1, "num"),
    "pedir_base_chico": ("parte", 0, 1, "num"),
    "pedir_base_chica": ("parte", 0, 1, "num"),
    "pedir_tope": ("parte", 0, 1, "num"),
    "pedir_caza_media": ("nivel", 0, 10, "int"),
    "pedir_caza_media_mult": ("multiplicador", 0, 5, "num"),
    "pedir_caza_alta": ("nivel", 0, 10, "int"),
    "pedir_caza_alta_mult": ("multiplicador", 0, 5, "num"),
    "pedir_prestigio_medio": ("prestigio", 0, 100, "int"),
    "pedir_prestigio_medio_mult": ("multiplicador", 0, 5, "num"),
    "pedir_prestigio_alto": ("prestigio", 0, 100, "int"),
    "pedir_prestigio_alto_mult": ("multiplicador", 0, 5, "num"),
    "pedir_casa_agraviada": ("multiplicador", 0, 5, "num"),
    "pedir_pariente": ("multiplicador", 0, 5, "num"),
    "pedir_pariente_generaciones": ("generaciones", 1, 10, "int"),
    "pedir_audaz": ("multiplicador", 0, 5, "num"),
    "pedir_prudente": ("multiplicador", 0, 5, "num"),
    "pedir_edad_min": ("anios", 14, 100, "int"),  # <contenido>: nunca un niño (Iria, E14)
    "pedir_joven_max": ("anios", 0, 100, "int"),
    "pedir_mujer_max": ("anios", 0, 100, "int"),
    "vigias_mayores_edad": ("anios", 14, 120, "int"),
    "pedir_descanso_min": ("descanso", 0, 100, "int"),
    "pedir_criatura_dias": ("dias", 0, 3650, "int"),
    "pedir_repetir_dias": ("dias", 0, 3650, "int"),
    "pedir_sin_jugador": ("parte", 0, 1, "num"),
    "pedir_sin_jugador_caza": ("nivel", 0, 10, "int"),
    "pedir_comentario_dias": ("dias", 0, 3650, "int"),
    "pedir_prestigio_vuelta": ("prestigio", 0, 100, "int"),
    # Stage 4a (ADR 0063 §16.3).
    "alcance_lejos": ("parte", 0, 1, "num"),
    "alcance_lejos_minutos": ("minutos", 1, 1440, "int"),
    "juntar_retraso": ("franjas", 0, 3, "int"),
    "juntar_defecto": ("personas", 2, 50, "int"),
    "peligro_lejos_minutos": ("minutos", 0, 1440, "int"),
    "pelear_minimo": ("multiplicador", 0, 10, "num"),
    "animo_asalto": ("parte", 0, 1, "num"),
    "animo_azar": ("parte", 0, 1, "num"),
    "herida_asalto": ("parte", 0, 1, "num"),
    "herida_asalto_tope": ("multiplicador", 0, 10, "num"),
    "atentos_auto_dias": ("dias", 0, 3650, "int"),
    "infeccion_curar_nivel": ("nivel", 0, 10, "int"),
    "infeccion_curar_mult": ("multiplicador", 0, 1, "num"),
    "muerte_dias_min": ("dias", 1, 365, "int"),
    "muerte_dias_max": ("dias", 1, 365, "int"),
    "muerte_camino": ("parte", 0, 1, "num"),
    "alcance_cerca_minutos": ("minutos", 0, 1440, "int"),
    "alcance_cerca_mult": ("multiplicador", 0, 1, "num"),
    # 0085 §3, el robo según la situación (conflictos.md §17.3.2, P1410).
    "soltar_base": ("parte", 0, 1, "num"),
    "plantarse_fuerza": ("multiplicador", 0, 10, "num"),
    "plantarse_mult": ("multiplicador", 0, 1, "num"),
    "soltar_mucho_vacas": ("cabezas", 1, 50, "int"),
    "soltar_menores_vaca": ("cabezas", 1, 20, "int"),
    "soltar_mucho": ("multiplicador", 0, 1, "num"),
    "soltar_fama_max": ("fama", 0, 100, "int"),
    "soltar_fama": ("multiplicador", 0, 1, "num"),
    "ir_tras_animo": ("multiplicador", 0, 1, "num"),
    "ir_tras_recelo": ("recelo", 0, 100, "int"),
    "ir_tras_alcance": ("parte", 0, 1, "num"),
    # El cercado de noche (conflictos.md §17.3.1, P1411).
    "cercado_vigia": ("parte", 0, 1, "num"),
    "cercado_sin_vigia": ("parte", 0, 1, "num"),
    "cercado_huyen_todo": ("parte", 0, 1, "num"),
    "cercado_huyen_parte": ("parte", 0, 1, "num"),
    "cercado_pelea_fuerza": ("multiplicador", 1, 10, "num"),
    "cercado_pelea_mas": ("multiplicador", 1, 5, "num"),
    "cercado_pelea_gente": ("multiplicador", 0, 1, "num"),
    "cercado_edad_min": ("anios", 10, 30, "int"),
    "cercado_edad_max": ("anios", 30, 90, "int"),
    "cercado_animo": ("multiplicador", 0, 1, "num"),
    # Sin huellas (ADR 0063 §21.5.8, P1447).
    "rastro_alcance": ("multiplicador", 0, 1, "num"),
    "herida_ya": ("multiplicador", 1, 5, "num"),
    # Ir a su castro (conflictos.md §17.3.3, P1412; ADR 0063 §21.22).
    "ir_su_castro_dias": ("dias", 0, 365, "int"),
    "su_castro_choque": ("parte", 0, 1, "num"),
    "su_castro_defensa": ("multiplicador", 1, 5, "num"),
    "su_castro_recelo": ("recelo", 0, 100, "int"),
    "ir_sin_jugador": ("parte", 0, 1, "num"),
    "su_castro_si_audaz": ("multiplicador", 0, 5, "num"),
    "su_castro_si_prudente": ("multiplicador", 0, 5, "num"),
    "su_castro_si_debil": ("multiplicador", 0, 5, "num"),
    # La 804 tras su medida (ADR 0063 §21.24 y §21.27, P1490, P1495).
    "su_castro_acuden": ("parte", 0, 1, "num"),
    "su_castro_confianza_vuelve": ("confianza", 0, 100, "int"),
    "su_castro_confianza_heridos": ("confianza", 0, 100, "int"),
    "su_castro_confianza_fracaso": ("confianza", 0, 100, "int"),
}


def int_between(value, lo, hi) -> bool:
    return is_int(value) and lo <= value <= hi


def number_between(value, lo, hi) -> bool:
    return is_number(value) and lo <= value <= hi


def check_codes(rel, records, tipo, ids, errors) -> list:
    """Records of a kind with dense fixed codes in file order; returns them."""
    found = [r for r in records if isinstance(r, dict) and r.get("tipo") == tipo]
    for n, rec in enumerate(found):
        if rec.get("codigo") != n or n >= len(ids) or rec.get("id") != ids[n]:
            errors.append(f"{rel} ({rec.get('id')}): '{tipo}' con 'codigo' {n} debe ser '{ids[n] if n < len(ids) else '?'}'")
    if len(found) != len(ids):
        errors.append(f"{rel}: se esperan {len(ids)} registros '{tipo}' ({', '.join(ids)})")
    return found


def check_params_of(rel, records, table, errors, kinds) -> dict:
    seen: dict = {}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        if rec.get("tipo") == "parametro":
            check_named_parameters(rel, where, rec, table, seen, errors)
        elif rec.get("tipo") not in kinds:
            errors.append(f"{where}: 'tipo' desconocido")
    for rid in table:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    return seen


def check_neighbours(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::neighbours_from_json (sim/src/conflict_data.cpp), file vecinos.json (ADR 0063)."""
    seen = check_params_of(rel, records, NEIGHBOUR_PARAMETERS, errors, {"vecino", "ruina"})
    sites = ids_in("yacimientos.json")
    for rec in (r for r in records if isinstance(r, dict) and r.get("tipo") in ("vecino", "ruina")):
        where = f"{rel} ({rec.get('id')})"
        for key in ("nombre_mapa", "habla"):
            check_text(where, rec, key, errors)
        if not isinstance(rec.get("rumbo"), str) or not 1 <= len(rec["rumbo"]) <= 3:
            errors.append(f"{where}: 'rumbo' debe ser un rumbo de la rosa (p. ej. SSE)")
        if not int_between(rec.get("distancia_m"), 1, 200000):
            errors.append(f"{where}: 'distancia_m' debe ser un entero 1-200000")
        if "rumbo_grados" in rec and not int_between(rec["rumbo_grados"], 0, 359):
            errors.append(f"{where}: 'rumbo_grados' debe ser 0-359")
        if "yacimiento" in rec and rec["yacimiento"] not in sites:
            errors.append(f"{where}: 'yacimiento' desconocido")
    for rec in check_codes(rel, records, "vecino", NEIGHBOUR_IDS, errors):
        where = f"{rel} ({rec.get('id')})"
        cls = rec.get("clase")
        if cls not in ("simulado", "castro", "grupo"):
            errors.append(f"{where}: 'clase' debe ser simulado, castro o grupo")
        if rec.get("escala") not in ("B", "C"):
            errors.append(f"{where}: 'escala' debe ser B o C")
        if rec.get("robo") not in ("emparentado", "comarca", "fuera"):
            errors.append(f"{where}: 'robo' debe ser emparentado, comarca o fuera")
        rng = rec.get("distancia_rango_m")
        if rng is not None and not (isinstance(rng, list) and len(rng) == 2 and all(int_between(x, 1, 200000) for x in rng)
                                    and rng[0] <= rec.get("distancia_m", 0) <= rng[1]):
            errors.append(f"{where}: 'distancia_rango_m' debe ser [min, max] con distancia_m dentro")
        walk = rec.get("minutos")
        if not (isinstance(walk, list) and len(walk) == 2 and all(int_between(x, 1, 2000) for x in walk) and walk[0] <= walk[1]):
            errors.append(f"{where}: 'minutos' debe ser [min, max] en 1-2000")
        size = rec.get("tamano")
        if (size is not None) != (cls == "castro"):
            errors.append(f"{where}: 'tamano' lo lleva un castro y solo él")
        if isinstance(size, dict) and not (all(int_between(size.get(k), 1, 5000) for k in ("valor", "minimo", "maximo"))
                                           and size["minimo"] <= size["valor"] <= size["maximo"]):
            errors.append(f"{where}: 'tamano' necesita minimo <= valor <= maximo")
        phases = rec.get("fases")
        if phases is not None:
            last = None
            for ph in phases if isinstance(phases, list) else [None]:
                if not (isinstance(ph, dict) and int_between(ph.get("desde"), -10000, 2000)
                        and int_between(ph.get("hasta"), -10000, 2000) and ph["desde"] <= ph["hasta"]
                        and ph.get("certeza") in VALID_CERTAINTY):
                    errors.append(f"{where}: cada fase necesita desde <= hasta y certeza")
                    break
                if last is not None and last >= ph["desde"]:
                    errors.append(f"{where}: fases fuera de orden")
                last = ph["hasta"]
        if cls == "castro" and not phases:
            errors.append(f"{where}: un castro necesita 'fases'")
        if cls == "simulado" and "yacimiento" not in rec:
            errors.append(f"{where}: un vecino simulado toma sus fases de su 'yacimiento'")
        if not int_between(rec.get("parentesco_inicial"), 0, 100):
            errors.append(f"{where}: 'parentesco_inicial' debe ser 0-100")
        if not isinstance(rec.get("lindes"), bool):
            errors.append(f"{where}: 'lindes' debe ser true o false")
        if rec.get("fuego") not in ("si", "no", "por_rio"):
            errors.append(f"{where}: 'fuego' debe ser si, no o por_rio")
        for key in ("peso_mediar", "peso_boda"):
            if not number_between(rec.get(key), 0, 10):
                errors.append(f"{where}: '{key}' debe ser 0-10")
        if rec.get("escala") == "C" and is_number(rec.get("peso_mediar")) and rec["peso_mediar"] > 0:
            errors.append(f"{where}: nadie de la escala C media (P602)")
    if len(seen) == len(NEIGHBOUR_PARAMETERS):
        if seen["fama_baja"] >= seen["fama_alta"]:
            errors.append(f"{rel}: fama_baja debe ser menor que fama_alta")
        if seen["robo_anio_comarca"] > seen["robo_anio_comarca_tope"]:
            errors.append(f"{rel}: robo_anio_comarca no puede pasar de robo_anio_comarca_tope")


def check_shares(rel, where, rec, errors) -> dict:
    rep = rec.get("reparto")
    if not isinstance(rep, dict) or any(k not in SCALES or not number_between(v, 0, 1) for k, v in rep.items()):
        errors.append(f"{where}: 'reparto' debe ser {{A, B, C}} con partes 0-1")
        return {}
    return rep


def check_conflicts(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::conflicts_from_json (sim/src/conflict_data.cpp), file conflictos.json (ADR 0063)."""
    seen = check_params_of(rel, records, CONFLICT_PARAMETERS, errors,
                           {"causa", "desenlace", "factor", "compensacion", "violencia"})
    for tipo, ids in (("causa", CONFLICT_CAUSE_IDS), ("desenlace", CONFLICT_OUTCOME_IDS)):
        sums = {s: [] for s in SCALES}
        for rec in check_codes(rel, records, tipo, ids, errors):
            where = f"{rel} ({rec.get('id')})"
            for k, v in check_shares(rel, where, rec, errors).items():
                sums[k].append(v)
            if rec.get("entrega") not in ("C1", "C2"):
                errors.append(f"{where}: 'entrega' debe ser C1 o C2")
            if tipo == "causa":
                if not int_between(rec.get("peso"), 1, 4):
                    errors.append(f"{where}: 'peso' debe ser 1-4")
                if "peso_cabeza_menor" in rec and not int_between(rec["peso_cabeza_menor"], 1, 4):
                    errors.append(f"{where}: 'peso_cabeza_menor' debe ser 1-4")
                if "peso_del_origen" in rec and not isinstance(rec["peso_del_origen"], bool):
                    errors.append(f"{where}: 'peso_del_origen' debe ser true o false")
                if rec.get("disparador") not in CONFLICT_TRIGGER_IDS:
                    errors.append(f"{where}: 'disparador' desconocido")
                months = rec.get("meses_mas", [])
                if not isinstance(months, list) or not all(int_between(m, 1, 12) for m in months):
                    errors.append(f"{where}: 'meses_mas' lleva meses 1-12")
            else:
                if not int_between(rec.get("recelo"), 0, 100):
                    errors.append(f"{where}: 'recelo' debe ser 0-100")
                if not isinstance(rec.get("abre_conflicto"), bool):
                    errors.append(f"{where}: 'abre_conflicto' debe ser true o false")
                adj = rec.get("ajuste", {})
                if not isinstance(adj, dict) or any(k not in SCALES or not number_between(v, 0, 10)
                                                    for k, v in adj.items()):
                    errors.append(f"{where}: 'ajuste' lleva escalas A, B o C con multiplicadores 0-10")
        for scale, values in sums.items():
            if values and abs(sum(values) - 1) > 1e-6:
                errors.append(f"{rel}: el reparto de '{tipo}' en la escala {scale} suma {sum(values):.4f}, no 1")
    for rec in check_codes(rel, records, "factor", CONFLICT_FACTOR_IDS, errors):
        eff = rec.get("efectos")
        if not isinstance(eff, dict) or not eff or any(k not in CONFLICT_OUTCOME_IDS or not number_between(v, 0, 5)
                                                       for k, v in eff.items()):
            errors.append(f"{rel} ({rec.get('id')}): 'efectos' lleva desenlaces conocidos con multiplicadores 0-5")
    weights = []
    for rec in (r for r in records if isinstance(r, dict) and r.get("tipo") == "compensacion"):
        where = f"{rel} ({rec.get('id')})"
        weights.append(rec.get("peso"))
        if rec.get("especie") not in ("comida", "menor", "vaca"):
            errors.append(f"{where}: 'especie' debe ser comida, menor o vaca")
        vals = [rec.get(k) for k in ("cabezas_min", "tipico_min", "tipico_max", "cabezas_max")]
        if not all(int_between(v, 0, 50) for v in vals) or vals != sorted(vals):
            errors.append(f"{where}: cabezas_min <= tipico_min <= tipico_max <= cabezas_max")
        if ("jornadas_min" in rec) != ("jornadas_max" in rec) or ("jornadas_min" in rec and not (
                int_between(rec["jornadas_min"], 1, 60) and int_between(rec["jornadas_max"], 1, 60)
                and rec["jornadas_min"] <= rec["jornadas_max"])):
            errors.append(f"{where}: jornadas_min y jornadas_max van juntas, 1-60")
    if sorted(w for w in weights if is_int(w)) != [1, 2, 3, 4] or len(weights) != 4:
        errors.append(f"{rel}: se espera una 'compensacion' por peso 1-4")
    scales = []
    for rec in (r for r in records if isinstance(r, dict) and r.get("tipo") == "violencia"):
        where = f"{rel} ({rec.get('id')})"
        scales.append(rec.get("escala"))
        if not (int_between(rec.get("heridos_min"), 1, 20) and int_between(rec.get("heridos_max"), 1, 20)
                and rec["heridos_min"] <= rec["heridos_max"]):
            errors.append(f"{where}: 1 <= heridos_min <= heridos_max")
        parts = [rec.get(k) for k in ("golpe", "corte", "pinchazo", "muerte", "muerte_min", "muerte_max")]
        if not all(number_between(v, 0, 1) for v in parts):
            errors.append(f"{where}: las partes deben ser 0-1")
        elif abs(sum(parts[:4]) - 1) > 1e-6 or not parts[4] <= parts[3] <= parts[5]:
            errors.append(f"{where}: golpe + corte + pinchazo + muerte = 1 y muerte_min <= muerte <= muerte_max")
    if sorted(s for s in scales if isinstance(s, str)) != list(SCALES) or len(scales) != 3:
        errors.append(f"{rel}: se espera un registro 'violencia' por escala A, B y C")
    if len(seen) == len(CONFLICT_PARAMETERS):
        for lo, hi in (("m1_dias_min", "m1_dias_max"), ("m2_dias_min", "m2_dias_max"), ("m3_dias_min", "m3_dias_max"),
                       ("olvido_leve_anios_min", "olvido_leve_anios_max"),
                       ("olvido_grave_anios_min", "olvido_grave_anios_max"),
                       ("razon_confianza_min", "razon_confianza_max"),
                       ("convidar_prestigio_min", "convidar_prestigio_max"), ("herido_edad_min", "herido_edad_max")):
            if seen[lo] > seen[hi]:
                errors.append(f"{rel}: {lo} no puede ser mayor que {hi}")
        prices = [seen[f"zanjar_precio_{w}"] for w in ("leve", "medio", "grave", "vida")]
        if prices != sorted(prices):
            errors.append(f"{rel}: los precios de zanjar deben subir con el peso")
        if seen["zanjar_confianza_dificil"] >= seen["zanjar_confianza_acata"]:
            errors.append(f"{rel}: zanjar_confianza_dificil debe ser menor que zanjar_confianza_acata")


def check_war(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::war_from_json (sim/src/conflict_data.cpp), file guerra.json (ADR 0063)."""
    seen = check_params_of(rel, records, WAR_PARAMETERS, errors, {"postura", "papel", "herida", "secuela"})
    for rec in check_codes(rel, records, "postura", STANCE_IDS, errors):
        ok = (int_between(rec.get("deteccion"), 0, 100) and number_between(rec.get("robo"), 0, 5)
              and number_between(rec.get("pasto"), 0, 2) and int_between(rec.get("confianza_semana"), 0, 20)
              and int_between(rec.get("dias_sin_motivo"), 0, 365)
              and all(isinstance(rec.get(k), bool) for k in ("vigia", "ganado_casas", "trabajo_fuera"))
              and rec.get("entrega") in ("G1", "G3"))
        if not ok:
            errors.append(f"{rel} ({rec.get('id')}): una postura necesita todos sus campos en rango")
    for rec in check_codes(rel, records, "papel", ROLE_IDS, errors):
        lo, hi = rec.get("edad_min"), rec.get("edad_max")
        ok = (int_between(lo, 0, 100) and int_between(hi, 0, 100) and (hi == 0 or lo <= hi)
              and rec.get("sexo") in ("hombre", "cualquiera") and isinstance(rec.get("se_pide"), bool)
              and rec.get("entrega") in ("G1", "G3"))
        if not ok:
            errors.append(f"{rel} ({rec.get('id')}): un papel necesita edad_min <= edad_max (0 = sin tope), sexo, "
                          "se_pide y entrega")
    for rec in check_codes(rel, records, "herida", WOUND_IDS, errors):
        ok = (int_between(rec.get("dias_min"), 1, 365) and int_between(rec.get("dias_max"), 1, 365)
              and rec["dias_min"] <= rec["dias_max"] and number_between(rec.get("rendimiento"), 0, 1)
              and isinstance(rec.get("cama"), bool) and number_between(rec.get("infeccion"), 0, 1)
              and number_between(rec.get("secuela"), 0, 1) and number_between(rec.get("infeccion_dias"), 1, 10)
              and int_between(rec.get("infeccion_cama_dias"), 0, 365)
              and number_between(rec.get("secuela_infectada"), 0, 1))
        if not ok:
            errors.append(f"{rel} ({rec.get('id')}): una herida necesita dias_min <= dias_max, rendimiento, cama, "
                          "infeccion, secuela, infeccion_dias, infeccion_cama_dias y secuela_infectada")
        drawn = rec.get("secuelas")
        if (not isinstance(drawn, list) or len(drawn) > 3 or len(set(map(str, drawn))) != len(drawn)
                or any(x not in SEQUEL_IDS or x == "cicatriz" for x in drawn) or not isinstance(rec.get("cicatriz"), bool)
                or (not drawn and isinstance(rec.get("secuela"), (int, float)) and rec.get("secuela") > 0)):
            errors.append(f"{rel} ({rec.get('id')}): 'secuelas' es una lista sin repetir de secuelas (no 'cicatriz'), "
                          "no vacía si 'secuela' > 0, y 'cicatriz' es true o false")
    agenda = load(DATA / "actividades.json", [])
    agenda_records = agenda.get("registros", []) if isinstance(agenda, dict) else []
    activities = {a.get("id") for a in agenda_records if isinstance(a, dict) and a.get("tipo") == "actividad"}
    for rec in check_codes(rel, records, "secuela", SEQUEL_IDS, errors):
        acts = rec.get("actividades")
        ok = (number_between(rec.get("rendimiento"), 0, 1) and isinstance(acts, list)
              and all(isinstance(a, str) and a in activities for a in acts) and len(set(acts)) == len(acts)
              and number_between(rec.get("minutos"), 1, 3) and int_between(rec.get("calidad"), 0, 3)
              and number_between(rec.get("descanso"), 1, 3) and number_between(rec.get("mal_de_pecho"), 1, 5)
              and isinstance(rec.get("sale"), bool) and number_between(rec.get("agenda_peso"), 0, 1))
        if not ok:
            errors.append(f"{rel} ({rec.get('id')}): una secuela necesita rendimiento 0-1, actividades de "
                          "actividades.json sin repetir, minutos 1-3, calidad 0-3, descanso 1-3, mal_de_pecho 1-5, "
                          "sale y agenda_peso 0-1")
    if len(seen) == len(WAR_PARAMETERS):
        for lo, hi in (("ladrones_min", "ladrones_max"), ("robo_vacas_min", "robo_vacas_max"),
                       ("robo_menores_min", "robo_menores_max"), ("salir_ya_min", "salir_ya_max"),
                       ("caza_vecino_min", "caza_vecino_max"), ("defensa_prestigio_min", "defensa_prestigio_max"),
                       ("muerte_dias_min", "muerte_dias_max"),
                       ("pedir_caza_media", "pedir_caza_alta"), ("pedir_prestigio_medio", "pedir_prestigio_alto"),
                       ("pedir_edad_min", "pedir_joven_max"), ("alcance_min", "alcance_max"),
                       ("cercado_edad_min", "cercado_edad_max")):
            if seen[lo] > seen[hi]:
                errors.append(f"{rel}: {lo} no puede ser mayor que {hi}")
        if seen["ladrones_min"] < 1 or seen["salir_ya_max"] > seen["partida_max"]:
            errors.append(f"{rel}: al menos un ladrón, y no más perseguidores que partida_max")
        if seen["cercado_huyen_todo"] + seen["cercado_huyen_parte"] > 1:
            errors.append(f"{rel}: cercado_huyen_todo + cercado_huyen_parte no puede pasar de 1 (el resto es la pelea)")


LARDER_PARAMETERS = {
    "dias_minimos_comida": ("dias", 0, 365, "int"), "parte_de_fuera": ("proporcion", 0, 0.9, "num"),
    "margen_comida": ("proporcion", 0, 2, "num"), "margen_simiente": ("proporcion", 0, 2, "num"),
    "ganado_rojo": ("proporcion", 0, 2, "num"), "ganado_ambar": ("proporcion", 0, 2, "num"),
    "lena_margen_invierno": ("dias", 0, 120, "int"), "lena_margen_resto": ("dias", 0, 120, "int"),
    "histeresis": ("proporcion", 0, 0.5, "num"), "horquilla_desvio": ("proporcion", 0, 0.5, "num"),
    "casi_nada_kg": ("kg", 0, 1000, "int"), "casi_nada_simiente_kg": ("kg", 0, 1000, "int"),
    "flecha_dias": ("dias", 1, 28, "int"), "flecha_minimo_dias": ("dias", 1, 28, "int"),
    "historia_dias": ("dias", 7, 365, "int"), "aviso_dias": ("dias", 0, 365, "int"),
    # E2a (economia.md §16.2): kilos of each class, only to show them.
    "kcal_por_kg_escanda": ("kcal", 1000, 9000, "int"), "kcal_por_kg_cebada": ("kcal", 1000, 9000, "int"),
    "kcal_por_kg_mijo": ("kcal", 1000, 9000, "int"), "kcal_por_kg_panizo": ("kcal", 1000, 9000, "int"),
    "kcal_por_kg_habas": ("kcal", 1000, 9000, "int"), "kcal_por_kg_bellota": ("kcal", 1000, 9000, "int"),
    # E3b (economia.md §17.6): what is usually given, only to show it.
    "equivalencia_semanas": ("semanas", 1, 52, "int"), "equivalencia_flecha": ("proporcion", 0, 1, "num"),
    "equivalencia_kg": ("kg", 1, 100, "int"),
    "mesa_horquilla": ("proporcion", 0, 0.9, "num"),
    # Despensa v2 (despensa-v2.md §2, P1362-P1368, §2.6).
    "corto_plazo_dias": ("dias", 1, 365, "int"), "ganado_escasez": ("proporcion", 0, 2, "num"),
    "lena_escasez_dias": ("dias", 0, 120, "int"), "racion_entera_dias": ("dias", 1, 60, "int"),
    "aviso_escasez_dias": ("dias", 0, 365, "int"),
    "simiente_subir_dias": ("dias", 1, 60, "int"),
    "comida_permanencia_dias": ("dias", 1, 30, "int"),
    "histeresis_max_dias": ("dias", 1, 365, "int"),
    "prevision_holgura": ("proporcion", 0, 0.5, "num"),
    # Despensa v2, D2 (despensa-v2.md §4.7, P1380): the history.
    "historia_diaria_dias": ("dias", 7, 120, "int"), "historia_semanas": ("semanas", 4, 260, "int"),
}
LARDER_STEPS = ("mas_llevadero", "realista", "sin_ayudas")
# Despensa v2 (P1373): the categories with their fixed codes (twin of kCategoryIds in
# sim/src/larder.cpp; a new one goes in both, at the end). The first five exist in the core.
LARDER_CATEGORIES = ("comida", "simiente", "ganado", "lena", "obra", "herramientas", "sal", "tejidos", "ceramica",
                     "metal", "oro")


def check_larder(rel, records: list, errors: list[str]) -> None:
    """Rules mirrored by galsim::larder_from_json (sim/src/larder.cpp), file despensa.json (ADR 0076)."""
    seen: dict = {}
    months = False
    steps: dict = {}
    categories: list = []
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "parametro":
            check_named_parameters(rel, where, rec, LARDER_PARAMETERS, seen, errors)
        elif kind == "meses":
            if rec.get("id") != "meses_invierno_lena" or months:
                errors.append(f"{where}: un solo registro 'meses', meses_invierno_lena")
            months = True
            m = rec.get("meses")
            if not isinstance(m, list) or not m or not all(is_int(x) and 1 <= x <= 12 for x in m) or len(set(m)) != len(m):
                errors.append(f"{where}: 'meses' debe ser una lista de meses 1-12 sin repetir")
        elif kind == "escalon":
            rid = rec.get("id")
            if rid not in LARDER_STEPS or rid in steps:
                errors.append(f"{where}: escalón desconocido o repetido (uno de {list(LARDER_STEPS)})")
                continue
            ok = True
            for key in ("dos_cifras", "una_cifra", "bajo"):
                if not is_int(rec.get(key)) or not 0 <= rec.get(key) <= 101:
                    errors.append(f"{where}: '{key}' debe ser una confianza entera de 0 a 101")
                    ok = False
            for key in ("ancho", "ancho_bajo"):
                if not is_number(rec.get(key)) or not 0 < rec.get(key) <= 0.9:
                    errors.append(f"{where}: '{key}' debe ser un número mayor que 0 y no mayor que 0.9")
                    ok = False
            if ok and not rec["dos_cifras"] >= rec["una_cifra"] >= rec["bajo"]:
                errors.append(f"{where}: debe ser dos_cifras >= una_cifra >= bajo")
            steps[rid] = True
        elif kind == "categoria":
            code = rec.get("codigo")
            if not is_int(code) or not 0 <= code < len(LARDER_CATEGORIES) or LARDER_CATEGORIES[code] != rec.get("id"):
                errors.append(f"{where}: 'codigo' debe ser el código fijo de la categoría ({list(LARDER_CATEGORIES)})")
            elif code != len(categories):
                errors.append(f"{where}: las categorías van en el orden de sus códigos")
            if not isinstance(rec.get("rotulo"), str) or not rec.get("rotulo") or not isinstance(rec.get("existe"), bool):
                errors.append(f"{where}: hacen falta 'rotulo' (texto) y 'existe' (true o false)")
            categories.append(rec)
        else:
            errors.append(f"{where}: 'tipo' debe ser parametro, meses, escalon o categoria")
    for rid in LARDER_PARAMETERS:
        if rid not in seen:
            errors.append(f"{rel}: falta el parámetro {rid}")
    if not months:
        errors.append(f"{rel}: falta meses_invierno_lena")
    for rid in LARDER_STEPS:
        if rid not in steps:
            errors.append(f"{rel}: falta el escalón {rid}")
    if len(seen) == len(LARDER_PARAMETERS):
        if seen["ganado_rojo"] > seen["ganado_ambar"]:
            errors.append(f"{rel}: ganado_rojo no puede ser mayor que ganado_ambar")
        if seen["ganado_escasez"] > seen["ganado_rojo"]:
            errors.append(f"{rel}: ganado_escasez no puede ser mayor que ganado_rojo")
    if len(categories) < 5:
        errors.append(f"{rel}: faltan las categorías comida, simiente, ganado, lena y obra")
    for rec in categories[:5]:
        if rec.get("existe") is not True:
            errors.append(f"{rel}: la categoría {rec.get('id')} existe en el núcleo ('existe': true)")
        if seen["flecha_minimo_dias"] > seen["flecha_dias"] or seen["flecha_dias"] > seen["historia_dias"]:
            errors.append(f"{rel}: debe ser flecha_minimo_dias <= flecha_dias <= historia_dias")


def _point(value, n=3) -> bool:
    return isinstance(value, list) and len(value) == n and all(is_number(v) for v in value)


def _polygon(value) -> bool:
    return isinstance(value, list) and len(value) >= 3 and all(_point(p, 2) for p in value)


def check_terrain_places(rel, records: list, errors: list[str]) -> None:
    """lugares_terreno.json (P1035, U1; tools/render/lugares_terreno.py): one record per place of
    actividades.json, per site of zonas.json and per solar of construccion.json, a path from the croa to
    every site, points inside the crop unless "fuera_del_recorte". Read by Unreal (no core loader yet)."""
    agenda = {r.get("id") for r in _records("actividades.json") if r.get("tipo") == "lugar"}
    zone_sites = {r.get("id"): r for r in _records("zonas.json") if r.get("tipo") == "sitio"}
    solars = {r.get("id") for r in _records("construccion.json") if r.get("tipo") == "solar"}
    frame = [r for r in records if isinstance(r, dict) and r.get("tipo") == "marco"]
    if len(frame) != 1:
        errors.append(f"{rel}: hace falta un registro 'marco' y solo uno")
        box = None
    else:
        box = frame[0].get("recorte_m")
        if not (_point(box, 4) and box[0] < box[2] and box[1] < box[3]):
            errors.append(f"{rel}: 'recorte_m' del marco debe ser [x0, y0, x1, y1] con x0 < x1 e y0 < y1")
            box = None
    seen = {"lugar": set(), "sitio": set(), "solar": set(), "camino": set(), "parcela": set()}
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind == "marco":
            continue
        if kind not in seen:
            errors.append(f"{where}: 'tipo' debe ser marco, lugar, sitio, solar, parcela o camino")
            continue
        if kind == "lugar":
            place = rec.get("lugar")
            if place not in agenda:
                errors.append(f"{where}: 'lugar' {place!r} no es un lugar de actividades.json")
            seen["lugar"].add(place)
            for sid in rec.get("sitios", []):
                if zone_sites.get(sid, {}).get("lugar") != place:
                    errors.append(f"{where}: el sitio {sid!r} no es de este lugar en zonas.json")
            if rec.get("punto") is not None and not _point(rec["punto"]):
                errors.append(f"{where}: 'punto' debe ser [x, y, z] o null")
            if rec.get("area") is not None and not _polygon(rec["area"]):
                errors.append(f"{where}: 'area' debe ser un polígono de 3 puntos [x, y] o más, o null")
        elif kind == "sitio":
            sid = rec.get("sitio")
            if sid not in zone_sites or rec.get("id") != sid:
                errors.append(f"{where}: 'sitio' {sid!r} no es un sitio de zonas.json o no es el id")
                continue
            seen["sitio"].add(sid)
            if rec.get("lugar") != zone_sites[sid].get("lugar"):
                errors.append(f"{where}: 'lugar' no es el de zonas.json ({zone_sites[sid].get('lugar')})")
            if not _point(rec.get("punto")):
                errors.append(f"{where}: 'punto' debe ser [x, y, z]")
            elif box and not rec.get("fuera_del_recorte") and not (
                    box[0] <= rec["punto"][0] <= box[2] and box[1] <= rec["punto"][1] <= box[3]):
                errors.append(f"{where}: el punto cae fuera del recorte y no dice 'fuera_del_recorte'")
            if not isinstance(rec.get("fuera_del_recorte"), bool):
                errors.append(f"{where}: 'fuera_del_recorte' debe ser true o false")
            if rec.get("area") is not None and not _polygon(rec["area"]):
                errors.append(f"{where}: 'area' debe ser un polígono de 3 puntos [x, y] o más, o null")
            for hole in rec.get("huecos", []):
                if not _polygon(hole):
                    errors.append(f"{where}: cada hueco debe ser un polígono de 3 puntos [x, y] o más")
            if not is_number(rec.get("minutos_relieve")) or rec["minutos_relieve"] <= 0:
                errors.append(f"{where}: 'minutos_relieve' debe ser un número mayor que 0")
            if not _point(rec.get("punto_trabajo")) or not is_number(rec.get("minutos_trabajo")):
                errors.append(f"{where}: faltan 'punto_trabajo' [x, y, z] y 'minutos_trabajo' (P1272)")
        elif kind == "solar":
            if rec.get("solar") not in solars or rec.get("id") != rec.get("solar"):
                errors.append(f"{where}: 'solar' no es un solar de construccion.json o no es el id")
            seen["solar"].add(rec.get("solar"))
            if not _point(rec.get("punto")):
                errors.append(f"{where}: 'punto' debe ser [x, y, z]")
        elif kind == "parcela":
            if rec.get("estado") not in ("campo", "barbecho"):
                errors.append(f"{where}: 'estado' debe ser campo o barbecho")
            if not _polygon(rec.get("area")):
                errors.append(f"{where}: 'area' debe ser un polígono de 3 puntos [x, y] o más")
            if not (is_number(rec.get("hectareas")) and 0.1 <= rec["hectareas"] <= 0.6):
                errors.append(f"{where}: 'hectareas' debe ir de 0,1 a 0,6 (parcelas de 0,1-0,5 ha, Iria)")
        elif kind == "camino":
            to = rec.get("hasta")
            if rec.get("desde") != "croa" or (to not in zone_sites and to != "alto_do_castro"):
                errors.append(f"{where}: un camino va 'desde' la croa 'hasta' un sitio de zonas.json o alto_do_castro")
            seen["camino"].add(to)
            pts = rec.get("puntos")
            if not (isinstance(pts, list) and len(pts) >= 2 and all(_point(p) for p in pts)):
                errors.append(f"{where}: 'puntos' debe ser una lista de 2 o más [x, y, z]")
            elif (pts[0][0] ** 2 + pts[0][1] ** 2) ** 0.5 > 20:
                errors.append(f"{where}: el camino no empieza en la croa (a menos de 20 m del centro)")
    for name, want, got in (("lugar de actividades.json", agenda, seen["lugar"]),
                            ("sitio de zonas.json", set(zone_sites), seen["sitio"]),
                            ("solar de construccion.json", solars, seen["solar"]),
                            ("camino a un sitio de zonas.json", set(zone_sites), seen["camino"])):
        for missing in sorted(x for x in want - got if x):
            errors.append(f"{rel}: falta el {name} {missing!r}")


GROUND_INPUTS = ("pendiente", "altura", "humedad", "distancia_agua", "distancia_camino", "distancia_croa", "parcela_alto",
                 "borde_campo", "sitio", "cobertura", "borde_bosque", "ruido", "ruido_fino")
GROUND_LAYERS_REQUIRED = ("hierba", "tierra_pisada", "barro", "roca", "brezal")   # demo-unreal.md 3, U1 criterion 2
# The 12 species of the visual bible 3.1 (Iria, demo-unreal.md 12.5), by genus: U1 criterion 3 asks for 8.
BIBLE_GENERA = ("Quercus", "Ulex", "Cytisus", "Erica", "Calluna", "Pteridium", "Alnus", "Corylus", "Fraxinus", "Salix",
                "Rubus", "Sambucus")


def _ground_conditions(where, rules, covers, sites, errors, nested=True):
    groups = rules if nested else [rules]
    if not isinstance(groups, list) or (nested and not all(isinstance(g, list) for g in groups)):
        errors.append(f"{where}: 'reglas' debe ser una lista de listas de condiciones")
        return
    for group in groups:
        for cond in group:
            if not isinstance(cond, dict) or cond.get("entrada") not in GROUND_INPUTS:
                errors.append(f"{where}: condición con 'entrada' desconocida (una de {list(GROUND_INPUTS)})")
                continue
            if not any(k in cond for k in ("min", "max", "en")):
                errors.append(f"{where}: cada condición necesita 'min', 'max' o 'en'")
            for k in ("min", "max"):
                if k in cond and not is_number(cond[k]):
                    errors.append(f"{where}: '{k}' debe ser un número")
            if "en" in cond:
                known = {"sitio": sites, "cobertura": covers, "parcela_alto": {"campo", "barbecho"}}.get(cond["entrada"])
                if known is None or not isinstance(cond["en"], list) or not set(cond["en"]) <= known:
                    errors.append(f"{where}: 'en' solo vale para sitio o cobertura y con valores que existan: {cond['en']!r}")


def check_ground_vegetation(rel, records: list, errors: list[str]) -> None:
    """suelo_vegetacion.json (U1, criteria 2-3; tools/render/suelo_vegetacion.py evaluates it): inputs of
    GROUND_INPUTS, covers and ground layers with unique priorities and one default each (no rules), the five
    layers of U1, conditions on known inputs, sites and covers, species with a scientific name, at least 8
    of the bible's 12 genera and none on the forbidden list. Read by Unreal (no core loader)."""
    sites = {r.get("id") for r in _records("zonas.json") if r.get("tipo") == "sitio"}
    covers = {r.get("id") for r in records if isinstance(r, dict) and r.get("tipo") == "cobertura"}
    forbidden = [r for r in records if isinstance(r, dict) and r.get("tipo") == "prohibida"]
    if len(forbidden) != 1:
        errors.append(f"{rel}: hace falta un registro 'prohibida' y solo uno")
        genera, species_banned = set(), set()
    else:
        genera, species_banned = set(forbidden[0].get("generos", [])), set(forbidden[0].get("especies", []))
    prio = {"cobertura": set(), "capa": set()}
    defaults = {"cobertura": 0, "capa": 0}
    layers, inputs, bible = set(), set(), set()
    for i, rec in enumerate(records):
        if not isinstance(rec, dict):
            continue
        where = f"{rel}[{i}] ({rec.get('id')})"
        kind = rec.get("tipo")
        if kind in ("marco", "prohibida"):
            continue
        if kind == "entrada":
            if rec.get("id") not in GROUND_INPUTS:
                errors.append(f"{where}: entrada desconocida (una de {list(GROUND_INPUTS)})")
            inputs.add(rec.get("id"))
        elif kind in ("cobertura", "capa"):
            p = rec.get("prioridad")
            if not is_int(p) or p in prio[kind]:
                errors.append(f"{where}: 'prioridad' debe ser un entero sin repetir entre las de tipo {kind}")
            prio[kind].add(p)
            if not rec.get("reglas"):
                defaults[kind] += 1
            _ground_conditions(where, rec.get("reglas", []), covers, sites, errors)
            if kind == "capa":
                layers.add(rec.get("capa"))
        elif kind == "especie":
            sci = rec.get("cientifico")
            if not isinstance(sci, str) or not sci.strip():
                errors.append(f"{where}: falta 'cientifico'")
                continue
            genus = sci.split()[0]
            if genus in genera or " ".join(sci.split()[:2]) in species_banned:
                errors.append(f"{where}: {sci} está en la lista prohibida (biblia visual §3.1 y §6)")
            if genus in BIBLE_GENERA:
                bible.add(genus)
            if "sin_verificar" in rec and not isinstance(rec["sin_verificar"], bool):
                errors.append(f"{where}: 'sin_verificar' debe ser true o false")
            alt = rec.get("altura_m")
            if not (isinstance(alt, list) and len(alt) == 2 and all(is_number(a) for a in alt) and 0 < alt[0] <= alt[1]):
                errors.append(f"{where}: 'altura_m' debe ser [mínimo, máximo] en metros")
            for rule in rec.get("reglas", []):
                if not isinstance(rule, dict) or not set(rule.get("coberturas", [])) or not set(rule["coberturas"]) <= covers:
                    errors.append(f"{where}: cada regla necesita 'coberturas' que existan")
                    continue
                if not (is_number(rule.get("pies_ha")) and rule["pies_ha"] > 0) and not (
                        is_number(rule.get("cubierta")) and 0 < rule["cubierta"] <= 1):
                    errors.append(f"{where}: cada regla necesita 'pies_ha' > 0 o 'cubierta' en (0, 1]")
                _ground_conditions(where, rule.get("condiciones", []), covers, sites, errors, nested=False)
        else:
            errors.append(f"{where}: 'tipo' debe ser marco, entrada, cobertura, capa, especie o prohibida")
    for kind, n in defaults.items():
        if n != 1:
            errors.append(f"{rel}: hace falta una {kind} por defecto (sin reglas) y solo una; hay {n}")
    for k in GROUND_LAYERS_REQUIRED:
        if k not in layers:
            errors.append(f"{rel}: falta la capa de suelo {k!r} (U1, criterio 2)")
    for k in GROUND_INPUTS:
        if k not in inputs:
            errors.append(f"{rel}: falta la entrada {k!r}")
    if len(bible) < 8:
        errors.append(f"{rel}: solo {len(bible)} de las 12 especies de la biblia (§3.1); U1 pide 8")


def _records(file_name: str) -> list:
    try:
        doc = json.loads((DATA / file_name).read_text(encoding="utf-8"))
        return [r for r in doc.get("registros", []) if isinstance(r, dict)]
    except (OSError, json.JSONDecodeError, AttributeError):
        return []


CARD_PHRASES = (  # twin of kCardPhraseIds in sim/include/galsim/card_data.hpp (ADR 0099)
    "pista",
    "cola",
    "cola_mas",
    "toca",
    "toca_comida",
    "toca_techo",
    "toca_asamblea_manana",
    "toca_asamblea_dia",
    "toca_cosas",
    "para",
    "corre",
    "si_no",
    "haran",
    "porque",
    "no_se_puede",
    "ya_no",
    "nada",
    "dejado",
    "sitios_titulo",
    "sitios_situacion",
    "sitios_disputa",
    "sitios_sin_disputa",
    "sitios_libres",
    "sitios_empezadas",
    "sitios_dejar",
    "sitios_dejar_que",
    "sitios_yo",
    "sitios_yo_que",
    "sitios_si_no",
    "sitio_titulo",
    "sitio_situacion",
    "sitio_situacion_uno",
    "sitio_disputa",
    "sitio_disputa_una",
    "sitio_desplaza",
    "sitio_gente",
    "sitio_criaturas",
    "sitio_criatura",
    "sitio_dejar",
    "sitio_dejar_que",
    "sitio_si_no",
    "sitio_llano",
    "sitio_abrigo",
    "sitio_agua",
    "sitio_piedra",
    "sitio_numero",
    "sitio_vieja",
    "meta_titulo",
    "meta_situacion",
    "meta_situacion_corta",
    "meta_prestigio",
    "meta_confianza",
    "meta_tarde",
    "meta_tarde_que",
    "meta_si_no",
    "meta_techo",
    "meta_siega",
    "meta_lena",
    "meta_paz",
    "meta_ano_malo",
    "meta_ganado",
    "meta_saber",
    "meta_techo_que",
    "meta_siega_que",
    "meta_lena_que",
    "meta_paz_que",
    "meta_ano_malo_que",
    "meta_ganado_que",
    "meta_saber_que",
    "asamblea_titulo",
    "asamblea_situacion",
    "asamblea_propuestas",
    "asamblea_concordia",
    "asamblea_ver",
    "asamblea_ver_que",
    "asamblea_nada",
    "asamblea_nada_que",
    "asamblea_si_no",
    "propuesta_llenas",
    "opcion",
    "asamblea_sondeo",
    "insistir",
    "insistir_que",
    "insistir_pista",
    "sin_insistir",
    "volver",
    "paso_volver",
    "paso_volver_que",
    "paso_si_no",
    "paso_mas",
    "paso_mas_que",
    "obra_titulo",
    "obra_situacion",
    "obra_uno",
    "obra_uno_que",
    "obra_dos",
    "obra_dos_que",
    "monte_titulo",
    "monte_situacion",
    "monte_no_toca",
    "vecino_titulo",
    "vecino_situacion",
    "fuera_ahora_no",
    "cuanto_titulo",
    "cuanto_situacion",
    "cuanto_poco",
    "cuanto_algo",
    "cuanto_mucho",
    "cuanto_que",
    "cuanto_mucho_que",
    "no_salio_titulo",
    "no_salio_situacion",
    "no_salio_contra",
    "no_salio_imponer",
    "no_salio_imponer_que",
    "no_salio_dejar",
    "no_salio_dejar_que",
    "no_salio_si_no",
    "no_salio_sin_mandas",
    "no_salio_sin_prestigio",
    "no_salio_porque",
    "comida_titulo",
    "comida_situacion",
    "comida_hambre",
    "comida_gente",
    "comida_pedir",
    "comida_pedir_que",
    "comida_pedir_nadie",
    "comida_pedir_no",
    "comida_reserva",
    "comida_reserva_que",
    "comida_reserva_vacia",
    "comida_reserva_falta",
    "comida_esperar",
    "comida_esperar_que",
    "comida_esperar_solos",
    "comida_si_no",
    "comida_si_no_solos",
    "comida_porque_pedir",
    "comida_porque_reserva",
    "semilla_titulo",
    "semilla_situacion",
    "semilla_ficha",
    "semilla_pedir",
    "semilla_pedir_que",
    "semilla_esperar",
    "semilla_esperar_que",
    "semilla_si_no",
    "vida_pide_titulo",
    "vida_pide_situacion",
    "vida_pide_ficha",
    "vida_pide_todo",
    "vida_pide_todo_que",
    "vida_pide_mitad",
    "vida_pide_mitad_que",
    "vida_pide_no",
    "vida_pide_no_que",
    "vida_pide_si_no",
    "mover_titulo",
    "mover_situacion",
    "mover_dar",
    "mover_dar_que",
    "mover_otro",
    "mover_otro_que",
    "mover_si_no",
    "cuanto_nadie",
    "robo_titulo",
    "robo_otro_titulo",
    "robo_anoche_titulo",
    "robo_situacion",
    "robo_oido",
    "robo_anoche_situacion",
    "robo_anoche_oido",
    "robo_huellas_lluvia",
    "robo_huellas_hacia",
    "robo_huellas_rio",
    "robo_huellas_nadie",
    "robo_encabeza_no",
    "robo_encabezas",
    "robo_ya",
    "robo_juntar",
    "dejarlo",
    "robo_dejar_que",
    "robo_dejar_vos_que",
    "robo_no_van",
    "robo_alcance_0",
    "robo_alcance_1",
    "robo_alcance_2",
    "robo_alcance_3",
    "robo_alcance_4",
    "robo_alcance_vos_0",
    "robo_alcance_vos_1",
    "robo_alcance_vos_2",
    "robo_fuerza_0",
    "robo_fuerza_1",
    "robo_fuerza_2",
    "robo_seguramente",
    "robo_si_no_sale",
    "robo_si_no_junta",
    "robo_si_no_nadie",
    "robo_si_no_sales",
    "robo_si_no_juntas",
    "robo_si_no_no_sales",
    "robo_nadie_situacion",
    "robo_entendido",
    "robo_alcanzais_titulo",
    "robo_alcanzais_situacion",
    "robo_lejos_situacion",
    "robo_irian",
    "robo_iriais",
    "robo_atrevido",
    "robo_atrevida",
    "robo_prudente",
    "robo_pelear",
    "robo_pelear_que",
    "robo_hablar",
    "robo_hablar_que",
    "robo_hablar_lejos",
    "robo_asustar",
    "robo_asustar_que",
    "robo_volverse",
    "robo_volverse_que",
    "robo_alcanzais_si_no",
    "robo_alcanzais_si_no_tu",
    "robo_sueltan_titulo",
    "robo_sueltan_situacion",
    "robo_dejarlos",
    "robo_dejarlos_que",
    "robo_tras",
    "robo_tras_que",
    "robo_sueltan_si_no",
    "encargo_titulo",
    "encargo_situacion",
    "encargo_pedir",
    "encargo_pedir_que",
    "encargo_otra",
    "encargo_otra_que",
    "encargo_no_pedir",
    "encargo_no_pedir_que",
    "encargo_si_no",
    "encargo_lista_titulo",
    "encargo_lista_situacion",
    "encargo_volver_que",
    "encargo_no_titulo",
    "encargo_no_situacion",
    "encargo_fia_nada",
    "encargo_fia_mucho",
    "encargo_fia_bastante",
    "encargo_fia_poco",
    "encargo_fia_no",
    "encargo_prestigio",
    "encargo_dejar_que",
    "encargo_otra_casa",
    "encargo_otra_casa_que",
    "encargo_nadie_mas",
    "encargo_mandarlo",
    "encargo_mandarla",
    "encargo_mandar_que",
    "encargo_te_oyen",
    "encargo_sin_prestigio",
    "encargo_no_se_manda",
    "encargo_no_si_no",
    "campo_titulo",
    "campo_situacion",
    "campo_lejos",
    "campo_ficha",
    "campo_dejar_que",
    "campo_ofrecer",
    "campo_ofrecer_que",
    "campo_nadie",
    "campo_quitar",
    "campo_quitar_que",
    "campo_si_no",
    "novedades_mas",
    "pleito_titulo_ganado",
    "pleito_titulo_linde",
    "pleito_titulo_trabajo",
    "pleito_titulo_deuda",
    "pleito_titulo_palabras",
    "pleito_titulo_pelea",
    "pleito_titulo_herencia",
    "pleito_titulo_lena",
    "pleito_titulo_otro",
    "pleito_situacion",
    "pleito_peso_1",
    "pleito_peso_2",
    "pleito_peso_3",
    "pleito_peso_4",
    "pleito_testigos",
    "pleito_sin_testigos",
    "pleito_m1",
    "pleito_m2",
    "pleito_m3",
    "pleito_mediar",
    "pleito_zanjar",
    "pleito_zanjar_que",
    "pleito_dejar",
    "pleito_si_no",
    "pleito_probable",
    "probable_casi",
    "probable_mas",
    "probable_puede",
    "probable_dificil",
    "desenlace_apaga",
    "desenlace_arreglo",
    "desenlace_paga",
    "desenlace_linde",
    "desenlace_juran",
    "desenlace_sigue_m2",
    "desenlace_sigue_m3",
    "desenlace_aparta",
    "desenlace_pelea",
    "desenlace_ruptura",
    "desenlace_se_va",
    "zanjar_acata",
    "zanjar_puede",
    "zanjar_dificil",
    "zanjar_sin_rango",
    "zanjar_sin_prestigio",
    "zanjar_hecho",
    "pleito_duelo",
    "pleito_hecho",
    "paso_razon_titulo",
    "paso_razon_situacion",
    "paso_razon_puerta",
    "paso_razon_croa",
    "razon_ninguna",
    "razon_a",
    "razon_a_queja",
    "razon_a_senalada",
    "razon_parcial",
    "razon_sin_rango",
    "pleito_volver",
    "pleito_volver_que",
    "paso_arreglo_titulo",
    "paso_arreglo_situacion",
    "arreglo_compensar",
    "arreglo_deslinde",
    "arreglo_deslinde_que",
    "arreglo_perdon",
    "arreglo_perdon_que",
    "toca_pleito",
)
CARD_WORD = re.compile(r"[\wÀ-ÿ\d][\wÀ-ÿ\d'’\-–]*")  # as tools/render/interfaz_kit/decidir.py


def card_words(text: str) -> int:
    return len(CARD_WORD.findall(text))


def check_cards(rel, records: list, errors: list[str]) -> None:
    """The short words of the decision cards (ADR 0099; loader card_data_from_json in
    sim/src/card_data.cpp): every phrase of the closed list once, non-empty; the proposals
    name one of asamblea.json with its options in its order (2–4), within Roi's caps
    (title ≤ 5 words, situation ≤ 25, verb ≤ 3, consequence ≤ 8, «si no» ≤ 12); no «semana»
    (Iria, tarjetas-frases.md §0.1, 4)."""
    proposals: dict[str, list[str]] = {}
    try:
        assembly = json.loads((DATA / "asamblea.json").read_text(encoding="utf-8"))
        for rec in assembly.get("registros", []):
            if isinstance(rec, dict) and rec.get("tipo") == "propuesta":
                proposals[rec.get("id")] = [o.get("id") for o in rec.get("opciones", []) if isinstance(o, dict)]
    except (OSError, json.JSONDecodeError, AttributeError):
        errors.append(f"{rel}: no puedo leer data/asamblea.json para comprobar las propuestas")
    seen: set[str] = set()
    cards: set[str] = set()
    for i, rec in enumerate(records):
        where = f"{rel}[{i}]"
        if not isinstance(rec, dict):
            continue
        kind = rec.get("tipo")
        texts = []
        if kind == "frase":
            rid = rec.get("id")
            if rid not in CARD_PHRASES:
                errors.append(f"{where}: frase desconocida '{rid}' (lista CARD_PHRASES)")
            elif rid in seen:
                errors.append(f"{where}: frase repetida '{rid}'")
            seen.add(rid)
            text = rec.get("texto")
            if not isinstance(text, str) or not text.strip():
                errors.append(f"{where}: 'texto' debe ser un texto no vacío")
            else:
                texts.append(text)
        elif kind == "propuesta":
            pid = rec.get("propuesta")
            if pid in cards:
                errors.append(f"{where}: propuesta repetida '{pid}'")
            cards.add(pid)
            if pid not in proposals:
                errors.append(f"{where}: la propuesta '{pid}' no está en asamblea.json")
            caps = (("titulo", 5), ("situacion", 25), ("si_no", 12))
            for key, cap in caps:
                value = rec.get(key)
                if not isinstance(value, str) or not value.strip():
                    errors.append(f"{where}: falta '{key}'")
                    continue
                texts.append(value)
                if card_words(value) > cap:
                    errors.append(f"{where}: '{key}' pasa de {cap} palabras: {value!r}")
            options = rec.get("opciones")
            if not isinstance(options, list) or not 2 <= len(options) <= 4:
                errors.append(f"{where}: 'opciones' debe ser una lista de 2 a 4")
                continue
            ids = []
            for k, o in enumerate(options):
                if not isinstance(o, dict):
                    errors.append(f"{where}.opciones[{k}]: debe ser un objeto")
                    continue
                ids.append(o.get("id"))
                for key, cap in (("verbo", 3), ("consecuencia", 8)):
                    value = o.get(key)
                    if not isinstance(value, str) or not value.strip():
                        errors.append(f"{where}.opciones[{k}]: falta '{key}'")
                        continue
                    texts.append(value)
                    if card_words(value) > cap:
                        errors.append(f"{where}.opciones[{k}]: '{key}' pasa de {cap} palabras: {value!r}")
            # P1816: an option may group those of a proposal with more than 4 («a» for a1 and a2), in order.
            def covered(card_ids, real):
                out = []
                for g in card_ids:
                    out += [r for r in real if r == g or (isinstance(g, str) and r.startswith(g) and r[len(g):].isdigit())]
                return out == real and all(any(r == g or r.startswith(g) for r in real) for g in card_ids if isinstance(g, str))
            if pid in proposals and ids != proposals[pid] and not covered(ids, proposals[pid]):
                errors.append(f"{where}: las opciones {ids} no son las de '{pid}' en asamblea.json {proposals[pid]}")
        else:
            errors.append(f"{where}: 'tipo' debe ser frase o propuesta")
        for text in texts:
            if re.search(r"semana", text, re.IGNORECASE):
                errors.append(f"{where}: sin «semanas» en las tarjetas (Iria): {text!r}")
    for rid in CARD_PHRASES:
        if rid not in seen:
            errors.append(f"{rel}: falta la frase '{rid}'")


SCHEMA_CHECKS = {
    "epoca": check_epochs, "demografia": check_demography, "nombre": check_names,
    "cultivo": check_crops, "especie": check_species, "tarea_estacional": check_tasks,
    "economia": check_economy, "alimento_silvestre": check_wild_foods,
    "yacimiento": check_sites, "ciclo_ganado": check_life_history, "agenda": check_agenda,
    "asamblea": check_assembly, "causa_muerte": check_death_causes,
    "comida": check_food, "clima": check_climate, "habilidades": check_skills,
    "construccion": check_construction, "necesidades": check_needs, "vida": check_life,
    "zonas": check_zones, "mando": check_prestige, "monte": check_mountain,
    "vecinos": check_neighbours, "conflictos": check_conflicts, "guerra": check_war,
    "despensa": check_larder, "llegadas": check_arrivals, "lugar_terreno": check_terrain_places,
    "suelo_vegetacion": check_ground_vegetation, "tarjetas": check_cards,
}


# P1638: nobody says «los cuarenta días» or «la cuarentena» (a Christian norm,
# Iria): the texts the player reads in these files must not carry them.
FORBIDDEN_TEXT_FILES = ("charla.json", "vida.json")
FORBIDDEN_TEXT = re.compile(r"cuarenta\s+d[ií]as|cuarentena|corentena", re.IGNORECASE)
NOT_PLAYER_TEXT = {"nota", "descripcion", "documento", "fuentes"}


def check_forbidden_text(rel, node, errors: list[str], path: str = "") -> None:
    """Rejects the words of P1638 in every string of `node` but the notes."""
    if isinstance(node, dict):
        for key, value in node.items():
            if key not in NOT_PLAYER_TEXT:
                check_forbidden_text(rel, value, errors, f"{path}.{key}" if path else key)
    elif isinstance(node, list):
        for i, value in enumerate(node):
            check_forbidden_text(rel, value, errors, f"{path}[{i}]")
    elif isinstance(node, str) and FORBIDDEN_TEXT.search(node):
        errors.append(f"{rel}: {path}: nadie dice «los cuarenta días» ni «la cuarentena» (P1638): {node!r}")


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
        if isinstance(doc, dict) and doc.get("esquema") == "charla":
            check_talk(rel, doc, errors)
        if path.name in FORBIDDEN_TEXT_FILES:
            check_forbidden_text(rel, doc, errors)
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
            if certainty != "equilibrio" and (not isinstance(sources, list) or not sources):
                errors.append(f"{where} ({rid}): necesita al menos una fuente en 'fuentes'")
                continue
            # Balance records may cite sources too (the meat of comida.json, P1632).
            for sid in sources if isinstance(sources, list) else []:
                if sid not in source_ids:
                    errors.append(f"{where} ({rid}): fuente desconocida '{sid}'")
            # Nested sources (simiente_kg_ha of cultivos.json, ADR 0079).
            nested = rec.get("simiente_kg_ha")
            if isinstance(nested, dict) and isinstance(nested.get("fuentes"), list):
                for sid in nested["fuentes"]:
                    if sid not in source_ids:
                        errors.append(f"{where} ({rid}): fuente desconocida '{sid}' en simiente_kg_ha")

    if errors:
        print("Datos NO válidos:")
        for err in errors:
            print("  -", err)
        return 1
    print(f"Datos válidos: {len(data_files)} archivo(s) de datos, {len(source_ids)} fuente(s).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
