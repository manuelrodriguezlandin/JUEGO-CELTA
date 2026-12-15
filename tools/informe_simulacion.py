#!/usr/bin/env python3
"""Readable report of a headless simulation (base of milestone H1.7).

Runs the core (`galsim --castro N --exportar ...`) for one or several seeds, reads
the JSON export (people and event log) and writes a self-contained HTML page:
summary tiles, population over time, births and deaths, the final population
pyramid, a comparison with the ranges of the history bible
(docs/historia/04-hierro-castreno/sociedad-y-demografia.md) and a few sample
biographies. With several seeds it adds the check of the H1.4 acceptance
criterion: no extinction and bible-range growth per run, the bible measures on
all runs pooled together, and zero absurd cases (`--comprobar` makes the exit
code reflect it).

It is an analysis tool: floating point is fine here. Standard library only.

Usage:
    python3 tools/informe_simulacion.py --html docs/informes/simulacion.html
    python3 tools/informe_simulacion.py --semilla 7 --castro 150 --anios 100 --partidas 20 --html out.html
    python3 tools/informe_simulacion.py --exportacion sim.json --html out.html   # an existing export
    python3 tools/informe_simulacion.py --partidas 100 --anios 50 --comprobar      # H1.4 check
"""

from __future__ import annotations

import argparse
import html
import json
import math
import statistics
import subprocess
import time
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import html_report as hr  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
KIND_BIRTH, KIND_DEATH = 1, 2  # sim/include/galsim/event_kinds.hpp
CAUSE_NAMES = {1: "mortalidad de fondo", 2: "en el parto"}
MOTHER_CAUSE_CHILDBIRTH = 2
FEMALE, MALE = 0, 1


@dataclass
class Person:
    id: int
    sex: int
    birth: int
    death: int | None
    mother: int
    father: int
    partner: int
    name: str | None = None  # Attested Latin name; absent in older exports.
    home: int = 0            # Settlement id (0 = none); absent in older exports.


@dataclass
class Run:
    seed: int
    start_year: int        # astronomical
    days: int
    year_days: int
    people: list[Person]
    causes: dict[int, int]  # person id -> death cause
    seconds: float | None = None  # Wall time of the galsim run that produced it (None for a loaded export).

    def year_of(self, day: int) -> int:
        return self.start_year + day // self.year_days


def year_text(year: int) -> str:
    return f"{1 - year} a. C." if year <= 0 else f"{year} d. C."


def load_export(path: Path) -> Run:
    doc = json.loads(path.read_text(encoding="utf-8"))
    # Read rows by field name so that new export fields never break the report.
    fields = doc.get("personas_campos",
                     ["id", "sexo", "nacimiento", "muerte", "madre", "padre", "pareja", "nombre"])
    names = {"id": "id", "sexo": "sex", "nacimiento": "birth", "muerte": "death", "madre": "mother",
             "padre": "father", "pareja": "partner", "nombre": "name", "asentamiento": "home"}
    people = [Person(**{names[f]: v for f, v in zip(fields, row) if f in names}) for row in doc["personas"]]
    causes = {e[2]: e[4] for e in doc["sucesos"] if e[1] == KIND_DEATH}
    return Run(doc["semilla"], doc["anio_inicio"], doc["dias"], doc["dias_por_anio"], people, causes)


def find_galsim(explicit: str | None) -> Path:
    if explicit:
        return Path(explicit)
    # The most recently built binary, so a stale build of another preset is not used.
    found = [ROOT / "build" / preset / "sim" / name for preset in ("release", "debug", "windows")
             for name in ("galsim", "galsim.exe")]
    found = [c for c in found if c.exists()]
    if found:
        return max(found, key=lambda c: c.stat().st_mtime)
    sys.exit("No encuentro el ejecutable galsim: compila antes (cmake --preset debug && cmake --build --preset debug)")


def run_galsim(galsim: Path, seed: int, castro: int, years: int, start_bce: int, out: Path) -> Run:
    cmd = [str(galsim), "--seed", str(seed), "--start-bce", str(start_bce), "--years", str(years),
           "--castro", str(castro), "--exportar", str(out)]
    started = time.perf_counter()
    subprocess.run(cmd, check=True, capture_output=True, text=True)
    elapsed = time.perf_counter() - started
    run = load_export(out)
    run.seconds = elapsed
    return run


