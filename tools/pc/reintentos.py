"""Second batch for the PC session (tareas-pc §4, 19-12-2026): legitimate copies of the sources
the cloud could not open.

Routes, in order, per source: the USC repository (Minerva, DSpace REST), the UAB repository,
archived copies in the Wayback Machine (CDX index, raw "id_" snapshots), and the new RAH domain.
It never tries to get past an anti-bot page (Anubis, Cloudflare): those are only recorded.
Edge is used only for the RAH page, and only if curl gets an empty page without a challenge.

Writes build/pc-web/dl/reintentos/: <key>.pdf|html, <key>.txt, informe.tsv and registro.txt.
Usage, from the Lethes folder on the PC: python -I tools/pc/reintentos.py (about 5 minutes)
"""
import html
import json
import os
import re
import subprocess
import sys
import time
import urllib.parse

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pdftext  # noqa: E402

BASE = os.path.join("build", "pc-web")
OUT = os.path.join(BASE, "dl", "reintentos")
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
      "Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0")
DEADLINE = 540  # seconds; the remote call times out at 600
BLOCK = re.compile(r"anubis|making sure you.re not a bot|just a moment|cf-chl|verificaci.n de seguridad"
                   r"|captcha|access denied|enable javascript and cookies", re.I)
MINERVA = "https://minerva.usc.gal/server/api/core"
UAB = "https://ddd.uab.cat/pub/trerecpro/2012/hdl_2072_205712/"

# (key, [steps]); a step is (kind, target[, wanted type]). The first step that yields a usable
# document wins; "uv" steps are only recorded (the journal is behind Anubis since 19-12).
TARGETS = [
    ("fabregas_suarez_1999", [
        ("minerva", "4cb510c0-370e-4f21-83c0-d3538b343c11"),
        ("wayback", "ojs.uv.es/index.php/saguntumextra/article/download/2800/2379", "pdf"),
        ("wayback", "ojs.uv.es/index.php/saguntumextra/article/download/2800/", "pdf"),
    ]),
    ("prieto_2023", [
        ("minerva", "beb9da22-0d82-4b29-b559-910f0bf94dc5"),
        ("wayback", "ojs.uv.es/index.php/saguntum/article/download/22980/23252", "pdf"),
        ("wayback", "ojs.uv.es/index.php/saguntum/article/download/22980/", "pdf"),
    ]),
    ("armada_2002", [
        ("wayback", "ojs.uv.es/index.php/saguntum/article/download/1896/1405", "pdf"),
        ("wayback", "ojs.uv.es/index.php/saguntum/article/download/1896/", "pdf"),
    ]),
    ("rah_fabio_maximo", [
        ("rah", "https://historia-hispanica.rah.es/biografias/15862-paullus-fabius-maximus"),
        ("wayback", "dbe.rah.es/biografias/21859/paullus-fabius-maximus", "html"),
    ]),
    ("unu_lactancia", [
        ("direct", "https://archive.unu.edu/unupress/food/8F174e/8F174E0d.htm"),
        ("wayback", "archive.unu.edu/unupress/food/8F174e/8F174E0d.htm", "html"),
        ("wayback", "www.unu.edu/unupress/food/8F174e/8F174E0d.htm", "html"),
    ]),
    ("unu_portada", [
        ("wayback", "archive.unu.edu/unupress/food/8F174e/8F174E00.htm", "html"),
        ("wayback", "www.unu.edu/unupress/food/8F174e/8F174E00.htm", "html"),
    ]),
    ("macizo_uab_1", [("direct", UAB + "PFC_PabloAgustinGarcia_part01.pdf")]),
    ("macizo_uab_2", [("direct", UAB + "PFC_PabloAgustinGarcia_part02.pdf")]),
    ("core_322909497", [
        ("wayback", "core.ac.uk/download/322909497.pdf", "pdf"),
        ("wayback", "core.ac.uk/download/pdf/322909497.pdf", "pdf"),
        ("wayback", "core.ac.uk/display/322909497", "html"),
    ]),
    ("ler_12937", [
        ("direct", "https://ler.letras.up.pt/uploads/ficheiros/12937.pdf"),
        ("wayback", "ler.letras.up.pt/uploads/ficheiros/12937.pdf", "pdf"),
    ]),
    ("edh_hd022582", [
        ("wayback", "edh.ub.uni-heidelberg.de/edh/inschrift/HD022582", "html"),
        ("wayback", "edh-www.adw.uni-heidelberg.de/edh/inschrift/HD022582", "html"),
    ]),
]
UV_RETRIES = [
    ("uv_fabregas_suarez_1999", "https://ojs.uv.es/index.php/saguntumextra/article/download/2800/2379"),
    ("uv_armada_2002", "https://ojs.uv.es/index.php/saguntum/article/download/1896/1405"),
    ("uv_prieto_2023", "https://doi.org/10.7203/SAGVNTVM.55.22980"),
]

