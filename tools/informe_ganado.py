#!/usr/bin/env python3
"""Página del crecimiento de los rebaños (data/ganado_ciclo.json).

Calcula cuánto crecería cada rebaño si nadie sacrificara ni faltara forraje,
con el valor propuesto de cada parámetro y con los extremos de su rango, y
escribe docs/informes/ganado.html. Modelo por edades año a año (matriz de
Leslie) que cuenta solo hembras. Solo usa la biblioteca estándar.

Uso: python3 tools/informe_ganado.py [--html RUTA] [--comprobar]
--comprobar sale con error si el vacuno con los valores propuestos no crece
entre un 0 y un 6 % al año (§7.1 de ganado-rebanos-y-manejo.md).
"""
from __future__ import annotations

import argparse
import json
import math
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import html_report as hr  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DOC = "docs/historia/04-hierro-castreno/ganado-rebanos-y-manejo.md"
FEMALE_SHARE = 0.5  # Half of the young are female (game balance, no source).
START_FEMALES = 10
YEARS = 20

EXTRA_CSS = """
<style>
.chart.range { min-width: 0; max-width: 520px; }
.range .zero { stroke: var(--axis); stroke-width: 1.5; }
.range .gridline { stroke: var(--grid); }
.range .span { stroke: var(--series-1); stroke-width: 2; stroke-linecap: round; }
.range .end { fill: var(--surface); stroke: var(--series-1); stroke-width: 2; }
.range .mid { fill: var(--series-1); stroke: var(--surface); stroke-width: 2; }
.range text { fill: var(--text-2); font-size: 14px; }
.range .row-label { fill: var(--text); font-size: 15px; }
.range .value { fill: var(--text); font-size: 15px; font-weight: 600; }
.key { display: flex; flex-wrap: wrap; gap: 16px; font-size: .9rem; margin: 4px 0 12px; align-items: center; }
.key svg { vertical-align: middle; margin-right: 6px; }
</style>
"""

NAMES = {"vacuno": "Vacas", "ovino": "Ovejas", "caprino": "Cabras", "porcino": "Cerdas", "caballo": "Yeguas"}


@dataclass
class Param:
    value: float
    low: float
    high: float

    def pick(self, scenario: str, more_is_better: bool) -> float:
        if scenario == "propuesto":
            return self.value
        good = scenario == "abundante"
        return self.high if good == more_is_better else self.low


@dataclass
class Result:
    r0: float       # Daughters raised per female over her life.
    growth: float   # Yearly growth rate of the female herd (0.05 = 5 %).


def load_life_history() -> tuple[list[str], dict[str, dict[str, Param]]]:
    species = [r["id"] for r in json.loads((ROOT / "data" / "ganado.json").read_text(encoding="utf-8"))["registros"]]
    doc = json.loads((ROOT / "data" / "ganado_ciclo.json").read_text(encoding="utf-8"))
    table: dict[str, dict[str, Param]] = {}
    for rec in doc["registros"]:
        value = float(rec["valor"])
        table.setdefault(rec["especie"], {})[rec["parametro"]] = Param(
            value, float(rec.get("minimo", value)), float(rec.get("maximo", value)))
    return [s for s in species if s in table], table


def leslie(births: float, young: float, first: float, end: float, juvenile: float, adult: float) -> Result:
    """Female-only yearly model. Class a holds females aged a to a+1; a female
    breeds in the part of that year that falls between `first` and `end`."""
    classes = max(1, math.ceil(end))
    fertility = [births * young * FEMALE_SHARE * max(0.0, min(a + 1, end) - max(a, first)) for a in range(classes)]
    survival = [1 - juvenile] + [1 - adult] * (classes - 1)
    alive, r0 = 1.0, 0.0
    for a in range(classes):
        r0 += alive * fertility[a]
        alive *= survival[a]
    herd, rate = [1.0] * classes, 1.0
    for _ in range(4000):
        nxt = [sum(f * n for f, n in zip(fertility, herd))] + [herd[a] * survival[a] for a in range(classes - 1)]
        total = sum(nxt)
        rate = total / sum(herd)
        herd = [n / total for n in nxt]
    return Result(r0, rate - 1)