# ------------------------------------------------------------------ measures

def alive_on(p: Person, day: int) -> bool:
    return p.birth <= day and (p.death is None or p.death > day)


def life_table(run: Run, max_age: int = 110):
    """Period life table of the whole run: exposure and deaths by single year of age."""
    yd = run.year_days
    exposure = [0.0] * max_age
    deaths = [0] * max_age
    for p in run.people:
        start = max(p.birth, 0)
        end = run.days if p.death is None else p.death
        if end <= start:
            continue
        # Split the person's observed days by completed age.
        age = (start - p.birth) // yd
        day = start
        while day < end and age < max_age:
            boundary = min(end, p.birth + (age + 1) * yd)
            exposure[age] += (boundary - day) / yd
            day = boundary
            age += 1
        if p.death is not None and p.death >= 0:
            a = (p.death - p.birth) // yd
            if a < max_age:
                deaths[a] += 1
    q = []
    for e, d in zip(exposure, deaths):
        m = d / e if e > 0 else 1.0
        q.append(min(1.0, m / (1 + 0.5 * m)))
    survivors = [1.0]
    big_l = []
    for age in range(max_age):
        dead = survivors[age] * q[age]
        survivors.append(survivors[age] - dead)
        big_l.append(survivors[age + 1] + (0.3 if age == 0 else 0.5) * dead)
    e0 = sum(big_l)
    e15 = sum(big_l[15:]) / survivors[15] if survivors[15] > 0 else float("nan")
    return {"e0": e0, "e15": e15, "q0": q[0], "l5": survivors[5]}


def measures(run: Run) -> dict:
    yd = run.year_days
    by_id = {p.id: p for p in run.people}
    founders = [p for p in run.people if p.mother == 0 and p.father == 0 and p.birth <= 0]
    born = [p for p in run.people if p not in founders]
    children: dict[int, list[Person]] = {}
    for p in born:
        if p.mother:
            children.setdefault(p.mother, []).append(p)

    lt = life_table(run)
    judged = [p for p in born if p.birth <= run.days - yd]
    infant = sum(1 for p in judged if p.death is not None and p.death - p.birth < yd)

    # Completed fertility: women whose whole fertile life (15-50) lies in the run.
    completed = [len(children.get(w.id, [])) for w in run.people
                 if w.sex == FEMALE and w.birth >= -15 * yd and w.birth + 50 * yd <= run.days
                 and (w.death is None or w.death >= w.birth + 50 * yd)]
    first_birth_ages = []
    intervals = []
    for mother_id, kids in children.items():
        mother = by_id[mother_id]
        kids = sorted(kids, key=lambda k: k.birth)
        if mother.birth >= -15 * yd:
            first_birth_ages.append((kids[0].birth - mother.birth) / yd)
        for a, b in zip(kids, kids[1:]):
            intervals.append((b.birth - a.birth) / (yd / 12))

    start_pop = sum(1 for p in run.people if alive_on(p, 0))
    end_pop = sum(1 for p in run.people if p.death is None)
    years = run.days / yd
    growth = math.log(end_pop / start_pop) / years if start_pop and end_pop else float("nan")
    maternal = sum(1 for p in run.people if run.causes.get(p.id) == MOTHER_CAUSE_CHILDBIRTH)
    return {
        "start_pop": start_pop, "end_pop": end_pop, "growth": growth,
        "births": len(born), "deaths": sum(1 for p in run.people if p.death is not None),
        "e0": lt["e0"], "e15": lt["e15"],
        "infant": infant / len(judged) if judged else float("nan"),
        "under5": 1 - lt["l5"],
        "children": statistics.mean(completed) if completed else float("nan"),
        "children_n": len(completed),
        "first_birth": statistics.mean(first_birth_ages) if first_birth_ages else float("nan"),
        "interval": statistics.mean(intervals) if intervals else float("nan"),
        "maternal": maternal,
    }