T0 = time.time()
LOG = []
ROWS = []


def log(msg):
    line = f"[{time.time() - T0:5.0f} s] {msg}"
    LOG.append(line)
    print(line, flush=True)


def late():
    return time.time() - T0 > DEADLINE


def curl(url, dest, timeout=60, accept=None):
    cmd = ["curl", "-sS", "-L", "-m", str(timeout), "-A", UA,
           "-H", "Accept-Language: es-ES,es;q=0.9,en;q=0.8", "-o", dest,
           "-w", "%{http_code}|%{content_type}|%{url_effective}"]
    if accept:
        cmd += ["-H", "Accept: " + accept]
    cmd.append(url)
    try:
        p = subprocess.run(cmd, capture_output=True, timeout=timeout + 15)
        code, ctype, final = (p.stdout.decode("utf-8", "replace").split("|") + ["", "", ""])[:3]
        err = p.stderr.decode("utf-8", "replace").strip()
    except Exception as e:  # noqa: BLE001
        return "ERR", "", url, str(e)
    return code, ctype, final, err


def read(path):
    return open(path, "rb").read() if os.path.exists(path) else b""


def to_text(raw):
    s = re.sub(r"(?is)<(script|style|noscript|svg)[^>]*>.*?</\1>", " ", raw)
    s = re.sub(r"(?i)<br\s*/?>|</(p|div|li|h[1-6]|tr|td|th|dd|dt|section|article)>", "\n", s)
    s = re.sub(r"<[^>]+>", " ", s)
    s = html.unescape(s)
    s = re.sub(r"[ \t\r\f\v]+", " ", s)
    return re.sub(r"\n\s*\n+", "\n\n", s).strip()


def keep(key, tmp, how, url, code):
    """Store tmp as <key>.pdf or .html plus .txt; return True if the document is usable."""
    data = read(tmp)
    if data[:5] == b"%PDF-":
        dest = os.path.join(OUT, key + ".pdf")
        os.replace(tmp, dest)
        try:
            tool, text = pdftext.pdf_to_text(dest)
        except Exception as e:  # noqa: BLE001
            tool, text = "error", f"[no se pudo sacar el texto: {e}]"
        open(os.path.join(OUT, key + ".txt"), "w", encoding="utf-8").write(text)
        ROWS.append([key, how, code, "pdf", str(len(data)), f"texto {tool}: {len(text)} car.", url])
        log(f"{key}: PDF de {len(data)} bytes por {how} ({tool}, {len(text)} caracteres)")
        return True
    body = data.decode("utf-8", "replace")
    text = to_text(body)
    blocked = bool(BLOCK.search(text[:4000]))
    ok = code.startswith("200") and len(text) > 1500 and not blocked
    if ok:
        os.replace(tmp, os.path.join(OUT, key + ".html"))
        open(os.path.join(OUT, key + ".txt"), "w", encoding="utf-8").write(text)
    else:
        safe = re.sub(r"[^A-Za-z0-9_.-]", "_", how)  # no colons in Windows file names
        bad = os.path.join(OUT, "fallos", f"{key}__{safe}.txt")
        open(bad, "w", encoding="utf-8").write(text[:5000])
        if os.path.exists(tmp):
            os.remove(tmp)
    note = "BLOQUEO antirrobots" if blocked else ("ok" if ok else f"{len(text)} car. de texto")
    ROWS.append([key, how, code, "html", str(len(data)), note, url])
    log(f"{key}: {how} -> {code}, {note}")
    return ok


def minerva(key, uuid):
    tmp = os.path.join(OUT, key + ".json")
    code, _, _, err = curl(f"{MINERVA}/items/{uuid}/bundles", tmp, accept="application/json")
    try:
        bundles = json.loads(read(tmp).decode("utf-8"))["_embedded"]["bundles"]
    except Exception:  # noqa: BLE001
        ROWS.append([key, "minerva", code, "", "", f"sin lista de archivos {err[:80]}", uuid])
        log(f"{key}: Minerva sin lista de archivos ({code} {err[:80]})")
        return False
    for b in bundles:
        if b.get("name") != "ORIGINAL":
            continue
        code, _, _, err = curl(b["_links"]["bitstreams"]["href"], tmp, accept="application/json")
        try:
            streams = json.loads(read(tmp).decode("utf-8"))["_embedded"]["bitstreams"]
        except Exception:  # noqa: BLE001
            continue
        for s in streams:
            name = s.get("name", "")
            href = s["_links"]["content"]["href"]
            log(f"{key}: Minerva tiene {name}")
            part = os.path.join(OUT, key + ".part")
            code, _, _, err = curl(href, part, timeout=120)
            if keep(key, part, "minerva:" + name, href, code):
                os.remove(tmp)
                return True
    if os.path.exists(tmp):
        os.remove(tmp)
    return False


