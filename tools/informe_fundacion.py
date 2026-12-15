#!/usr/bin/env python3
"""Readable report of the starting situation of the game: the founding of
Castrolandín by a group from Alto do Castro (ADR 0009 and 0010).

Runs `galsim --alto N --grupo M` for several seeds, reads the JSON exports and
writes a self-contained HTML page: who leaves and who stays (ages and families
of the main seed, with their names), the kin left behind, the population of the
two castros over the following decades (median and spread of all seeds), and
the unions and moves between them.

It is an analysis tool: floating point is fine here. Standard library only.

Usage:
    python3 tools/informe_fundacion.py                       # docs/informes/fundacion.html
    python3 tools/informe_fundacion.py --partidas 50 --anios 50 --alto 70 --grupo 28
"""

from __future__ import annotations

import argparse
import html
import json
import statistics
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import html_report as hr  # noqa: E402
from informe_simulacion import ROOT, find_galsim, nice_ticks, year_text  # noqa: E402

# sim/include/galsim/event_kinds.hpp
KIND_BIRTH, KIND_DEATH, KIND_UNION, KIND_FOUNDED, KIND_MOVE = 1, 2, 3, 4, 5
REASON_UNION, REASON_FOLLOWS, REASON_FOUNDING = 1, 2, 3
FEMALE = 0


@dataclass
class Person:
    id: int
    sex: int
    birth: int
    death: int | None
    mother: int
    father: int
    partner: int
    name: str | None
    home: int  # at the end of the run
    moves: list[tuple[int, int, int, int]] = field(default_factory=list)  # (day, origin, destination, reason)

    def alive_on(self, day: int) -> bool:
        return self.birth <= day and (self.death is None or self.death > day)

    def home_on(self, day: int) -> int:
        """Settlement where the person lived at the end of `day`."""
        home = self.home
        for move_day, origin, _dest, _reason in reversed(self.moves):
            if move_day > day:
                home = origin
        return home


@dataclass
class Run:
    seed: int
    start_year: int     # astronomical year of the world calendar (start of the history)
    start_day: int      # departure day: the game starts here
    days: int
    year_days: int
    settlements: dict[int, str]
    people: list[Person]
    unions: list[tuple[int, int, int, int]]  # (day, woman, man, settlement)

    def age_on(self, p: Person, day: int) -> int:
        return (day - p.birth) // self.year_days

    def partner_on(self, p: Person, day: int) -> int:
        """Partner of `p` on `day` (unions last until one of the two dies)."""
        by_id = {q.id: q for q in self.people}
        partner = 0
        for u_day, woman, man, _home in self.unions:
            if u_day > day or p.id not in (woman, man):
                continue
            other = man if p.id == woman else woman
            if by_id[other].alive_on(day) and p.alive_on(day):
                partner = other
        return partner

    def living_in(self, home: int, day: int) -> list[Person]:
        return [p for p in self.people if p.alive_on(day) and p.home_on(day) == home]


def load_export(path: Path) -> Run:
    doc = json.loads(path.read_text(encoding="utf-8"))
    fields = doc["personas_campos"]
    people = []
    for row in doc["personas"]:
        r = dict(zip(fields, row))
        people.append(Person(r["id"], r["sexo"], r["nacimiento"], r["muerte"], r["madre"], r["padre"],
                             r["pareja"], r.get("nombre"), r.get("asentamiento", 0)))
    by_id = {p.id: p for p in people}
    unions = []
    for day, kind, subject, obj, value in doc["sucesos"]:
        if kind == KIND_MOVE:
            by_id[subject].moves.append((day, value & 0xFFFFFFFF, obj, value >> 32))
        elif kind == KIND_UNION:
            unions.append((day, subject, obj, value))
    settlements = {row[0]: row[1] for row in doc["asentamientos"]}
    return Run(doc["semilla"], doc["anio_inicio"], doc["dia_inicio_partida"], doc["dias"], doc["dias_por_anio"],
               settlements, people, unions)


