#!/usr/bin/env python3
"""The Fab listings chosen for Castrolandin (decision 0095, 61 a).

The list lives in game/Fuentes/Fab/fichas.json (hand-edited; docs/arte/fab-fichas.md is its readable
form). Nothing from Fab is ever committed: only this list (ADR 0078).

  python3 tools/render/fab_fichas.py --comprobar          # price, licence and NoAI again, from Fab's public search API
  python3 tools/render/fab_fichas.py --html lista.html    # checklist page for the director (links, ticks kept in the browser)
  python3 tools/render/fab_fichas.py --tabla              # the Markdown tables of docs/arte/fab-fichas.md
  python3 tools/render/fab_fichas.py --licencias          # rows for docs/licencias.md, from the 'anadida' dates

Standard library only. --comprobar needs www.fab.com (it answers from the cloud and from the laptop).
"""
from __future__ import annotations

import argparse
import html
import json
import sys
import time
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LIST = ROOT / "game" / "Fuentes" / "Fab" / "fichas.json"
API = "https://www.fab.com/i/listings/"
PRIORITY = {1: "1 · lo que más cambia la escena del gestor (U1)", 2: "2 · de cerca: la croa a pie, la ribera y la casa (U2–U4)",
            3: "3 · deseable, si Iria lo da por bueno"}
FITS = {"si": "sí", "dudosa": "dudosa"}


def load() -> list[dict]:
    return json.loads(LIST.read_text(encoding="utf-8"))["fichas"]


def fetch(uid: str) -> dict:
    req = urllib.request.Request(API + uid, headers={"User-Agent": "Mozilla/5.0", "Accept": "application/json"})
    for attempt in range(3):
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return json.load(r)
        except OSError:
            if attempt == 2:
                raise
            time.sleep(2)
    raise RuntimeError("unreachable")


def check(items: list[dict]) -> int:
    bad = 0
    for f in items:
        try:
            d = fetch(f["uid"])
        except OSError as e:
            print(f"{f['n']:2} {f['titulo']}: no se pudo leer ({e})")
            bad += 1
            continue
        lic = [l for l in d.get("licenses", []) if l.get("name") in ("Personal", "Professional")]
        price = max(((l.get("priceTier") or {}).get("price") or 0.0) for l in lic) if lic else None
        group = {l.get("group") for l in lic}
        cc = any(l.get("isCc") or l.get("isCc0") for l in lic)
        notes = []
        if d.get("title") != f["titulo"]:
            notes.append(f"el título es ahora «{d.get('title')}»")
        if price is None:
            notes.append("sin licencia Personal ni Professional")
        elif price > 0:
            notes.append(f"YA NO ES GRATIS: {price} $")
        if group != {"standard"}:
            notes.append(f"licencia {sorted(group)}")
        if cc:
            notes.append("licencia Creative Commons: anotar la atribución")
        if d.get("isAiForbidden"):
            notes.append("marcada NoAI (Fab EULA §16 l)")
        if d.get("isAiGenerated"):
            notes.append("marcada como generada por IA")
        bad += bool(notes)
        print(f"{f['n']:2} {f['titulo']}: {'; '.join(notes) if notes else 'bien (0 $, estándar)'}")
        time.sleep(0.2)
    print(f"{len(items)} fichas, {bad} con algo que mirar")
    return 1 if bad else 0


def table(items: list[dict]) -> str:
    out = []
    for p, title in PRIORITY.items():
        rows = [f for f in items if f["prioridad"] == p]
        out.append(f"### Prioridad {title} ({len(rows)} fichas)\n")
        out.append("| N.º | Ficha de Fab | Qué es | Para qué en Castrolandín | Especie o material | ¿Encaja? | Sin Nanite (portátil) y lo que hay que mirar |")
        out.append("|---|---|---|---|---|---|---|")
        for f in rows:
            sp = f["especie"] + (f" ({f['especie_fuente']})" if f["especie_fuente"] else "")
            fits = FITS[f["encaja"]] + (" [→ IRIA]" if f["iria"] else "")
            kind = {"material": "superficie", "decal": "calca", "3d-model": "3D"}[f["tipo"]]
            ue = f" · UE {f['ue'][0][3:]}–{f['ue'][-1][3:]}" if f["ue"] else ""
            out.append(f"| {f['n']} | [{f['titulo']}]({f['enlace']}) · {f['vendedor'].replace('Quixel ', '')}, {kind}{ue} | {f['que']} | {f['para']} | {sp} | {fits} | {f['nota'] or '—'} |")
        out.append("")
    return "\n".join(out)


