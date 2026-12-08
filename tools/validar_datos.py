#!/usr/bin/env python3
"""Validate the game data files in data/.

Rules (see data/README.md):
  * Every data file is UTF-8 JSON: {"esquema": str, "version": int, "registros": [...]}.
  * Every record has a unique "id" within its file.
  * Every record declares "certeza": consenso | debatido | reconstruccion | equilibrio.
  * Every record that is not pure game balance ("equilibrio") cites at least one
    source id in "fuentes", and every cited id exists in data/fuentes.json.
  * data/fuentes.json lists sources: {"id", "cita", "url" (optional), "verificada": bool}.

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
        for i, rec in enumerate(check_container(path, doc, errors)):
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