# Ranges of the history bible (sociedad-y-demografia.md, «Parámetros para la
# simulación»). Growth: background without crises, +0.44 % a year in the bible.
TARGETS = [
    ("e0", "Esperanza de vida al nacer", "años", 20.0, 30.0, "25 (20–30)"),
    ("e15", "Esperanza de vida a los 15 años", "años más", 30.0, 36.0, "33 (30–36)"),
    ("infant", "Mortalidad en el primer año", "‰", 0.25, 0.33, "300 ‰ (250–330)"),
    ("under5", "Muertos antes de los 5 años", "%", 0.40, 0.50, "45 % (40–50)"),
    ("first_birth", "Edad media de la madre al primer hijo", "años", 17.0, 23.0, "19,5 (17–23)"),
    ("children", "Hijos por mujer que llega a los 50", "hijos", 5.5, 7.0, "6,3 (5,5–7)"),
    ("interval", "Intervalo medio entre nacimientos", "meses", 32.0, 48.0, "≈ 38 (32–48)"),
    ("growth", "Crecimiento anual (sin crisis)", "%", -0.001, 0.010, "+0,44 % (−0,1 a +1,0)"),
]


def fmt(key: str, value: float) -> str:
    if value != value:  # NaN
        return "sin datos"
    if key == "infant":
        return f"{value * 1000:.0f} ‰"
    if key == "under5":
        return f"{value * 100:.0f} %"
    if key == "growth":
        return f"{value * 100:+.2f} %".replace(".", ",")
    return f"{value:.1f}".replace(".", ",")


def inside(key: str, value: float) -> bool:
    for k, _, _, lo, hi, _ in TARGETS:
        if k == key:
            return value == value and lo <= value <= hi
    return True


def status(ok: bool) -> str:
    return "✓ dentro" if ok else "✗ fuera"


def merge_runs(runs: list[Run]) -> Run:
    """All runs as one population (ids shifted so they never collide)."""
    first = runs[0]
    shift = max(p.id for run in runs for p in run.people) + 1
    people: list[Person] = []
    causes: dict[int, int] = {}
    for k, run in enumerate(runs):
        off = k * shift
        moved = lambda i: i + off if i else 0  # noqa: E731
        people += [Person(moved(p.id), p.sex, p.birth, p.death, moved(p.mother), moved(p.father), moved(p.partner),
                          p.name) for p in run.people]
        causes.update({pid + off: cause for pid, cause in run.causes.items()})
    return Run(first.seed, first.start_year, first.days, first.year_days, people, causes)


POSTHUMOUS_DAYS = 280  # A father may die before the birth, at most a pregnancy earlier.
ADULT_AGE = 18  # Project content rule (ADR 0011): couples and reproduction only between adults.
PREGNANCY_DAYS = 270  # As kPregnancyDays in sim/src/demography.cpp.


def absurd_cases(run: Run) -> list[str]:
    """Impossible situations (H1.4: must be zero). Plain-language descriptions."""
    yd = run.year_days
    by_id = {p.id: p for p in run.people}
    found = []
    for p in run.people:
        if p.death is not None and p.death < p.birth:
            found.append(f"persona {p.id}: muere antes de nacer")
        if (p.death if p.death is not None else run.days) - p.birth > 110 * yd:
            found.append(f"persona {p.id}: pasa de 110 años")
        mother, father = by_id.get(p.mother), by_id.get(p.father)
        # Content rule (ADR 0011): every child is conceived by two adults.
        conceived = p.birth - PREGNANCY_DAYS
        if mother is not None:
            age = (conceived - mother.birth) / yd
            if mother.sex != FEMALE or not ADULT_AGE <= age <= 50:
                found.append(f"persona {p.id}: madre {mother.id} con {age:.1f} años al concebir")
            if mother.death is not None and mother.death < p.birth:
                found.append(f"persona {p.id}: nace después de morir su madre")
        if father is not None:
            age = (conceived - father.birth) / yd
            if father.sex != MALE or age < ADULT_AGE:
                found.append(f"persona {p.id}: padre {father.id} con {age:.1f} años al concebir")
            if father.death is not None and father.death < p.birth - POSTHUMOUS_DAYS:
                found.append(f"persona {p.id}: concebida tras morir su padre")
        if mother is not None and father is not None and forbidden_kin(by_id, mother.id, father.id):
            found.append(f"persona {p.id}: sus padres son ascendiente y descendiente, hermanos, o tío o tía y sobrina o sobrino")
        partner = by_id.get(p.partner)
        if partner is not None:
            if partner.sex == p.sex:
                found.append(f"persona {p.id}: pareja del mismo sexo en la regla provisional")
            if forbidden_kin(by_id, p.id, partner.id):
                found.append(f"persona {p.id}: emparejada con un ascendiente, un descendiente, un hermano o un tío o sobrino")
    return found