def scenario_result(p: dict[str, Param], scenario: str) -> Result:
    return leslie(p["partos_por_hembra_anio"].pick(scenario, True), p["crias_por_parto"].pick(scenario, True),
                  p["primer_parto"].pick(scenario, False), p["fin_cria"].value,
                  p["mortalidad_primer_anio"].pick(scenario, False), p["mortalidad_adulta_anio"].pick(scenario, False))


def break_even_mortality(p: dict[str, Param]) -> float:
    """Yearly mortality, equal at every age, that keeps the herd stable."""
    low, high = 0.0, 0.999
    for _ in range(60):
        mid = (low + high) / 2
        res = leslie(p["partos_por_hembra_anio"].value, p["crias_por_parto"].value, p["primer_parto"].value,
                     p["fin_cria"].value, mid, mid)
        low, high = (mid, high) if res.growth > 0 else (low, mid)
    return (low + high) / 2


def pct(x: float, signed: bool = True) -> str:
    text = f"{abs(100 * x):.0f} %" if abs(x) >= 0.095 else f"{abs(100 * x):.1f} %"
    text = text.replace(".", ",")
    if not signed:
        return text
    return ("+" if x > 0 else "−" if x < 0 else "") + text


def num(x: float, digits: int = 1) -> str:
    return f"{x:.{digits}f}".replace(".", ",")


def doubling_text(growth: float) -> str:
    if abs(growth) < 0.002:
        return "estable"
    years = math.log(2) / abs(math.log(1 + growth))
    return f"se dobla en {years:.0f} años" if growth > 0 else f"se reduce a la mitad en {years:.0f} años"


def range_chart(rows: list[tuple[str, Result, Result, Result]]) -> str:
    width, row_h, left, right, top = 400, 56, 66, 14, 30
    height = top + row_h * len(rows) + 48
    lo = min(-0.15, min(r[1].growth for r in rows) - 0.02)
    hi = max(0.5, max(r[3].growth for r in rows) + 0.02)
    lo, hi = math.floor(lo * 10) / 10, math.ceil(hi * 10) / 10

    def sx(g: float) -> float:
        return left + (g - lo) / (hi - lo) * (width - left - right)

    parts = [f'<svg viewBox="0 0 {width} {height}" role="img" '
             f'aria-label="Crecimiento anual de cada rebaño, del forraje escaso al abundante">']
    tick = lo
    while tick <= hi + 1e-9:
        x = sx(tick)
        cls = "zero" if abs(tick) < 1e-9 else "gridline"
        parts.append(f'<line class="{cls}" x1="{x:.1f}" x2="{x:.1f}" y1="{top - 8}" y2="{height - 42}"/>')
        label = f"{100 * tick:+.0f}".replace("-", "−") if abs(tick) > 1e-9 else "0"
        parts.append(f'<text x="{x:.1f}" y="{height - 24}" text-anchor="middle">{label}</text>')
        tick = round(tick + 0.1, 10)
    parts.append(f'<text x="{(left + width - right) / 2:.1f}" y="{height - 4}" text-anchor="middle">'
                 f'crecimiento al año (%)</text>')
    for i, (label, scarce, proposed, abundant) in enumerate(rows):
        y = top + row_h * i + row_h / 2
        tip = (f"{label}: {pct(scarce.growth)} con forraje escaso, {pct(proposed.growth)} con los valores propuestos, "
               f"{pct(abundant.growth)} con forraje abundante")
        parts.append(f'<g><title>{hr._esc(tip)}</title>')
        parts.append(f'<text class="row-label" x="{left - 10}" y="{y + 5:.1f}" text-anchor="end">{hr._esc(label)}</text>')
        parts.append(f'<line class="span" x1="{sx(scarce.growth):.1f}" x2="{sx(abundant.growth):.1f}" '
                     f'y1="{y:.1f}" y2="{y:.1f}"/>')
        for res in (scarce, abundant):
            parts.append(f'<circle class="end" cx="{sx(res.growth):.1f}" cy="{y:.1f}" r="5"/>')
        parts.append(f'<circle class="mid" cx="{sx(proposed.growth):.1f}" cy="{y:.1f}" r="7"/>')
        parts.append(f'<text class="value" x="{sx(proposed.growth):.1f}" y="{y - 13:.1f}" '
                     f'text-anchor="middle">{pct(proposed.growth)}</text>')
        parts.append("</g>")
    parts.append("</svg>")
    key = ('<div class="key">'
           '<span><svg width="16" height="16"><circle cx="8" cy="8" r="6" fill="var(--series-1)"/></svg>'
           'valores propuestos</span>'
           '<span><svg width="44" height="16"><line x1="6" x2="38" y1="8" y2="8" stroke="var(--series-1)" '
           'stroke-width="2"/><circle cx="6" cy="8" r="4.5" fill="var(--surface)" stroke="var(--series-1)" '
           'stroke-width="2"/><circle cx="38" cy="8" r="4.5" fill="var(--surface)" stroke="var(--series-1)" '
           'stroke-width="2"/></svg>del forraje escaso (izquierda) al abundante (derecha)</span></div>')
    return f'{key}<div class="chart range">{"".join(parts)}</div>'


