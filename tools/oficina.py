#!/usr/bin/env python3
"""Validate oficina/estado.json and embed it into oficina/index.html.

The studio office (docs/estudio.md) is a self-contained page: once published
it cannot read the repository, so the state travels inside the HTML, in the
<script id="estado" type="application/json"> block.

Usage:
    python3 tools/oficina.py              # validate and embed
    python3 tools/oficina.py --comprobar  # only check; exit 1 if out of sync
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STATE = ROOT / "oficina" / "estado.json"
PAGE = ROOT / "oficina" / "index.html"

MEMBERS = ["breogan", "antia", "xoan", "uxia", "roi", "iria"]
STATES = {"trabajando", "en reunión", "esperando al director", "libre"}
DATE = re.compile(r"^\d{4}-\d{2}-\d{2}( \d{2}:\d{2})?$")
BLOCK = re.compile(
    r'(<script id="estado" type="application/json">)(.*?)(</script>)', re.S
)


def fail(msg: str) -> None:
    print(f"estado.json: {msg}", file=sys.stderr)
    sys.exit(1)


def text(obj: dict, key: str, where: str) -> str:
    value = obj.get(key)
    if not isinstance(value, str) or not value.strip():
        fail(f"{where}: falta el texto «{key}»")
    return value


def validate(data: dict) -> None:
    for key in ("juego", "fase", "siguiente"):
        text(data, key, "raíz")
    if not DATE.match(text(data, "actualizado", "raíz")):
        fail("«actualizado» debe ser AAAA-MM-DD o AAAA-MM-DD HH:MM")

    team = data.get("equipo")
    if not isinstance(team, list) or [m.get("id") for m in team] != MEMBERS:
        fail(f"«equipo» debe tener los 6 miembros en este orden: {MEMBERS}")
    for m in team:
        where = f"equipo/{m['id']}"
        for key in ("nombre", "rol", "tarea", "ultimo_mensaje"):
            text(m, key, where)
        if m.get("estado") not in STATES:
            fail(f"{where}: estado «{m.get('estado')}» no es uno de {sorted(STATES)}")
        if not DATE.match(text(m, "actualizado", where)):
            fail(f"{where}: «actualizado» debe ser AAAA-MM-DD")
        deliveries = m.get("entregas")
        if not isinstance(deliveries, list) or not all(
            isinstance(d, str) and d.strip() for d in deliveries
        ):
            fail(f"{where}: «entregas» debe ser una lista de textos")

    questions = data.get("preguntas")
    if not isinstance(questions, list) or len(questions) > 5:
        fail("«preguntas» debe ser una lista de 5 como máximo")
    for i, q in enumerate(questions, 1):
        where = f"preguntas/{i}"
        if q.get("n") != i:
            fail(f"{where}: «n» debe ser {i}")
        text(q, "pregunta", where)
        options = q.get("opciones")
        if not isinstance(options, list) or not 2 <= len(options) <= 4:
            fail(f"{where}: de 2 a 4 opciones")
        letters = [o.get("letra") for o in options]
        if letters != list("abcd"[: len(options)]):
            fail(f"{where}: las opciones van con las letras a, b, c…")
        for o in options:
            text(o, "texto", where)
        if sum(bool(o.get("recomendada")) for o in options) != 1:
            fail(f"{where}: una sola opción recomendada")

    board = data.get("tablon")
    if not isinstance(board, list) or len(board) > 5:
        fail("«tablon» debe ser una lista de 5 entradas como máximo")
    names = {m["nombre"] for m in team}
    for i, e in enumerate(board, 1):
        where = f"tablon/{i}"
        if not DATE.match(text(e, "fecha", where)):
            fail(f"{where}: «fecha» debe ser AAAA-MM-DD")
        if text(e, "autor", where) not in names:
            fail(f"{where}: el autor debe ser del equipo")
        text(e, "texto", where)
        if not isinstance(e.get("para"), list):
            fail(f"{where}: «para» debe ser una lista de nombres")


def embedded(data: dict) -> str:
    # "</" would close the <script> element early.
    payload = json.dumps(data, ensure_ascii=False, indent=1).replace("</", "<\\/")
    return "\n" + payload + "\n"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--comprobar", action="store_true",
                        help="solo comprobar que la página lleva el estado actual")
    args = parser.parse_args()

    data = json.loads(STATE.read_text(encoding="utf-8"))
    validate(data)
    page = PAGE.read_text(encoding="utf-8")
    match = BLOCK.search(page)
    if not match:
        fail("index.html no tiene el bloque <script id=\"estado\">")
    new_page = page[: match.start(2)] + embedded(data) + page[match.end(2):]

    if args.comprobar:
        if new_page != page:
            print("La oficina no está al día: ejecuta python3 tools/oficina.py",
                  file=sys.stderr)
            sys.exit(1)
        print("Oficina al día.")
        return
    if new_page != page:
        PAGE.write_text(new_page, encoding="utf-8")
        print(f"Estado copiado en {PAGE.relative_to(ROOT)}.")
    else:
        print("La oficina ya estaba al día.")


if __name__ == "__main__":
    main()