def forbidden_kin(by_id: dict, a: int, b: int, depth: int = 4) -> bool:
    """Same rule as the core (kin_pairing in demography.cpp, ADR 0018): one descends from the other
    (up to `depth` generations), or they have a common ancestor at most three generations away in
    total: (half-)siblings, or an aunt or uncle with a niece or nephew."""
    def ancestors(pid: int) -> dict[int, int]:
        found, front = {}, {pid}
        for generation in range(1, depth + 1):
            front = {x for q in front if q in by_id for x in (by_id[q].mother, by_id[q].father) if x}
            for x in front:
                found.setdefault(x, generation)
        return found

    up_a, up_b = ancestors(a), ancestors(b)
    if a in up_b or b in up_a:
        return True
    return any(up_a[x] + up_b[x] <= 3 for x in up_a.keys() & up_b.keys())


def run_is_stable(mm: dict) -> bool:
    """Per-run part of the H1.4 criterion (ADR 0008): without crises, the village neither dies
    out nor runs away: after the simulated years it keeps between half and three times its
    starting population. The bible's ranges are checked on all runs pooled together."""
    start, end = mm["start_pop"], mm["end_pop"]
    return end > 0 and 2 * end >= start and end <= 3 * start


@dataclass
class H14Check:
    runs: int
    extinct: int
    stable: int
    pooled: dict
    pooled_ok: list[str]
    pooled_bad: list[str]
    absurd: list[str]

    @property
    def per_run_share(self) -> float:
        return self.stable / self.runs if self.runs else 0.0

    @property
    def passed(self) -> bool:
        return self.per_run_share >= 0.95 and not self.pooled_bad and not self.absurd


def check_h14(runs: list[Run]) -> H14Check:
    extinct = stable = 0
    absurd: list[str] = []
    for run in runs:
        mm = measures(run)
        extinct += mm["end_pop"] == 0
        stable += run_is_stable(mm)
        absurd += [f"semilla {run.seed}: {text}" for text in absurd_cases(run)]
    pooled = measures(merge_runs(runs))
    ok = [k for k, *_ in TARGETS if inside(k, pooled[k])]
    bad = [k for k, *_ in TARGETS if not inside(k, pooled[k])]
    return H14Check(len(runs), extinct, stable, pooled, ok, bad, absurd)


# -------------------------------------------------------------------- charts