def build(species: list[str], table: dict[str, dict[str, Param]]) -> tuple[str, dict[str, dict[str, Result]]]:
    complete = [s for s in species if "mortalidad_adulta_anio" in table[s] and "mortalidad_primer_anio" in table[s]]
    partial = [s for s in species if s not in complete]
    results = {s: {sc: scenario_result(table[s], sc) for sc in ("escaso", "propuesto", "abundante")} for s in complete}

    tiles = "".join(hr.tile(NAMES[s], pct(results[s]["propuesto"].growth) + " al año",
                            f"{doubling_text(results[s]['propuesto'].growth)}, sin sacrificios")
                    for s in complete)
    body = [f'<div class="tiles">{tiles}</div>',
            "<p>Con los valores propuestos, las vacas apenas crecen y las ovejas y, sobre todo, las cabras "
            "se multiplican si nada las frena. Es lo que pide la pregunta 2 del ganado: qué freno pone el juego "
            "(forraje, invierno, lobo, enfermedad y sacrificio de otoño).</p>"]

    body.append("<h2>Del forraje escaso al abundante</h2>")
    body.append(range_chart([(NAMES[s], results[s]["escaso"], results[s]["propuesto"], results[s]["abundante"])
                             for s in complete]))
    body.append('<p class="note">«Escaso» junta todos los valores desfavorables del rango (menos partos y crías, '
                "primer parto más tardío, más mortalidad) y «abundante», todos los favorables: son los extremos, "
                "no años normales.</p>")

    rows = []
    for s in complete:
        for sc in ("escaso", "propuesto", "abundante"):
            res = results[s][sc]
            after = START_FEMALES * (1 + res.growth) ** YEARS
            harvest = 1 - 1 / (1 + res.growth) if res.growth > 0 else 0.0
            rows.append([NAMES[s], sc, num(res.r0, 2), pct(res.growth), doubling_text(res.growth),
                         f"{after:.0f}", pct(harvest, signed=False) if harvest > 0 else "nada"])
    body.append("<h2>Las cifras</h2>")
    body.append('<div class="scroll">' + hr.data_table(
        ["Rebaño", "Supuesto", "Hijas por hembra", "Crecimiento al año", "Con ese ritmo",
         f"Hembras a los {YEARS} años, de {START_FEMALES}", "Se puede sacrificar al año"], rows) + "</div>")
    body.append('<p class="note">«Hijas por hembra»: hijas que llega a criar cada hembra en su vida (si es más de 1, '
                "el rebaño crece). «Se puede sacrificar al año»: parte de las hembras que se puede quitar cada año "
                "sin que el rebaño mengüe, repartida entre todas las edades. Los machos sobrantes se pueden "
                "sacrificar casi todos, salvo los sementales y los bueyes.</p>")

    if partial:
        body.append("<h2>Cerdas y yeguas: falta la mortalidad</h2>")
        body.append("<p>No hay fuente para su mortalidad ni para su edad máxima, así que los datos las dejan vacías. "
                    "Lo que sí se puede calcular es cuántas tendrían que morir o sacrificarse cada año para que el "
                    "rebaño no cambie:</p>")
        prow = []
        for s in partial:
            p = table[s]
            alone = leslie(p["partos_por_hembra_anio"].value, p["crias_por_parto"].value, p["primer_parto"].value,
                           p["fin_cria"].value, 0.0, 0.0)
            prow.append([NAMES[s], num(alone.r0, 1), pct(break_even_mortality(p), signed=False)])
        body.append('<div class="scroll">' + hr.data_table(
            ["Rebaño", "Hijas por hembra si ninguna muriera", "Pérdidas al año que lo dejan estable"], prow) + "</div>")
        body.append('<p class="note">Para las cerdas, las crías son lechones ya destetados. Una piara puede perder '
                    "o sacrificar cada año más de la mitad de sus hembras sin menguar: su freno es la comida "
                    "(bellota y desperdicios) y la matanza. Las yeguas solo aguantan un 12 % de pérdidas al año, "
                    "potros incluidos, menos de lo que mueren los terneros en su primer año: el lobo y el robo "
                    "pueden acabar con ellas.</p>")

    body.append("<h2>Cómo se calcula</h2>")
    body.append(f'<p class="note">Datos: <code>data/ganado_ciclo.json</code>, sacados de las tablas de '
                f'<code>{DOC}</code>, casi todo reconstrucción con Varrón, Columela y ganadería tradicional actual. '
                "Modelo por edades año a año (matriz de Leslie) que cuenta solo hembras: la mitad de las crías son "
                "hembras (equilibrio, sin fuente); cada hembra pare desde la edad del primer parto hasta el fin de "
                "la cría; muere con la mortalidad del primer año y luego con la adulta, igual a todas las edades. "
                "No hay límite de forraje, sacrificios, epizootias, lobo ni robo: es el crecimiento máximo con "
                "esos parámetros, no lo que pasará en el juego.</p>")
    return "".join(body), results


def write_html(path: Path) -> dict[str, dict[str, Result]]:
    species, table = load_life_history()
    body, results = build(species, table)
    html = hr.page("Crecimiento de los rebaños",
                   "Qué pasaría con cada rebaño si nadie sacrificara ni faltara forraje, "
                   "con los datos del ciclo de vida del ganado.", EXTRA_CSS + body)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(html, encoding="utf-8")
    return results


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--html", default=str(ROOT / "docs" / "informes" / "ganado.html"))
    parser.add_argument("--comprobar", action="store_true")
    args = parser.parse_args()
    results = write_html(Path(args.html))
    print(f"Informe: {args.html}")
    for s, by in results.items():
        print(f"  {NAMES[s]}: " + ", ".join(f"{sc} {100 * r.growth:+.1f} %/año (R0 {r.r0:.2f})" for sc, r in by.items()))
    if args.comprobar:
        cattle = results.get("vacuno", {}).get("propuesto")
        ok = cattle is not None and 0.0 <= cattle.growth <= 0.06
        print("Vacuno propuesto entre 0 y 6 % al año:", "CUMPLE" if ok else "NO CUMPLE")
        return 0 if ok else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
