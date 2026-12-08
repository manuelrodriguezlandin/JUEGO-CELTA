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


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--women", type=int, default=20000, help="mujeres simuladas")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--marriage", type=float, help="edad media de la mujer al emparejarse")
    parser.add_argument("--interval", type=float, help="meses entre nacimientos si el hijo vive")
    parser.add_argument("--interval-dead", type=float, help="meses si el hijo muere lactante")
    parser.add_argument("--no-table", action="store_true", help="omitir la tabla de sensibilidad")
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
        print("  (intervalo si el hijo muere = intervalo − 10 meses)")
        intervals = (30, 36, 42, 48)
        print("  edad \\ meses " + "".join(f"{i:>16}" for i in intervals))
        for age in (17, 19, 21):
            cells = []
            for i in intervals:
                res = analyse(replace(base, marriage_age=age, interval=i, interval_dead=i - 10),
                              max(2000, args.women // 4), args.seed)
                cells.append(f"{res['tfr']:.1f} h · {res['r'] * 100:+.2f} %")
            print(f"  {age:>13}" + "".join(f"{c:>16}" for c in cells))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