def wayback(key, target, kind):
    prefix = target.endswith("/")
    q = {"url": target, "output": "json", "filter": "statuscode:200", "limit": "-25",
         "fl": "timestamp,original,mimetype"}
    if prefix:
        q["matchType"] = "prefix"
    tmp = os.path.join(OUT, key + ".cdx")
    code, _, _, err = curl("https://web.archive.org/cdx/search/cdx?" + urllib.parse.urlencode(q), tmp, timeout=60)
    try:
        rows = json.loads(read(tmp).decode("utf-8") or "[]")[1:]
    except Exception:  # noqa: BLE001
        rows = []
    if os.path.exists(tmp):
        os.remove(tmp)
    if kind == "pdf":
        rows = [r for r in rows if "pdf" in r[2]] or [r for r in rows if "octet" in r[2]]
    else:
        rows = [r for r in rows if "html" in r[2]]
    log(f"{key}: Wayback {target}: {len(rows)} copias ({code} {err[:60]})")
    if not rows:
        ROWS.append([key, "wayback", code, kind, "0", "sin copias archivadas", target])
        return False
    for ts, original, _ in reversed(rows[-4:]):  # newest first, at most four
        if late():
            return False
        part = os.path.join(OUT, key + ".part")
        code, _, _, err = curl(f"https://web.archive.org/web/{ts}id_/{original}", part, timeout=90)
        if keep(key, part, f"wayback:{ts}", original, code):
            return True
        time.sleep(2)
    return False


def edge(url, dest):
    profile = os.path.abspath(os.path.join(BASE, "edge-perfil"))
    cmd = [EDGE, "--headless=new", "--disable-gpu", "--no-first-run", "--user-data-dir=" + profile,
           "--user-agent=" + UA, "--lang=es-ES", "--virtual-time-budget=15000", "--dump-dom", url]
    try:
        p = subprocess.run(cmd, capture_output=True, timeout=75)
        open(dest, "wb").write(p.stdout)
    except Exception as e:  # noqa: BLE001
        log(f"Edge: {e}")


def step(key, s):
    kind = s[0]
    if kind == "minerva":
        return minerva(key, s[1])
    if kind == "wayback":
        return wayback(key, s[1], s[2])
    part = os.path.join(OUT, key + ".part")
    code, _, final, err = curl(s[1], part, timeout=90)
    if err:
        log(f"{key}: curl dice: {err[:160]}")
    if kind == "rah":
        text = to_text(read(part).decode("utf-8", "replace"))
        if code == "200" and not BLOCK.search(text[:4000]) and "Fabi" not in text:
            log(f"{key}: la página llega sin la biografía ({len(text)} car.); se abre con Edge")
            edge(s[1], part)
            return keep(key, part, "edge", final or s[1], "200")
    return keep(key, part, kind, final or s[1], code or "000")


def uv_retry(key, url):
    part = os.path.join(OUT, key + ".part")
    code, _, final, err = curl(url, part, timeout=45)
    text = to_text(read(part).decode("utf-8", "replace"))
    blocked = bool(BLOCK.search(text[:4000]))
    if read(part)[:5] == b"%PDF-":
        keep(key, part, "uv", final, code)
        return
    open(os.path.join(OUT, "fallos", key + ".txt"), "w", encoding="utf-8").write(text[:3000])
    if os.path.exists(part):
        os.remove(part)
    note = "BLOQUEO antirrobots (Anubis)" if blocked else f"{len(text)} car. {err[:60]}"
    ROWS.append([key, "uv", code, "", "", note, f"{url} -> {final}"])
    log(f"{key}: {code} {final} {note}")


def write_report():
    with open(os.path.join(OUT, "informe.tsv"), "w", encoding="utf-8") as fh:
        fh.write("clave\tcomo\testado\ttipo\ttamano\tnota\turl\n")
        for r in ROWS:
            fh.write("\t".join(x.replace("\t", " ") for x in r) + "\n")
    open(os.path.join(OUT, "registro.txt"), "w", encoding="utf-8").write("\n".join(LOG) + "\n")


def main():
    os.makedirs(os.path.join(OUT, "fallos"), exist_ok=True)
    uv = list(UV_RETRIES)
    last_uv = -1e9
    for key, steps in TARGETS:
        if uv and time.time() - last_uv >= 61:
            uv_retry(*uv.pop(0))
            last_uv = time.time()
        for s in steps:
            if late():
                ROWS.append([key, s[0], "", "", "", "sin tiempo", str(s[1])])
                continue
            try:
                if step(key, s):
                    break
            except Exception as e:  # noqa: BLE001
                ROWS.append([key, s[0], "ERR", "", "", str(e)[:120], str(s[1])])
                log(f"{key}: error {e}")
        write_report()
    while uv and not late():
        time.sleep(max(0.0, 61 - (time.time() - last_uv)))
        uv_retry(*uv.pop(0))
        last_uv = time.time()
    write_report()
    log(f"hecho en {time.time() - T0:.0f} s")
    write_report()


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    main()
