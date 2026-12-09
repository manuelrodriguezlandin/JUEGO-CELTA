#!/usr/bin/env python3
"""Demographic consistency check for the history bible (docs/historia/).

Given a mortality schedule and the marriage / birth-spacing parameters proposed in
docs/historia/04-hierro-castreno/sociedad-y-demografia.md, this tool computes:

  * a period life table (survivors l(x), life expectancy e0 and e15);
  * completed fertility (live births per woman who survives to 50), by Monte Carlo
    over individual reproductive histories (marriage, birth intervals that depend on
    whether the previous infant survives, age-related sterility, widowhood);
  * the net reproduction rate (NRR), the intrinsic growth rate r (Lotka) and the
    doubling or halving time of the population.

It is an analysis tool, not game logic: it uses floating point and Python's own RNG
(seeded, so results are reproducible). Only the standard library is used.

Usage:
    python3 tools/demografia.py                 # bible values + sensitivity table
    python3 tools/demografia.py --marriage 19 --interval 36 --interval-dead 24
    python3 tools/demografia.py --html docs/informes/demografia.html   # readable report
"""

from __future__ import annotations

import argparse
import math
import random
from dataclasses import dataclass, replace

MAX_AGE = 110
GIRLS_AT_BIRTH = 100.0 / 205.0  # 105 boys per 100 girls [CONSENSO]

# Annual probability of death by age band: (first age, last age exclusive, q).
# Source: simplified table in sociedad-y-demografia.md [RECONSTRUCCIÓN].
BIBLE_MORTALITY = (
    (0, 1, 0.30),
    (1, 5, 0.06),
    (5, 15, 0.01),
    (15, 50, 0.018),
    (50, 65, 0.05),
    (65, MAX_AGE + 1, 0.135),
)

# Proportion of women already sterile by age. Commonly attributed to Menken,
# Trussell & Larsen (1986, Science 233:1389-94), from historical populations;
# the exact figures are [SIN VERIFICAR] and the paper treats them as upper bounds.
STERILE_BY_AGE = ((15, 0.03), (20, 0.03), (25, 0.06), (30, 0.10), (35, 0.16),
                  (40, 0.31), (45, 0.62), (50, 1.00))


@dataclass(frozen=True)
class Scenario:
    name: str
    marriage_age: float = 18.0          # women, mean age at first union
    marriage_spread: float = 2.0        # +/- years, uniform
    first_birth_wait: float = 18.0      # months from union to first birth
    interval: float = 42.0              # months between births if the infant survives
    interval_dead: float = 30.0         # months if the infant dies in its first year
    spouse_q: float = 0.018             # annual death probability of the husband
    remarriage: float = 0.5             # probability a widow forms a new union
    remarriage_wait: float = 24.0       # months until the new union
    maternal_death: float = 0.01        # probability of dying per birth


# Values the bible used before the consistency check of 8-12-2026 (about 9 children
# per woman); kept to show the director what changed and why.
FIRST_VERSION = Scenario("primera versión", marriage_age=17.0, interval=30.0, interval_dead=20.0)

# Sensitivity grid: women's age at union x months between births (if the infant dies,
# the interval is 12 months shorter, as in the adopted 42/30).
SENS_AGES = (17, 18, 19, 21)
SENS_INTERVALS = (30, 36, 42, 48)


def annual_q(age: int, bands=BIBLE_MORTALITY) -> float:
    for lo, hi, q in bands:
        if lo <= age < hi:
            return q
    return 1.0


def life_table(extra_q=None, bands=BIBLE_MORTALITY):
    """Return l (survivors at exact age x), L (person-years lived at age x) and e(x)."""
    l = [1.0]
    big_l = []
    for age in range(MAX_AGE):
        q = min(1.0, annual_q(age, bands) + (extra_q[age] if extra_q else 0.0))
        deaths = l[age] * q
        l.append(l[age] - deaths)
        a_x = 0.3 if age == 0 else 0.5  # infant deaths cluster early in the year
        big_l.append(l[age + 1] + a_x * deaths)
    e = [sum(big_l[x:]) / l[x] if l[x] > 0 else 0.0 for x in range(MAX_AGE)]
    return l, big_l, e


