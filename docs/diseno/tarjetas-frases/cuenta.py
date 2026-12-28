"""Counts the words of the cards in docs/diseno/tarjetas-frases.md and checks Roi's caps.

Caps (interfaz-decidir.md §4.1, decision 0098): title <= 5 words, situation <= 25, 2-4 buttons (1 for a
«saber» card), verb <= 3, consequence <= 8, «si no decides» <= 12, <= 60 visible words. Visible words are
counted as Xoán's decidir.py does: title, situation, chips, verbs, consequences, «Si no decides:», the
default line and «¿Por qué?». A hole ({casa}, {vecino}...) counts as the words of its usual filling and of
its longest one (HOLES). Title, situation, verb, consequence and «si no decides» are checked on the
longest filling; the 60 visible words on the usual one, with a warning (not a failure) if the longest
passes 60, because the longest fillings of every hole hardly come together in one card.

  python3 docs/diseno/tarjetas-frases/cuenta.py              # the table
  python3 docs/diseno/tarjetas-frases/cuenta.py --escribir   # and rewrites the «Cuenta:» line of each card
"""
import argparse
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DOC = os.path.join(HERE, "..", "tarjetas-frases.md")

# hole: (usual, longest) words once filled, from the text of today.
HOLES = {
    "casa": (3, 3),         # «la casa de Vecius» (conflict_house; the number of a namesake is not shown)
    "cabeza": (1, 1),       # «Vecius»: who heads the house
    "persona": (1, 1),
    "otra": (1, 1),
    "n": (1, 1),
    "m": (1, 1),
    "vecino": (3, 6),       # «los de abajo» … «los de más allá del monte»
    "lo": (2, 5),           # the_heads: «la vaca» … «dos ovejas y una cabra»
    "sitio": (2, 5),        # «el llano» … «el de junto al agua»
    "campo": (5, 7),        # «el campo de la vega del río»
    "fecha": (3, 4),        # «a finales de julio», «a mediados de enero»
    "cultivo": (1, 1),      # «habas»
    "tarea": (4, 6),        # «explorar en el monte»
    "razon": (3, 9),        # «No lo veo» … «Si me voy, en casa no queda quien trabaje»
    "palabra": (1, 1),      # «bastante»
    "alcance": (3, 4),      # the short reach (§4.0 of the doc): «probablemente tarde», «casi seguro, los alcanzan»
    "fuerza": (2, 3),       # «seguramente igualados», «seguramente más fuertes»
    "resultado": (1, 2),    # «saldría», «va justo», «no sale»
    "cuando": (2, 4),       # «al alba», «por la tarde», «esta noche»
    "otros": (1, 4),        # «Vecius», «Vecius y dos más»
    "propuesta": (3, 5),
    "opcion": (3, 8),
    "meta": (3, 6),
    "rastro": (5, 7),
    "direccion": (2, 5),
    "kg": (2, 2),           # «unos 80»
    "cosa": (1, 3),
}

WORD = re.compile(r"[\wÀ-ÿ\d][\wÀ-ÿ\d'’\-–]*")
HOLE = re.compile(r"\{(\w+)\}")
ICON = re.compile(r"\[ic_\w+\]")
CARD = re.compile(r"^#{4,5} (T\d+\.\d+[a-z]?)\b")
FIELD = re.compile(r"^- \*\*([^*]+):\*\*\s*(.*)$")
BUTTON = re.compile(r"^\s+- \*\*([^*]+)\*\* → (.*)$")


def count(text):
    """(usual, longest) words of a piece of text with holes."""
    text = ICON.sub(" ", text).replace("·harán", " ").replace("(gris)", " ")
    text = re.sub(r"\[[^\]]*\]", " ", text)
    usual = longest = 0
    for name in HOLE.findall(text):
        u, l = HOLES.get(name, (1, 1))
        usual += u
        longest += l
    plain = HOLE.sub(" ", text)
    n = len(WORD.findall(plain))
    return n + usual, n + longest