def page(items: list[dict]) -> str:
    rows = []
    for f in items:
        rows.append(f'<li data-u="{f["uid"]}"><label><input type="checkbox"> <b>{f["n"]}.</b> '
                    f'<a href="{html.escape(f["enlace"])}" target="_blank" rel="noopener">{html.escape(f["titulo"])}</a> '
                    f'<span>{html.escape(f["que"])}</span></label></li>')
    return f"""<!doctype html><meta charset="utf-8"><title>Fichas de Fab para Castrolandín</title>
<style>body{{font:17px/1.5 system-ui,sans-serif;max-width:56em;margin:2em auto;padding:0 1em}}li{{margin:.4em 0;list-style:none}}
span{{color:#666;font-size:.9em}}a{{font-weight:600}}input{{transform:scale(1.4);margin-right:.6em}}#n{{font-weight:700}}</style>
<h1>Fichas de Fab para Castrolandín</h1>
<p>Hoy es <b id="hoy"></b>: apúntalo. Por cada una: abre el enlace, comprueba que pone gratis (0 $), pulsa
<b>Add to My Library</b> (o «Añadir a mi biblioteca»), elige <b>Personal</b> si te lo pregunta y marca aquí la casilla.
Si alguna pide pagar, <b>no la compres</b>: déjala sin marcar y sigue.</p>
<p>Marcadas: <span id="n">0</span> de {len(items)}. Las 26 primeras son las que más cambian la escena.</p>
<ol>{''.join(rows)}</ol>
<script>
document.getElementById('hoy').textContent=new Date().toLocaleDateString('es-ES');
const k='lethes-fab-';const boxes=[...document.querySelectorAll('li')];
function count(){{document.getElementById('n').textContent=boxes.filter(l=>l.querySelector('input').checked).length}}
boxes.forEach(l=>{{const c=l.querySelector('input');c.checked=localStorage.getItem(k+l.dataset.u)==='1';
c.onchange=()=>{{localStorage.setItem(k+l.dataset.u,c.checked?'1':'0');count()}}}});count();
</script>
"""


def licence_rows(items: list[dict]) -> str:
    out = ["| N.º | Ficha (id de Fab) | Añadida a la biblioteca | Versión bajada | Carpeta del proyecto (fuera de git) |", "|---|---|---|---|---|"]
    for f in items:
        a = f.get("anadida") or {}
        out.append(f"| {f['n']} | {f['titulo']} (`{f['uid']}`) | {a.get('fecha', '—')} | {a.get('version', '—')} | {a.get('carpeta', '—')} |")
    return "\n".join(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--comprobar", action="store_true", help="read each listing again from Fab")
    ap.add_argument("--html", metavar="RUTA", help="write the director's checklist page")
    ap.add_argument("--tabla", action="store_true", help="print the Markdown tables")
    ap.add_argument("--licencias", action="store_true", help="print the rows for docs/licencias.md")
    ap.add_argument("--prioridad", type=int, help="only this priority")
    a = ap.parse_args()
    items = load()
    if a.prioridad:
        items = [f for f in items if f["prioridad"] == a.prioridad]
    if a.html:
        Path(a.html).write_text(page(items), encoding="utf-8")
        print(f"{a.html}: {len(items)} fichas")
    if a.tabla:
        print(table(items))
    if a.licencias:
        print(licence_rows(items))
    if a.comprobar:
        return check(items)
    if not (a.html or a.tabla or a.licencias):
        ap.print_help()
    return 0


if __name__ == "__main__":
    sys.exit(main())