def run_galsim(galsim: Path, seed: int, args, out: Path) -> Run:
    cmd = [str(galsim), "--seed", str(seed), "--start-bce", str(args.inicio_ac), "--years", str(args.anios),
           "--alto", str(args.alto), "--grupo", str(args.grupo), "--historia", str(args.historia),
           "--exportar", str(out)]
    subprocess.run(cmd, check=True, capture_output=True, text=True)
    run = load_export(out)
    run.seed = seed  # the export holds the seed of the history actually used, derived from this one
    return run


# ------------------------------------------------------------------ analysis

MOTHER, FOUNDED = 1, 2  # settlement ids of the founding scenario


def families_of_group(run: Run) -> list[list[Person]]:
    """The departing group split into families: couples or single adults with
    the children who left with them (as the scenario builds them)."""
    day = run.start_day
    leaving = [p for p in run.people if any(m[0] == day and m[3] == REASON_FOUNDING for m in p.moves)]
    ids = {p.id for p in leaving}
    by_id = {p.id: p for p in run.people}
    dependent = 14 * run.year_days
    heads: dict[int, list[Person]] = {}
    children = []
    for p in leaving:
        if day - p.birth < dependent:
            children.append(p)
            continue
        partner = run.partner_on(p, day)
        partner = partner if partner in ids else 0
        key = min(p.id, partner) if partner else p.id
        heads.setdefault(key, []).append(p)
    for c in children:
        parent = c.mother if c.mother in ids else c.father
        key = next((k for k, members in heads.items() if any(m.id == parent for m in members)), None)
        if key is None:
            heads.setdefault(c.id, []).append(c)
        else:
            heads[key].append(c)
    families = [sorted(m, key=lambda p: (day - p.birth < dependent, p.birth)) for m in heads.values()]
    families.sort(key=lambda f: f[0].id)
    return families


def person_text(run: Run, p: Person, day: int) -> str:
    name = html.escape(p.name) if p.name else f"n.º {p.id}"
    return f"{name} ({run.age_on(p, day)})"


def kin_left_behind(run: Run) -> list[str]:
    """Sentences about parents and siblings who stay in Alto do Castro."""
    day = run.start_day
    by_id = {p.id: p for p in run.people}
    out = []
    for p in run.people:
        if not p.alive_on(day) or p.home_on(day) != FOUNDED or run.age_on(p, day) < 14:
            continue
        ties = []
        for parent_id, word in ((p.mother, "su madre"), (p.father, "su padre")):
            parent = by_id.get(parent_id)
            if parent and parent.alive_on(day) and parent.home_on(day) == MOTHER:
                ties.append(f"{word}, {person_text(run, parent, day)}")
        siblings = [q for q in run.people if q.id != p.id and q.alive_on(day) and q.home_on(day) == MOTHER
                    and ((p.mother and q.mother == p.mother) or (p.father and q.father == p.father))]
        if siblings:
            word = "sus hermanos" if len(siblings) > 1 else ("su hermana" if siblings[0].sex == FEMALE
                                                              else "su hermano")
            ties.append(f"{word} " + ", ".join(person_text(run, q, day) for q in siblings[:3]))
        if ties:
            out.append(f"<b>{person_text(run, p, day)}</b> deja en Alto do Castro a " + " y a ".join(ties) + ".")
    return out


KIN_ORDER = ["hermanos o medio hermanos", "tío o tía y sobrina o sobrino", "primos hermanos",
             "tío o tía abuelos", "primos segundos", "sin parentesco cercano"]


def kinship(by_id: dict[int, Person], a: int, b: int) -> str:
    """Closest kinship between two people, from the recorded parents."""

    def parents(pid: int) -> set[int]:
        p = by_id.get(pid)
        return {x for x in (p.mother, p.father) if x} if p else set()

    def up(ids: set[int]) -> set[int]:
        return set().union(*(parents(i) for i in ids)) if ids else set()

    pa, pb = parents(a), parents(b)
    ga, gb = up(pa), up(pb)
    if pa & pb:
        return KIN_ORDER[0]
    if (pa & gb) or (pb & ga):
        return KIN_ORDER[1]
    if ga & gb:
        return KIN_ORDER[2]
    if (pa & up(gb)) or (pb & up(ga)):
        return KIN_ORDER[3]
    if up(ga) & up(gb):
        return KIN_ORDER[4]
    return KIN_ORDER[5]


def series(run: Run, home: int, years: int) -> list[int]:
    return [len(run.living_in(home, run.start_day + y * run.year_days)) for y in range(years + 1)]