def parse(lines):
    cards, order = {}, []
    cur, in_buttons = None, False
    for i, ln in enumerate(lines):
        m = CARD.match(ln)
        if m:
            cid = m.group(1)
            base = re.sub(r"[a-z]$", "", cid)
            if cid != base and base in cards:
                b = cards[base]
                cur = {"id": cid, "fields": dict(b["fields"]), "buttons": list(b["buttons"]), "line": None, "own": set()}
            else:
                cur = {"id": cid, "fields": {}, "buttons": [], "line": None, "own": set()}
            cards[cid] = cur
            order.append(cid)
            in_buttons = False
            continue
        if cur is None:
            continue
        if ln.startswith("### ") or ln.startswith("## "):
            cur, in_buttons = None, False
            continue
        f = FIELD.match(ln)
        if f:
            key, val = f.group(1).strip(), f.group(2).strip()
            in_buttons = False
            if key == "Botones":
                in_buttons = True
                cur["buttons"] = []
            elif key == "Cambia botón":
                bm = re.match(r"\*\*([^*]+)\*\* → (.*)$", val)
                if bm:
                    cur["buttons"] = [(v, c) if v != bm.group(1) else (v, bm.group(2)) for v, c in cur["buttons"]]
            elif key == "Cuenta":
                cur["line"] = i
            else:
                cur["fields"][key] = val
            continue
        if in_buttons:
            bm = BUTTON.match(ln)
            if bm:
                cur["buttons"].append((bm.group(1).strip(), bm.group(2).strip()))
            elif ln.strip() and not ln.startswith("  "):
                in_buttons = False
    return cards, order


def judge(c):
    f = c["fields"]
    title = count(f.get("Título", ""))
    sit = count(f.get("Situación", ""))
    chips = count(f.get("Fichas", "")) if f.get("Fichas", "—") != "—" else (0, 0)
    default_text = f.get("Si no decides", "—")
    default = count(default_text) if default_text != "—" else None
    vis = [title[0] + sit[0] + chips[0] + 2, title[1] + sit[1] + chips[1] + 2]
    errs = []
    if title[1] > 5:
        errs.append(f"título {title[1]}")
    if sit[1] > 25:
        errs.append(f"situación {sit[1]}")
    saber = "saber" in f.get("Tipo", "")
    nb = len(c["buttons"])
    if not (1 <= nb <= 4 if saber else 2 <= nb <= 4):
        errs.append(f"{nb} botones")
    harán = sum(1 for _, then in c["buttons"] if "·harán" in then)
    if not saber and harán != 1 and "sin «lo que harán»" not in f.get("Tipo", ""):
        errs.append(f"{harán} botones con «lo que harán»")
    for verb, then in c["buttons"]:
        v, t = count(verb), count(then)
        vis[0] += v[0] + t[0]
        vis[1] += v[1] + t[1]
        if v[1] > 3:
            errs.append(f"verbo «{verb}» {v[1]}")
        if t[1] > 8:
            errs.append(f"consecuencia de «{verb}» {t[1]}")
    if default is not None:
        vis[0] += 3 + default[0]
        vis[1] += 3 + default[1]
        if default[1] > 12:
            errs.append(f"«si no decides» {default[1]}")
    if vis[0] > 60:
        errs.append(f"{vis[0]} visibles")
    warn = f"aviso: {vis[1]} en el peor caso" if vis[1] > 60 >= vis[0] else ""
    worst = f" (peor caso {vis[1]})" if vis[1] != vis[0] else ""
    text = (f"título {title[0]} · situación {sit[0]} · {nb} {'botón' if nb == 1 else 'botones'} · "
            f"si no decides {default[0] if default else '—'} · **visibles {vis[0]}**{worst}")
    return text, errs, vis, warn


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--escribir", action="store_true")
    a = ap.parse_args()
    with open(DOC, encoding="utf-8") as fh:
        lines = fh.read().split("\n")
    cards, order = parse(lines)
    bad = 0
    usual = []
    for cid in order:
        c = cards[cid]
        text, errs, vis, warn = judge(c)
        usual.append(vis[0])
        mark = ("  ✗ " + "; ".join(errs) if errs else "") + ("  · " + warn if warn else "")
        print(f"{cid:7} {text.replace('**', '')}{mark}")
        bad += bool(errs)
        if a.escribir and c["line"] is not None:
            lines[c["line"]] = (f"- **Cuenta:** {text}" + (f" · ✗ {'; '.join(errs)}" if errs else "")
                                + (f" · {warn}" if warn else ""))
    usual.sort()
    p90 = usual[min(len(usual) - 1, int(0.9 * len(usual)))] if usual else 0
    print(f"\n{len(order)} tarjetas y variantes · visibles: mediana {usual[len(usual) // 2]}, p90 {p90}, "
          f"máximo {usual[-1]} · fuera de tope: {bad}")
    if a.escribir:
        with open(DOC, "w", encoding="utf-8") as fh:
            fh.write("\n".join(lines))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