def population_series(run: Run, step_years: int = 1):
    xs, ys = [], []
    for y in range(0, run.days // run.year_days + 1, step_years):
        day = y * run.year_days
        xs.append(run.start_year + y)
        ys.append(sum(1 for p in run.people if alive_on(p, min(day, run.days - 1) if day == run.days else day)))
    return xs, ys


def births_deaths(run: Run, bucket: int = 5):
    n = run.days // (run.year_days * bucket)
    births = [0] * n
    deaths = [0] * n
    for p in run.people:
        if p.birth > 0 and (p.mother or p.father):
            k = p.birth // (run.year_days * bucket)
            if k < n:
                births[k] += 1
        if p.death is not None:
            k = p.death // (run.year_days * bucket)
            if k < n:
                deaths[k] += 1
    xs = [run.start_year + k * bucket for k in range(n)]
    return xs, births, deaths


def pyramid(run: Run):
    groups = [f"{a}–{a + 4}" for a in range(0, 80, 5)] + ["80 +"]
    men = [0] * len(groups)
    women = [0] * len(groups)
    for p in run.people:
        if p.death is not None:
            continue
        age = (run.days - p.birth) // run.year_days
        k = min(age // 5, len(groups) - 1)
        (women if p.sex == FEMALE else men)[k] += 1
    return groups, men, women


def nice_ticks(lo: float, hi: float, count: int = 5) -> list[float]:
    span = max(hi - lo, 1)
    raw = span / count
    mag = 10 ** math.floor(math.log10(raw))
    step = next(m * mag for m in (1, 2, 5, 10) if m * mag >= raw)
    first = math.floor(lo / step) * step
    return [first + i * step for i in range(int((hi - first) / step) + 2)]


# --------------------------------------------------------------- biographies

def mention(pid: int, by_id: dict[int, Person], prefix: str = "") -> str:
    """'Apana (n.º 5)' when the person has a name, else 'la n.º 5' / 'el n.º 5'.

    `prefix` is the preposition ("de", "con"...); it contracts with "el" as Spanish
    requires ("de el" -> "del").
    """
    other = by_id.get(pid)
    if other is not None and other.name:
        text = f"{html.escape(other.name)} (n.º {pid})"
        return f"{prefix} {text}" if prefix else text
    article = "la" if other is not None and other.sex == FEMALE else "el"
    if prefix == "de" and article == "el":
        return f"del n.º {pid}"
    return f"{prefix} {article} n.º {pid}" if prefix else f"{article} n.º {pid}"


def biography(run: Run, p: Person, by_id: dict[int, Person], kids_of: dict[int, list[Person]]) -> str:
    yd = run.year_days
    who = "mujer" if p.sex == FEMALE else "hombre"
    if p.name:
        parts = [f"<b>{html.escape(p.name)}</b> ({who} n.º {p.id})."]
    else:
        parts = [f"<b>{who.capitalize()} n.º {p.id}</b>."]
    if p.mother or p.father:
        parents = []
        if p.mother:
            parents.append(mention(p.mother, by_id, "de"))
        if p.father:
            parents.append(mention(p.father, by_id, "de"))
        parts.append(f"Nace en {year_text(run.year_of(p.birth))}, hija" if p.sex == FEMALE
                     else f"Nace en {year_text(run.year_of(p.birth))}, hijo")
        parts[-1] += " " + " y ".join(parents) + "."
    else:
        parts.append(f"Ya vive en el castro al empezar la simulación, con {(-p.birth) // yd} años.")
    kids = sorted(kids_of.get(p.id, []), key=lambda k: k.birth)
    if kids:
        others = sorted({(k.father if p.sex == FEMALE else k.mother) for k in kids} - {0})
        with_whom = " y ".join(mention(o, by_id) for o in others)
        survived = sum(1 for k in kids if k.death is None or k.death - k.birth >= 5 * yd)
        years = ", ".join(year_text(run.year_of(k.birth)) for k in kids)
        parts.append(f"Tiene {len(kids)} {'hijo' if len(kids) == 1 else 'hijos'} con {with_whom}, en {years}; "
                     f"{survived} {'pasa' if survived == 1 else 'pasan'} de los cinco años.")
    if p.death is None:
        parts.append(f"Sigue viva al final, con {(run.days - p.birth) // yd} años." if p.sex == FEMALE
                     else f"Sigue vivo al final, con {(run.days - p.birth) // yd} años.")
    else:
        age = (p.death - p.birth) // yd
        cause = run.causes.get(p.id, 0)
        how = " al dar a luz" if cause == MOTHER_CAUSE_CHILDBIRTH else ""
        when = f"a los {age} años" if age >= 1 else "antes de cumplir un año"
        parts.append(f"Muere en {year_text(run.year_of(p.death))}, {when}{how}.")
    return "<p>" + " ".join(parts) + "</p>"


def pick_biographies(run: Run, kids_of: dict[int, list[Person]]) -> list[Person]:
    yd = run.year_days
    born = [p for p in run.people if p.mother and p.birth > 0]
    picks: list[Person] = []
    # A woman born in the run with a complete life and several children.
    women = [p for p in born if p.sex == FEMALE and p.death is not None and len(kids_of.get(p.id, [])) >= 3]
    if women:
        picks.append(max(women, key=lambda p: (len(kids_of[p.id]), -p.id)))
    # A man born in the run who became a father.
    men = [p for p in born if p.sex == MALE and kids_of.get(p.id)]
    if men:
        picks.append(min(men, key=lambda p: p.id))
    # A woman who died in childbirth, if any.
    mothers = [p for p in run.people if run.causes.get(p.id) == MOTHER_CAUSE_CHILDBIRTH and p not in picks]
    if mothers:
        picks.append(mothers[0])
    # The oldest person who died during the run.
    dead = [p for p in run.people if p.death is not None and p not in picks]
    if dead:
        picks.append(max(dead, key=lambda p: (p.death - p.birth, -p.id)))
    return picks[:4]


# -------------------------------------------------------------------- report

def write_html(path: Path, runs: list[Run], castro: int) -> None:
    main = runs[0]
    m = measures(main)
    by_id = {p.id: p for p in main.people}
    kids_of: dict[int, list[Person]] = {}
    for p in main.people:
        for parent in (p.mother, p.father):
            if parent:
                kids_of.setdefault(parent, []).append(p)
    years = main.days // main.year_days

    body = []
    body.append(
        "<p>Simulación sin gráficos del núcleo del juego: un castro de "
        f"{castro} personas durante {years} años, desde {year_text(main.start_year)}, "
        "solo con la <b>demografía de fondo</b> de la biblia histórica (tabla de vida, parejas, "
        "lactancia y partos). Todavía no hay crisis, trabajo, comida ni casas: esas reglas "
        "dependen de las rondas 5 y 6 y del diseño de las personas (H1.1). Por eso la población crece "
        "despacio, como prevé la biblia sin crisis.</p>")
    body.append('<div class="tiles">'
                + hr.tile("Población", f"{m['start_pop']} → {m['end_pop']}",
                          f"Crecimiento medio {fmt('growth', m['growth'])} al año (biblia sin crisis: +0,44 %).")
                + hr.tile("Nacimientos y muertes", f"{m['births']} / {m['deaths']}",
                          f"En {years} años; {m['maternal']} madres murieron en el parto.")
                + hr.tile("Esperanza de vida al nacer", f"{fmt('e0', m['e0'])} años",
                          f"Quien llega a los 15 vive de media {fmt('e15', m['e15'])} años más.")
                + "</div>")

    body.append("<h2>Población a lo largo del tiempo</h2>")
    xs, ys = population_series(main)
    xs = [1 - x for x in xs]  # years before Christ: the axis reads 300, 290... a. C.
    ticks_x = [x for x in xs if (xs[0] - x) % 20 == 0]
    body.append(hr.line_chart(hr.LineChart(
        xs=xs, series=[hr.Series("Personas vivas", ys)], x_label="Año (a. C.)", y_label="Personas vivas",
        y_min=0, y_max=max(ys) * 1.1, y_ticks=nice_ticks(0, max(ys) * 1.1),
        x_ticks=ticks_x, x_tick_fmt="{:.0f}"), end_labels=False))

    body.append("<h2>Nacimientos y muertes por quinquenio</h2>")
    bx, births, deaths = births_deaths(main)
    if bx:
        top = max(max(births), max(deaths)) * 1.15
        bx = [1 - x for x in bx]
        body.append(hr.line_chart(hr.LineChart(
            xs=bx, series=[hr.Series("Nacimientos", births, slot=0), hr.Series("Muertes", deaths, slot=1, dashed=True)],
            x_label="Quinquenio que empieza en el año (a. C.)", y_label="Sucesos por quinquenio", y_min=0, y_max=top,
            y_ticks=nice_ticks(0, top), x_ticks=[x for x in bx if (bx[0] - x) % 20 == 0])))

    body.append("<h2>Pirámide de población al final</h2>")
    groups, men, women = pyramid(main)
    body.append(hr.pyramid_chart(groups, men, women, "Hombres", "Mujeres"))
    body.append('<p class="note">Con poca gente, la pirámide es irregular: cada barra son unas pocas personas.</p>')

    body.append("<h2>Comparación con la biblia histórica</h2>")
    rows = []
    for key, label, unit, lo, hi, ref in TARGETS:
        rows.append([label, fmt(key, m[key]), ref, status(inside(key, m[key]))])
    body.append('<div class="scroll">' + hr.data_table(["Medida", "Simulación", "Biblia (rango)", "Estado"], rows)
                + "</div>")
    body.append(f'<p class="note">Hijos por mujer: media de las {m["children_n"]} mujeres cuya vida fértil '
                "entera cabe en la simulación. Las medidas de una sola partida pequeña tienen mucho ruido; "
                "el criterio de H1.4, abajo, junta varias partidas. Rangos de "
                "<code>docs/historia/04-hierro-castreno/sociedad-y-demografia.md</code> [RECONSTRUCCIÓN].</p>")

    if len(runs) > 1:
        check = check_h14(runs)
        body.append(f"<h2>Criterio del hito H1.4 con {len(runs)} partidas</h2>")
        body.append(
            "<p>El criterio (ADR 0008) tiene tres partes: en cada partida sin crisis, que la aldea no se "
            "extinga ni se dispare (que acabe con entre la mitad y el triple de su población inicial; al "
            "menos el 95 % de las partidas); en el conjunto de todas las partidas, que cada medida de la "
            "biblia quede en su rango; y ningún caso absurdo (hijos concebidos por menores de 18 años, que la regla de contenido prohíbe; hijos concebidos tras "
            "morir el padre, parejas entre padres e hijos…).</p>")
        share = f"{check.per_run_share * 100:.0f} %"
        body.append('<div class="tiles">'
                    + hr.tile("Partidas que ni se extinguen ni se disparan",
                              f"{check.stable} de {check.runs}",
                              f"{share}; se pide al menos el 95 %. Extinguidas: {check.extinct}.")
                    + hr.tile("Medidas del conjunto dentro de rango",
                              f"{len(check.pooled_ok)} de {len(TARGETS)}",
                              "Todas las partidas juntas, como una sola población.")
                    + hr.tile("Casos absurdos", str(len(check.absurd)), "Se pide cero.")
                    + "</div>")
        rows = [[label, fmt(key, check.pooled[key]), ref, status(inside(key, check.pooled[key]))]
                for key, label, unit, lo, hi, ref in TARGETS]
        body.append('<div class="scroll">' + hr.data_table(
            ["Medida (todas las partidas)", "Simulación", "Biblia (rango)", "Estado"], rows) + "</div>")
        if check.absurd:
            body.append("<p>Casos absurdos encontrados: " + "; ".join(check.absurd[:20]) + ".</p>")
        growths = [measures(run)["growth"] for run in runs]
        growths = [g for g in growths if g == g]
        if len(growths) > 1:
            spread = f"{statistics.stdev(growths) * 100:.1f}".replace(".", ",")
            body.append(
                f'<p class="note">El crecimiento medio de cada partida varía unos ±{spread} puntos al año '
                "(desviación típica) por puro azar: en una aldea pequeña, unos pocos nacimientos o muertes "
                "de más cambian mucho la cuenta. Cuanto menor es la aldea, más partidas se salen del rango "
                "de la biblia, que es una media de largo plazo. Por eso ese rango se mide en el conjunto "
                "de partidas (ADR 0008).</p>")

        rows = []
        for run in runs:
            mm = measures(run)
            rows.append([str(run.seed), f"{mm['start_pop']} → {mm['end_pop']}", fmt("growth", mm["growth"]),
                         fmt("e0", mm["e0"]), fmt("infant", mm["infant"]), fmt("children", mm["children"]),
                         status(run_is_stable(mm))])
        body.append("<details><summary>Ver cada partida</summary>")
        body.append('<p class="note">El estado de cada fila mira solo que la aldea ni se extinga ni se dispare. Las demás '
                    "medidas de una aldea pequeña tienen mucho ruido (pocos nacimientos y pocas mujeres que "
                    "lleguen a los 50 dentro de la partida), por eso se juzgan con todas las partidas juntas.</p>")
        body.append('<div class="scroll">' + hr.data_table(
            ["Semilla", "Población", "Crecimiento", "e0", "Mortalidad 1.er año", "Hijos por mujer",
             "Extinción y crecimiento"], rows) + "</div></details>")

    body.append("<h2>Biografías de ejemplo</h2>")
    body.append('<p class="note">Los nombres salen de la lista de nombres atestiguados en inscripciones latinas del '
                "noroeste (época romana). Darlos a gente de la Edad del Hierro es una reconstrucción: es probable que "
                "se usaran antes, pero no está escrito. Cómo se elige el nombre de cada niño (por un abuelo, por el "
                "linaje…) queda para el diseño de las personas; por ahora se sortea entre los de su sexo.</p>")
    for p in pick_biographies(main, kids_of):
        body.append(biography(main, p, by_id, kids_of))

    body.append("<h2>Cómo se ha hecho</h2>")
    body.append(
        "<p>Cada persona tiene una fecha de muerte «de fondo» sacada de la tabla de vida de la biblia; "
        "las mujeres forman pareja hacia los 19 años, nunca antes de los 18 (regla de contenido, ADR 0011), "
        "con el hombre libre de edad más parecida a la preferida (tres años más que ella), nunca con un "
        "hermano, padre o hijo; el primer hijo llega "
        "unos 18 meses después y los siguientes cada 42 meses, o 30 si el anterior muere lactante. "
        "Un 1 % de los partos acaba con la muerte de la madre; la mitad de las viudas busca nueva pareja. "
        "Todo sale de <code>data/demografia.json</code>, con su certeza y sus fuentes. Es una regla "
        "provisional (ADR 0007): las reglas definitivas de parejas, familia y residencia se deciden en H1.1.</p>")
    timed = [r.seconds for r in runs if r.seconds is not None]
    if timed:
        body.append("<h2>Rendimiento</h2>")
        body.append(
            f"<p>Cada partida de {years} años de un castro de {castro} personas tardó de media "
            f"<b>{sum(timed) / len(timed):.3f} s</b> (la más lenta, {max(timed):.3f} s), contando el arranque "
            "del programa y la escritura de la exportación. El objetivo de H1.7 es que 100 años tarden menos "
            "de 60 s en la nube. Hoy solo funciona la demografía de fondo: la cifra subirá con cada sistema "
            "nuevo (trabajo, comida, relaciones) y este apartado sirve para vigilarla.</p>")
    body.append(f'<p class="note">Reproducir: <code>python3 tools/informe_simulacion.py --semilla {main.seed} '
                f'--castro {castro} --anios {years} --partidas {len(runs)}</code>. '
                "Misma semilla, mismo resultado en cualquier ordenador.</p>")

    page = hr.page("Simulación de un castro: demografía de fondo",
                   f"Semilla {main.seed} · {castro} personas · {years} años desde {year_text(main.start_year)}",
                   "".join(body))
    path.write_text(page, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--semilla", type=int, default=42)
    parser.add_argument("--castro", type=int, default=150)
    parser.add_argument("--anios", type=int, default=100)
    parser.add_argument("--inicio-ac", type=int, default=300, help="año de inicio antes de Cristo")
    parser.add_argument("--partidas", type=int, default=1, help="número de semillas (semilla, semilla+1, ...)")
    parser.add_argument("--galsim", help="ruta del ejecutable galsim")
    parser.add_argument("--exportacion", help="usar una exportación JSON ya hecha en vez de ejecutar galsim")
    parser.add_argument("--html", default=str(ROOT / "docs" / "informes" / "simulacion.html"))
    parser.add_argument("--comprobar", action="store_true",
                        help="salir con código 1 si no se cumple el criterio demográfico de H1.4")
    args = parser.parse_args()

    if args.exportacion:
        runs = [load_export(Path(args.exportacion))]
        castro = sum(1 for p in runs[0].people if alive_on(p, 0))
    else:
        galsim = find_galsim(args.galsim)
        runs = []
        with tempfile.TemporaryDirectory() as tmp:
            for k in range(args.partidas):
                runs.append(run_galsim(galsim, args.semilla + k, args.castro, args.anios, args.inicio_ac,
                                       Path(tmp) / f"sim_{k}.json"))
        castro = args.castro
    write_html(Path(args.html), runs, castro)
    m = measures(runs[0])
    print(f"Informe: {args.html}")
    timed = [r.seconds for r in runs if r.seconds is not None]
    if timed:
        print(f"  tiempo medio por partida: {sum(timed) / len(timed):.3f} s (máximo {max(timed):.3f} s)")
    for key, label, *_ in TARGETS:
        print(f"  {label}: {fmt(key, m[key])} ({status(inside(key, m[key]))})")
    if len(runs) > 1 or args.comprobar:
        check = check_h14(runs)
        print(f"Criterio H1.4 con {check.runs} partidas:")
        print(f"  ni extinguidas ni disparadas (entre la mitad y el triple): {check.stable} de {check.runs} "
              f"({check.per_run_share * 100:.0f} %, se pide ≥ 95 %)")
        print(f"  medidas del conjunto dentro de rango: {len(check.pooled_ok)} de {len(TARGETS)}"
              + (f" (fuera: {', '.join(check.pooled_bad)})" if check.pooled_bad else ""))
        print(f"  casos absurdos: {len(check.absurd)}")
        for text in check.absurd[:10]:
            print(f"    - {text}")
        print("  CUMPLE" if check.passed else "  NO CUMPLE")
        if args.comprobar and not check.passed:
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