def quantile(values: list[float], q: float) -> float:
    s = sorted(values)
    k = (len(s) - 1) * q
    lo = int(k)
    hi = min(lo + 1, len(s) - 1)
    return s[lo] + (s[hi] - s[lo]) * (k - lo)


def age_groups(run: Run, people: list[Person], day: int) -> list[int]:
    counts = [0] * 9
    for p in people:
        counts[min(run.age_on(p, day) // 10, 8)] += 1
    return counts


# ---------------------------------------------------------------------- page

def write_html(path: Path, runs: list[Run], args) -> None:
    main = runs[0]
    day = main.start_day
    years = args.anios
    group = main.living_in(FOUNDED, day)
    stay = main.living_in(MOTHER, day)
    families = families_of_group(main)

    body = [
        "<p>Así empieza la partida (decisiones del director de las rondas 3 y 4, ADR 0009): un grupo de "
        "familias sale de <b>Alto do Castro</b> y funda <b>Castrolandín</b> el primer día de la primavera del "
        f"{year_text(main.start_year + (day // main.year_days))} Para que haya familias de verdad, el núcleo "
        f"simula antes {args.historia} años de Alto do Castro con las mismas reglas del juego. Después, los dos "
        "castros siguen viviendo en paralelo: nacen, mueren, forman parejas entre ellos y se mudan.</p>",
        '<p class="note">Todavía <b>no hay crisis, trabajo, comida, casas ni conflictos</b>; solo la demografía '
        f"de fondo. Los tamaños ({args.alto} personas en Alto do Castro antes de la salida, {args.grupo} que se "
        "van) son los que decidiste en la ronda 5 (ADR 0016). Quién puede irse (familias jóvenes enteras) es una "
        "propuesta del documento de diseño de personas, pendiente de tu visto bueno.</p>",
    ]

    unions_across = [sum(1 for u in r.unions if u[0] > r.start_day and any(
        m[0] == u[0] and m[3] == REASON_UNION for pid in (u[1], u[2]) for m in next(
            p for p in r.people if p.id == pid).moves)) for r in runs]
    unions_total = [sum(1 for u in r.unions if u[0] > r.start_day) for r in runs]
    end_landin = [series(r, FOUNDED, years)[-1] for r in runs]
    end_alto = [series(r, MOTHER, years)[-1] for r in runs]
    body.append('<div class="tiles">'
                + hr.tile("Salen de Alto do Castro", f"{len(group)} personas",
                          f"{len(families)} familias; se quedan {len(stay)}.")
                + hr.tile(f"Dentro de {years} años (mediana de {len(runs)} partidas)",
                          f"{statistics.median(end_landin):.0f} y {statistics.median(end_alto):.0f}",
                          "Personas en Castrolandín y en Alto do Castro.")
                + hr.tile("Parejas entre los dos castros",
                          f"{sum(unions_across) / max(sum(unions_total), 1) * 100:.0f} %",
                          f"De las parejas formadas en {years} años, en todas las partidas.")
                + "</div>")

    body.append("<h2>Las familias que se van (partida de la semilla " f"{main.seed})</h2>")
    rows = []
    for k, family in enumerate(families, 1):
        adults = [p for p in family if run_age(main, p, day) >= 14]
        kids = [p for p in family if run_age(main, p, day) < 14]
        rows.append([str(k), " y ".join(person_text(main, p, day) for p in adults),
                     ", ".join(person_text(main, p, day) for p in kids) or "—"])
    body.append('<div class="scroll">' + table_html(["Familia", "Adultos (edad)", "Hijos pequeños (edad)"], rows)
                + "</div>")
    body.append('<p class="note">Nombres sorteados de la lista documentada (<code>data/nombres.json</code>); '
                "darlos en esta época es una reconstrucción.</p>")

    body.append("<h2>Quién se va y quién se queda, por edades</h2>")
    groups = ["0–9", "10–19", "20–29", "30–39", "40–49", "50–59", "60–69", "70–79", "80 +"]
    left = age_groups(main, stay, day)
    right = age_groups(main, group, day)
    body.append(hr.pyramid_chart(groups, [float(v) for v in left], [float(v) for v in right],
                                 "Se quedan en Alto do Castro", "Se van a Castrolandín"))
    body.append('<p class="note">Se van familias jóvenes con sus hijos; los mayores se quedan.</p>')

    ties = kin_left_behind(main)
    if ties:
        body.append("<h2>Lo que dejan atrás</h2>")
        body.append("<p>Los dos castros empiezan unidos por el parentesco, como decidiste: "
                    f"{len(ties)} de los mayores de 14 años que se van dejan padres o hermanos en Alto do "
                    "Castro. Algunos ejemplos:</p><ul>"
                    + "".join(f"<li>{t}</li>" for t in ties[:6]) + "</ul>")

    body.append(f"<h2>Los dos castros durante {years} años</h2>")
    xs = list(range(years + 1))
    med = {}
    for home in (FOUNDED, MOTHER):
        all_series = [series(r, home, years) for r in runs]
        med[home] = [statistics.median(s[y] for s in all_series) for y in xs]
        med[(home, "lo")] = [quantile([s[y] for s in all_series], 0.1) for y in xs]
        med[(home, "hi")] = [quantile([s[y] for s in all_series], 0.9) for y in xs]
    top = max(max(med[(FOUNDED, "hi")]), max(med[(MOTHER, "hi")])) * 1.1
    body.append(hr.line_chart(hr.LineChart(
        xs=xs, series=[hr.Series("Castrolandín (mediana)", med[FOUNDED], slot=0),
                       hr.Series("Alto do Castro (mediana)", med[MOTHER], slot=1, dashed=True)],
        x_label="Años desde la fundación", y_label="Personas vivas", y_min=0, y_max=top,
        y_ticks=nice_ticks(0, top), x_ticks=[x for x in xs if x % 10 == 0])))
    rows = [[f"{y}", f"{med[FOUNDED][y]:.0f}", f"{med[(FOUNDED, 'lo')][y]:.0f}–{med[(FOUNDED, 'hi')][y]:.0f}",
             f"{med[MOTHER][y]:.0f}", f"{med[(MOTHER, 'lo')][y]:.0f}–{med[(MOTHER, 'hi')][y]:.0f}"]
            for y in xs if y % 10 == 0]
    body.append("<p>Mediana y, entre paréntesis, el 80 % central de las partidas (sin crisis todavía):</p>"
                + '<div class="scroll">' + table_html(
                    ["Años", "Castrolandín", "(10–90 %)", "Alto do Castro", "(10–90 %)"], rows) + "</div>")
    extinct = sum(1 for s in end_landin if s == 0)
    body.append(f'<p class="note">Castrolandín se extingue en {extinct} de {len(runs)} partidas. Con unas 28 '
                "personas, la suerte pesa mucho; las crisis (ADR 0016) aún no están en la simulación.</p>")

    moves = [m for r in runs for p in r.people for m in p.moves if m[0] > r.start_day]
    by_reason = {REASON_UNION: 0, REASON_FOLLOWS: 0}
    for m in moves:
        if m[3] in by_reason:
            by_reason[m[3]] += 1
    body.append("<h2>Mudanzas entre los dos castros</h2>")
    body.append(f"<p>En {len(runs)} partidas de {years} años: {by_reason[REASON_UNION]} personas se mudaron "
                f"para vivir con su pareja y {by_reason[REASON_FOLLOWS]} niños se fueron con su padre o su madre. "
                "La pareja suele irse a vivir con la familia de él y a veces con la de ella (60/40, decisión 0012): "
                "dónde vivían las parejas no se sabe y es una reconstrucción.</p>")

    kin_counts = {k: 0 for k in KIN_ORDER}
    birth_counts = {k: 0 for k in KIN_ORDER}
    for r in runs:
        people_by_id = {q.id: q for q in r.people}
        for day_u, woman, man, _home in r.unions:
            if day_u > r.start_day:
                kin_counts[kinship(people_by_id, woman, man)] += 1
        for q in r.people:
            if q.birth > r.start_day and q.mother and q.father:
                birth_counts[kinship(people_by_id, q.mother, q.father)] += 1
    total_unions = sum(kin_counts.values())
    total_births = sum(birth_counts.values())
    if total_unions:
        def share(v: int, total: int) -> str:
            return f"{100 * v / total:.1f} %".replace(".", ",") if total else "—"

        body.append("<h2>Parentesco de las parejas</h2>")
        rows = [[k, str(kin_counts[k]), share(kin_counts[k], total_unions), str(birth_counts[k]),
                 share(birth_counts[k], total_births)] for k in KIN_ORDER]
        body.append('<div class="scroll">' + hr.data_table(
            ["Parentesco más cercano", "Parejas", "% de parejas", "Nacidos de padres así", "% de nacidos"], rows)
            + "</div>")
        body.append(f'<p class="note">Parejas formadas y niños nacidos después de la salida del grupo, en {len(runs)} '
                    "partidas. El porcentaje de nacidos es el que se compara con el ADN antiguo, que da en torno a un "
                    "3 % de personas hijas de primos hermanos o parientes más cercanos (un solo estudio, sin "
                    "verificar). Nunca se forman parejas en línea directa, entre hermanos o medio hermanos, entre tío o tía y "
                    "sobrina o sobrino, ni entre padrastro o madrastra e hijastros o suegros y yernos o nueras; los "
                    "primos hermanos y los tíos abuelos solo se eligen si ese año no hay otro candidato válido "
                    "(decisión del director, <code>docs/decisiones/0018-relaciones-parejas-cooperacion-y-huerfanos.md</code>, con la investigación en "
                    "<code>docs/historia/04-hierro-castreno/parentesco-y-parejas.md</code>). Solo se simulan dos "
                    "castros, así que hay menos parejas posibles que en la realidad; y de quienes vivían antes de la "
                    "historia simulada no se conocen los padres, así que el parentesco lejano sale por debajo del "
                    "real.</p>")

    title = "La fundación de Castrolandín"
    subtitle = (f"Simulación sin gráficos del núcleo · {len(runs)} partidas de {years} años desde la primavera del "
                f"{year_text(main.start_year + day // main.year_days)} · semilla principal {main.seed}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(hr.page(title, subtitle, "".join(body)), encoding="utf-8")


def run_age(run: Run, p: Person, day: int) -> int:
    return run.age_on(p, day)


def table_html(header: list[str], rows: list[list[str]]) -> str:
    """Like html_report.data_table, but cells may hold names already escaped."""
    out = ["<table><thead><tr>", "".join(f"<th>{html.escape(h)}</th>" for h in header), "</tr></thead><tbody>"]
    for row in rows:
        out.append("<tr>" + "".join(f'<td style="white-space:normal">{c}</td>' for c in row) + "</tr>")
    out.append("</tbody></table>")
    return "".join(out)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--semilla", type=int, default=42)
    parser.add_argument("--partidas", type=int, default=50)
    parser.add_argument("--anios", type=int, default=50)
    parser.add_argument("--alto", type=int, default=70, help="personas en Alto do Castro antes de la salida")
    parser.add_argument("--grupo", type=int, default=28, help="personas que salen a fundar Castrolandín")
    parser.add_argument("--historia", type=int, default=30, help="años de historia previa")
    parser.add_argument("--inicio-ac", type=int, default=300, help="año de la fundación antes de Cristo")
    parser.add_argument("--galsim", help="ruta del ejecutable galsim")
    parser.add_argument("--html", default=str(ROOT / "docs" / "informes" / "fundacion.html"))
    args = parser.parse_args()

    galsim = find_galsim(args.galsim)
    runs = []
    with tempfile.TemporaryDirectory() as tmp:
        for k in range(args.partidas):
            runs.append(run_galsim(galsim, args.semilla + k, args, Path(tmp) / f"f_{k}.json"))
    write_html(Path(args.html), runs, args)
    main_run = runs[0]
    print(f"Informe: {args.html}")
    print(f"  salen {len(main_run.living_in(FOUNDED, main_run.start_day))} personas en "
          f"{len(families_of_group(main_run))} familias (semilla {main_run.seed})")
    ends = [len(r.living_in(FOUNDED, r.start_day + args.anios * r.year_days)) for r in runs]
    print(f"  Castrolandín a los {args.anios} años: mediana {statistics.median(ends):.0f}, "
          f"extinguido en {sum(1 for e in ends if e == 0)} de {len(runs)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