def sterility_age(u: float) -> float:
    """Age at which a woman becomes sterile, by inverting the cumulative curve."""
    for (a0, p0), (a1, p1) in zip(STERILE_BY_AGE, STERILE_BY_AGE[1:]):
        if u <= p1:
            if p1 == p0:
                return float(a0)
            return a0 + (a1 - a0) * max(0.0, u - p0) / (p1 - p0)
    return 50.0


def simulate_fertility(sc: Scenario, women: int, seed: int):
    """Age-specific fertility (births per woman-year, women surviving to 50)."""
    rng = random.Random(seed)
    infant_q = annual_q(0)
    births_at_age = [0] * MAX_AGE
    for _ in range(women):
        sterile_at = sterility_age(rng.random())
        union_start = (sc.marriage_age + rng.uniform(-sc.marriage_spread, sc.marriage_spread)) * 12
        t = union_start + sc.first_birth_wait
        while t < 50 * 12 and t / 12 < sterile_at:
            # Did the husband die between the start of this wait and the birth?
            years = (t - union_start) / 12
            if rng.random() < 1 - (1 - sc.spouse_q) ** years:
                if rng.random() >= sc.remarriage:
                    break
                union_start = t + sc.remarriage_wait
                t = union_start + sc.first_birth_wait
                continue
            births_at_age[int(t // 12)] += 1
            infant_dies = rng.random() < infant_q
            union_start = t
            t += sc.interval_dead if infant_dies else sc.interval
    return [b / women for b in births_at_age]


def lotka_r(net_maternity) -> float:
    """Solve sum(exp(-r (x + 0.5)) * phi(x)) = 1 for r by bisection."""
    def f(r):
        return sum(math.exp(-r * (x + 0.5)) * p for x, p in enumerate(net_maternity)) - 1
    lo, hi = -0.2, 0.2
    for _ in range(200):
        mid = (lo + hi) / 2
        if f(mid) > 0:
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2


def analyse(sc: Scenario, women: int, seed: int) -> dict:
    asfr = simulate_fertility(sc, women, seed)
    tfr = sum(asfr)
    # Women also face the risk of dying in childbirth.
    extra = [sc.maternal_death * asfr[x] for x in range(MAX_AGE)]
    _, big_l_f, _ = life_table(extra)
    net = [big_l_f[x] * asfr[x] * GIRLS_AT_BIRTH for x in range(MAX_AGE)]
    nrr = sum(net)
    r = lotka_r(net)
    gen = sum((x + 0.5) * p for x, p in enumerate(net)) / nrr if nrr > 0 else float("nan")
    return {"tfr": tfr, "nrr": nrr, "r": r, "gen": gen}


def fmt_time(r: float) -> str:
    if abs(r) < 1e-4:
        return "estable"
    years = math.log(2) / abs(r)
    return f"se duplica en {years:.0f} años" if r > 0 else f"se reduce a la mitad en {years:.0f} años"


def sensitivity(base: Scenario, women: int, seed: int) -> list[list[dict]]:
    return [[analyse(replace(base, marriage_age=age, interval=i, interval_dead=i - 12), women, seed)
             for i in SENS_INTERVALS] for age in SENS_AGES]


def _pct(r: float) -> str:
    return f"{r * 100:+.2f} %".replace(".", ",")


def _num(x: float, digits: int = 1) -> str:
    return f"{x:.{digits}f}".replace(".", ",")


def write_html(path: str, base: Scenario, women: int, seed: int) -> None:
    """Write a self-contained HTML report comparing the first and the adopted values."""
    import html_report as hr  # same directory; imported lazily so the CLI stays light

    l, _, e = life_table()
    new = analyse(base, women, seed)
    old = analyse(FIRST_VERSION, women, seed)
    grid = sensitivity(base, women, seed)

    body = []
    body.append('<div class="tiles">'
                + hr.tile("Hijos por mujer (valor adoptado)", _num(new["tfr"]),
                          f"Primera versión: {_num(old['tfr'])}. Con e0 ≈ 25 el reemplazo está en unos 5,3.")
                + hr.tile("Crecimiento anual sin crisis", _pct(new["r"]),
                          f"Primera versión: {_pct(old['r'])} ({fmt_time(old['r'])}).")
                + hr.tile("Esperanza de vida al nacer", f"{_num(e[0])} años",
                          f"Quien llega a los 15 vive de media {_num(e[15])} años más.")
                + "</div>")
    body.append(
        "<p>La biblia histórica proponía casarse a los 17 años y un hijo cada 30 meses. "
        "Al calcularlo con su propia tabla de mortalidad salían unas <b>9 criaturas por mujer</b> "
        "y la población se duplicaba cada 40 años: imposible durante siglos. "
        "Con lactancia prolongada (un hijo cada 42 meses si el anterior vive, 30 si muere) y "
        "emparejamiento a los 18 salen <b>unas 6</b>, y el pequeño crecimiento que sobra lo "
        "compensan las malas cosechas, las epidemias y la guerra.</p>")

    body.append("<h2>Cuántos llegan a cada edad</h2>"
                "<p class=\"sub\">Supervivientes de cada 100 nacidos, según la tabla de mortalidad de la biblia.</p>")
    ages = list(range(0, 81))
    body.append(hr.line_chart(hr.LineChart(
        xs=ages, series=[hr.Series("Supervivientes", [l[a] * 100 for a in ages])],
        x_label="Edad", y_label="Supervivientes de cada 100 nacidos", y_max=100,
        y_ticks=[0, 25, 50, 75, 100], x_ticks=[0, 10, 20, 30, 40, 50, 60, 70, 80]), end_labels=False))
    body.append(f'<p class="note">Un 30 % muere antes de cumplir un año y solo {l[15] * 100:.0f} de cada 100 '
                f'llegan a los 15. Es la parte más sólida de la biblia: coincide con poblaciones '
                f'preindustriales conocidas.</p>')

    years = list(range(0, 101))
    start = 150
    body.append("<h2>Un castro de 150 personas durante un siglo, sin crisis</h2>"
                "<p class=\"sub\">Proyección matemática del crecimiento de fondo (no es aún la simulación del juego).</p>")
    body.append(hr.line_chart(hr.LineChart(
        xs=years,
        series=[hr.Series("Valores adoptados", [start * math.exp(new["r"] * t) for t in years], slot=0),
                hr.Series("Primera versión", [start * math.exp(old["r"] * t) for t in years], slot=1, dashed=True)],
        x_label="Año", y_label="Habitantes", y_ticks=[0, 200, 400, 600, 800, 1000], y_max=1000,
        x_ticks=[0, 20, 40, 60, 80, 100])))
    body.append(f'<p class="note">Con la primera versión el castro pasaría de 150 a unas '
                f'{start * math.exp(old["r"] * 100):.0f} personas en un siglo; con los valores adoptados, a unas '
                f'{start * math.exp(new["r"] * 100):.0f}, que las crisis periódicas devuelven a cifras estables. '
                f'Cuántas crisis y de qué tamaño es una pregunta de diseño pendiente.</p>')

    body.append("<h2>Sensibilidad: qué pasa si cambiamos dos parámetros</h2>"
                "<p class=\"sub\">Hijos por mujer y crecimiento anual sin crisis. "
                "Azul: la población decrece; gris: estable; rojo: crece. Recuadro: valores adoptados.</p>")
    header = ["Edad al emparejarse"] + [f"Cada {i} meses" for i in SENS_INTERVALS]
    rows, styles, marked = [], {}, set()
    for r_i, age in enumerate(SENS_AGES):
        row = [f"{age} años"]
        for c_i, res in enumerate(grid[r_i]):
            row.append(f"{_num(res['tfr'])} · {_pct(res['r'])}")
            strength = min(60, abs(res["r"]) * 100 / 1.5 * 60)
            pole = "--div-pos" if res["r"] > 0 else "--div-neg"
            styles[(r_i, c_i + 1)] = (f"background: color-mix(in oklab, var({pole}) {strength:.0f}%, "
                                      f"var(--div-mid))")
            if age == base.marriage_age and SENS_INTERVALS[c_i] == base.interval:
                marked.add((r_i, c_i + 1))
        rows.append(row)
    body.append('<div class="scroll">' + hr.data_table(header, rows, marked, styles) + "</div>")
    body.append('<p class="note">Si el hijo anterior muere lactante, el intervalo es 12 meses más corto. '
                'Incluye esterilidad por edad, viudedad (la mitad vuelve a emparejarse a los 2 años) '
                'y un 1 % de muerte por parto.</p>')

    body.append("<h2>Grado de certeza</h2>"
                "<p>La tabla de mortalidad y los intervalos son <b>[RECONSTRUCCIÓN]</b>: no hay datos "
                "gallegos directos (los suelos ácidos apenas conservan huesos) y se apoyan en "
                "poblaciones de fecundidad natural y en modelos demográficos. Las cifras de esterilidad "
                "por edad (Menken y otros, 1986) están <b>[SIN VERIFICAR]</b> en su fuente original. "
                "Detalle y fuentes en <i>docs/historia/04-hierro-castreno/sociedad-y-demografia.md</i>.</p>")
    body.append(f'<p class="note">Generado con <i>tools/demografia.py --html</i> ({women} mujeres simuladas, '
                f'semilla {seed}).</p>')

    import os
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(hr.page("Demografía del castro",
                         "Comprobación de coherencia de la biblia histórica · Fase 0", "".join(body)))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--women", type=int, default=20000, help="mujeres simuladas")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--marriage", type=float, help="edad media de la mujer al emparejarse")
    parser.add_argument("--interval", type=float, help="meses entre nacimientos si el hijo vive")
    parser.add_argument("--interval-dead", type=float, help="meses si el hijo muere lactante")
    parser.add_argument("--no-table", action="store_true", help="omitir la tabla de sensibilidad")
    parser.add_argument("--html", metavar="RUTA", help="escribir además un informe HTML con gráficas")
    args = parser.parse_args()

    l, _, e = life_table()
    print("Tabla de vida (biblia, sociedad-y-demografia.md)")
    print(f"  Esperanza de vida al nacer e0 = {e[0]:.1f} años; a los 15, e15 = {e[15]:.1f} años más")
    print("  Supervivientes de cada 100 nacidos: "
          + ", ".join(f"{a} años: {l[a] * 100:.0f}" for a in (1, 5, 15, 50, 65, 80)))

    base = Scenario("biblia")
    custom = {k: v for k, v in (("marriage_age", args.marriage), ("interval", args.interval),
                                ("interval_dead", args.interval_dead)) if v is not None}
    scenarios = [base] + ([replace(base, name="personalizado", **custom)] if custom else [])
    for sc in scenarios:
        res = analyse(sc, args.women, args.seed)
        print(f"\nEscenario «{sc.name}»: emparejamiento a los {sc.marriage_age:g} ± {sc.marriage_spread:g}, "
              f"intervalos de {sc.interval:g}/{sc.interval_dead:g} meses, viudedad y {sc.maternal_death:.0%} de muerte por parto")
        print(f"  Hijos nacidos vivos por mujer que llega a los 50: {res['tfr']:.1f}")
        print(f"  Tasa neta de reproducción: {res['nrr']:.2f} (1 = reemplazo exacto)")
        print(f"  Crecimiento intrínseco: {res['r'] * 100:+.2f} % anual ({fmt_time(res['r'])}); "
              f"generación de {res['gen']:.1f} años")

    if not args.no_table:
        print("\nSensibilidad (sin crisis): crecimiento anual según emparejamiento e intervalo")
        print("  (intervalo si el hijo muere = intervalo − 12 meses)")
        print("  edad \\ meses " + "".join(f"{i:>16}" for i in SENS_INTERVALS))
        for age, row in zip(SENS_AGES, sensitivity(base, args.women, args.seed)):
            print(f"  {age:>13}" + "".join(f"{res['tfr']:.1f} h · {res['r'] * 100:+.2f} %".rjust(16) for res in row))

    if args.html:
        write_html(args.html, base, args.women, args.seed)
        print(f"\nInforme HTML escrito en {args.html}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
