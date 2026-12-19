"""Minimal PDF text extractor, standard library only (for a PC without pdftotext or pypdf).

Handles FlateDecode streams, object streams, ToUnicode CMaps, simple encodings with
/Differences, page trees with inherited resources and form XObjects. Good enough to read
journal articles; not a general PDF library.
"""
import re
import unicodedata
import zlib

OBJ_RE = re.compile(rb"(\d+)\s+(\d+)\s+obj\b")
REF_RE = re.compile(rb"\s*(\d+)\s+(\d+)\s+R(?![A-Za-z])")
DELIMS = b" \t\r\n\f\x00/[]()<>{}%"

GLYPHS = {
    "space": " ", "exclam": "!", "quotedbl": '"', "numbersign": "#", "dollar": "$", "percent": "%",
    "ampersand": "&", "quotesingle": "'", "quoteright": "\u2019", "quoteleft": "\u2018",
    "parenleft": "(", "parenright": ")", "asterisk": "*", "plus": "+", "comma": ",", "hyphen": "-",
    "period": ".", "slash": "/", "colon": ":", "semicolon": ";", "less": "<", "equal": "=",
    "greater": ">", "question": "?", "at": "@", "bracketleft": "[", "backslash": "\\",
    "bracketright": "]", "underscore": "_", "braceleft": "{", "bar": "|", "braceright": "}",
    "asciitilde": "~", "quotedblleft": "\u201c", "quotedblright": "\u201d", "endash": "\u2013",
    "emdash": "\u2014", "bullet": "\u2022", "ellipsis": "\u2026", "fi": "fi", "fl": "fl", "ff": "ff",
    "ffi": "ffi", "ffl": "ffl", "guillemotleft": "\u00ab", "guillemotright": "\u00bb",
    "questiondown": "\u00bf", "exclamdown": "\u00a1", "ordfeminine": "\u00aa", "ordmasculine": "\u00ba",
    "degree": "\u00b0", "periodcentered": "\u00b7", "section": "\u00a7", "paragraph": "\u00b6",
    "copyright": "\u00a9", "registered": "\u00ae", "plusminus": "\u00b1", "multiply": "\u00d7",
    "minus": "\u2212", "quotesinglbase": "\u201a", "quotedblbase": "\u201e", "dagger": "\u2020",
    "germandbls": "\u00df", "ae": "\u00e6", "AE": "\u00c6", "oe": "\u0153", "OE": "\u0152",
    "oslash": "\u00f8", "Oslash": "\u00d8", "dotlessi": "\u0131", "nbspace": " ", "uni00A0": " ",
    "zero": "0", "one": "1", "two": "2", "three": "3", "four": "4", "five": "5", "six": "6",
    "seven": "7", "eight": "8", "nine": "9", "onehalf": "\u00bd", "onequarter": "\u00bc",
    "threequarters": "\u00be", "acute": "\u00b4", "grave": "`", "dieresis": "\u00a8",
    "cedilla": "\u00b8", "circumflex": "^", "tilde": "~", "macron": "\u00af",
}
ACCENTS = {"acute": "ACUTE", "grave": "GRAVE", "circumflex": "CIRCUMFLEX", "dieresis": "DIAERESIS",
           "tilde": "TILDE", "cedilla": "CEDILLA", "ring": "RING ABOVE", "caron": "CARON",
           "macron": "MACRON", "breve": "BREVE", "dotaccent": "DOT ABOVE", "ogonek": "OGONEK"}


def glyph_to_text(name):
    if name in GLYPHS:
        return GLYPHS[name]
    if len(name) == 1:
        return name
    m = re.fullmatch(r"uni([0-9A-Fa-f]{4})+", name)
    if m:
        return "".join(chr(int(name[i:i + 4], 16)) for i in range(3, len(name), 4))
    m = re.fullmatch(r"u([0-9A-Fa-f]{4,6})", name)
    if m:
        return chr(int(m.group(1), 16))
    m = re.fullmatch(r"([A-Za-z])(acute|grave|circumflex|dieresis|tilde|cedilla|ring|caron|macron|breve|dotaccent|ogonek)", name)
    if m:
        size = "SMALL" if m.group(1).islower() else "CAPITAL"
        try:
            return unicodedata.lookup(f"LATIN {size} LETTER {m.group(1).upper()} WITH {ACCENTS[m.group(2)]}")
        except KeyError:
            return m.group(1)
    base = name.split(".")[0].split("_")[0]
    if base != name and base:
        return glyph_to_text(base)
    return ""


def inflate(data):
    try:
        return zlib.decompress(data)
    except Exception:  # noqa: BLE001
        try:
            return zlib.decompressobj().decompress(data)
        except Exception:  # noqa: BLE001
            return b""


def balanced(s, i, open_b, close_b):
    """Return the end index (exclusive) of the balanced group starting at s[i]."""
    depth, n = 0, len(s)
    while i < n:
        if s.startswith(open_b, i):
            depth += 1
            i += len(open_b)
            continue
        if s.startswith(close_b, i):
            depth -= 1
            i += len(close_b)
            if depth == 0:
                return i
            continue
        if s[i:i + 1] == b"(":  # skip literal strings
            d = 0
            while i < n:
                c = s[i:i + 1]
                if c == b"\\":
                    i += 2
                    continue
                if c == b"(":
                    d += 1
                elif c == b")":
                    d -= 1
                    if d == 0:
                        break
                i += 1
        i += 1
    return n


def entry(d, key):
    """Raw value of /key in dictionary text d (dict, array, reference or token), or None."""
    for m in re.finditer(rb"/" + re.escape(key) + rb"(?=[\s/<\[(0-9+-])", d):
        i = m.end()
        while i < len(d) and d[i:i + 1] in b" \t\r\n\f":
            i += 1
        if d.startswith(b"<<", i):
            return d[i:balanced(d, i, b"<<", b">>")]
        if d.startswith(b"[", i):
            return d[i:balanced(d, i, b"[", b"]")]
        r = REF_RE.match(d, i)
        if r:
            return r.group(0)
        j = i
        while j < len(d) and d[j:j + 1] not in b" \t\r\n\f/[]<>()":
            j += 1
        if j == i and d.startswith(b"/", i):
            j = i + 1
            while j < len(d) and d[j:j + 1] not in b" \t\r\n\f/[]<>()":
                j += 1
        return d[i:j]
    return None


class Pdf:
    def __init__(self, data):
        self.data = data
        self.objs = {}
        self._parse()

    def _parse(self):
        data = self.data
        skip_until = 0
        for m in OBJ_RE.finditer(data):
            if m.start() < skip_until:
                continue
            num, start = int(m.group(1)), m.end()
            i_end = data.find(b"endobj", start)
            i_st = data.find(b"stream", start)
            if i_st != -1 and (i_end == -1 or i_st < i_end):
                head = data[start:i_st]
                s = i_st + 6
                if data[s:s + 2] == b"\r\n":
                    s += 2
                elif data[s:s + 1] in (b"\n", b"\r"):
                    s += 1
                length = entry(head, b"Length")
                raw = None
                if length is not None and re.fullmatch(rb"\d+", length.strip()):
                    n = int(length)
                    if data[s + n:s + n + 40].lstrip().startswith(b"endstream"):
                        raw = data[s:s + n]
                if raw is None:
                    e = data.find(b"endstream", s)
                    raw = data[s:e if e != -1 else len(data)]
                self.objs[num] = (head, raw)
                skip_until = s + len(raw)
            else:
                self.objs[num] = (data[start:i_end if i_end != -1 else len(data)], None)
        for num, (head, raw) in list(self.objs.items()):
            if raw is not None and re.search(rb"/Type\s*/ObjStm", head):
                self._objstm(head, self.stream(num))

    def _objstm(self, head, body):
        try:
            n, first = int(entry(head, b"N")), int(entry(head, b"First"))
        except (TypeError, ValueError):
            return
        nums = re.findall(rb"\d+", body[:first])
        pairs = [(int(nums[k]), int(nums[k + 1])) for k in range(0, min(len(nums), 2 * n) - 1, 2)]
        for k, (num, off) in enumerate(pairs):
            end = pairs[k + 1][1] if k + 1 < len(pairs) else len(body) - first
            if num not in self.objs:
                self.objs[num] = (body[first + off:first + end], None)

    def stream(self, num):
        head, raw = self.objs.get(num, (b"", None))
        if raw is None:
            return b""
        filt = entry(head, b"Filter") or b""
        if b"FlateDecode" in filt:
            return inflate(raw)
        if filt.strip():
            return b""
        return raw

    def resolve(self, val):
        if val is None:
            return None
        r = REF_RE.match(val)
        if r:
            return self.objs.get(int(r.group(1)), (b"", None))[0]
        return val

    def ref_num(self, val):
        r = REF_RE.match(val or b"")
        return int(r.group(1)) if r else None

    # --- pages -------------------------------------------------------------
    def pages(self):
        out = []
        cat = None
        for num in sorted(self.objs):
            if re.search(rb"/Type\s*/Catalog", self.objs[num][0]):
                cat = self.objs[num][0]
        root = self.ref_num(entry(cat, b"Pages")) if cat else None
        seen = set()

        def walk(num, res, depth):
            if num in seen or depth > 40 or num not in self.objs:
                return
            seen.add(num)
            head = self.objs[num][0]
            own = entry(head, b"Resources")
            res = own if own is not None else res
            if re.search(rb"/Type\s*/Pages\b", head):
                for k in re.findall(rb"(\d+)\s+\d+\s+R", entry(head, b"Kids") or b""):
                    walk(int(k), res, depth + 1)
            else:
                out.append((num, head, res))

        if root is not None:
            walk(root, None, 0)
        if not out:
            for num in sorted(self.objs):
                head = self.objs[num][0]
                if re.search(rb"/Type\s*/Page(?!s)\b", head):
                    out.append((num, head, entry(head, b"Resources")))
        return out

    def fonts(self, res):
        fonts = {}
        res = self.resolve(res) or b""
        fd = self.resolve(entry(res, b"Font")) or b""
        for name, num in re.findall(rb"/([^\s/<>\[\]()]+)\s+(\d+)\s+\d+\s+R", fd):
            fonts[name] = Font(self, int(num))
        return fonts

    def xobjects(self, res):
        res = self.resolve(res) or b""
        xd = self.resolve(entry(res, b"XObject")) or b""
        return {name: int(num) for name, num in re.findall(rb"/([^\s/<>\[\]()]+)\s+(\d+)\s+\d+\s+R", xd)}

    def page_texts(self):
        texts = []
        for num, head, res in self.pages():
            contents = entry(head, b"Contents") or b""
            body = b"\n".join(self.stream(int(k)) for k in re.findall(rb"(\d+)\s+\d+\s+R", contents))
            try:
                texts.append(run(self, body, res, 0))
            except Exception as e:  # noqa: BLE001
                texts.append(f"[error de lectura en esta página: {e}]")
        return texts


class Font:
    def __init__(self, pdf, num):
        head = pdf.objs.get(num, (b"", None))[0]
        self.cmap, self.width, self.diff = {}, 1, {}
        self.base = "cp1252"
        tu = pdf.ref_num(entry(head, b"ToUnicode"))
        type0 = re.search(rb"/Subtype\s*/Type0", head) is not None
        if tu is not None:
            self.cmap, self.width = parse_cmap(pdf.stream(tu))
        if type0:
            self.width = 2 if not self.cmap or self.width < 2 else self.width
        else:
            self.width = 1  # simple fonts always use one-byte codes
        enc = entry(head, b"Encoding")
        enc_d = pdf.resolve(enc) if enc else b""
        if enc_d and b"MacRoman" in enc_d:
            self.base = "mac_roman"
        diffs = entry(enc_d or b"", b"Differences") if enc_d and enc_d.startswith(b"<<") else None
        if diffs:
            code = 0
            for tok in re.findall(rb"\d+|/[^\s/\[\]]+", diffs):
                if tok.startswith(b"/"):
                    self.diff[code] = glyph_to_text(tok[1:].decode("latin-1"))
                    code += 1
                else:
                    code = int(tok)

    def simple(self, code):
        if code in self.diff:
            return self.diff[code]
        return bytes([code & 255]).decode(self.base, "replace")

    def decode(self, b):
        w = self.width
        if self.cmap:
            out = []
            for i in range(0, len(b) - w + 1, w):
                code = int.from_bytes(b[i:i + w], "big")
                if code in self.cmap:
                    out.append(self.cmap[code])
                elif w == 1:
                    out.append(self.simple(code))
            return "".join(out)
        if w == 2:
            return ""
        return "".join(self.simple(c) for c in b)


def hex_text(h):
    if len(h) % 2:
        h += b"0"
    try:
        return bytes.fromhex(h.decode()).decode("utf-16-be", "replace")
    except ValueError:
        return ""


def parse_cmap(s):
    m, width = {}, None
    for block in re.findall(rb"begincodespacerange(.*?)endcodespacerange", s, re.S):
        h = re.findall(rb"<([0-9A-Fa-f]+)>", block)
        if h:
            width = len(h[0]) // 2
    for block in re.findall(rb"beginbfchar(.*?)endbfchar", s, re.S):
        for src, dst in re.findall(rb"<([0-9A-Fa-f]+)>\s*<([0-9A-Fa-f]*)>", block):
            m[int(src, 16)] = hex_text(dst)
            width = width or len(src) // 2
    for block in re.findall(rb"beginbfrange(.*?)endbfrange", s, re.S):
        for a, b, rest in re.findall(rb"<([0-9A-Fa-f]+)>\s*<([0-9A-Fa-f]+)>\s*(\[[^\]]*\]|<[0-9A-Fa-f]*>)", block):
            lo, hi = int(a, 16), int(b, 16)
            if rest.startswith(b"["):
                for k, it in enumerate(re.findall(rb"<([0-9A-Fa-f]*)>", rest)):
                    m[lo + k] = hex_text(it)
            else:
                dst = rest[1:-1]
                base, n = int(dst or b"0", 16), len(dst)
                for c in range(lo, min(hi, lo + 65535) + 1):
                    m[c] = hex_text(f"{base + c - lo:0{n}X}".encode())
            width = width or len(a) // 2
    return m, width or 1


def tokens(s):
    i, n = 0, len(s)
    while i < n:
        c = s[i]
        if c in b" \t\r\n\f\x00":
            i += 1
            continue
        if c == 0x25:
            j = s.find(b"\n", i)
            i = n if j < 0 else j
            continue
        if c == 0x28:
            depth, i, out = 1, i + 1, bytearray()
            while i < n:
                ch = s[i]
                if ch == 0x5C:
                    i += 1
                    if i >= n:
                        break
                    e = s[i]
                    if e in b"nrtbf":
                        out.append({110: 10, 114: 13, 116: 9, 98: 8, 102: 12}[e])
                        i += 1
                    elif 0x30 <= e <= 0x37:
                        j = i
                        while j < n and j < i + 3 and 0x30 <= s[j] <= 0x37:
                            j += 1
                        out.append(int(s[i:j], 8) & 255)
                        i = j
                    elif e in b"\r\n":
                        i += 1
                        if e == 13 and i < n and s[i] == 10:
                            i += 1
                    else:
                        out.append(e)
                        i += 1
                    continue
                if ch == 0x28:
                    depth += 1
                elif ch == 0x29:
                    depth -= 1
                    if depth == 0:
                        i += 1
                        break
                out.append(ch)
                i += 1
            yield "str", bytes(out)
            continue
        if c == 0x3C:
            if s[i + 1:i + 2] == b"<":
                yield "op", b"<<"
                i += 2
                continue
            j = s.find(b">", i)
            j = n if j < 0 else j
            hx = re.sub(rb"\s", b"", s[i + 1:j])
            if len(hx) % 2:
                hx += b"0"
            try:
                yield "str", bytes.fromhex(hx.decode())
            except ValueError:
                pass
            i = j + 1
            continue
        if c == 0x3E:
            yield "op", b">>"
            i += 2 if s[i + 1:i + 2] == b">" else 1
            continue
        if c in b"[]":
            yield "op", bytes([c])
            i += 1
            continue
        if c == 0x2F:
            j = i + 1
            while j < n and s[j] not in DELIMS:
                j += 1
            yield "name", s[i + 1:j]
            i = j
            continue
        j = i
        while j < n and s[j] not in DELIMS:
            j += 1
        if j == i:
            i += 1
            continue
        tok, i = s[i:j], j
        try:
            yield "num", float(tok)
        except ValueError:
            yield "op", tok


INLINE_IMG = re.compile(rb"\bBI\b.*?\bID\b.*?\bEI\b", re.S)


def run(pdf, body, res, depth):
    fonts, xobjs = pdf.fonts(res), pdf.xobjects(res)
    body = INLINE_IMG.sub(b" ", body)
    out, stack, arr, cur, last_y = [], [], None, None, None

    def emit(t):
        if t:
            out.append(t)

    for kind, val in tokens(body):
        if kind == "op" and val == b"[":
            arr = []
            continue
        if kind == "op" and val == b"]":
            stack.append(("arr", arr or []))
            arr = None
            continue
        if arr is not None:
            arr.append((kind, val))
            continue
        if kind != "op":
            stack.append((kind, val))
            continue
        op = val
        nums = [v for k, v in stack if k == "num"]
        if op == b"Tf":
            names = [v for k, v in stack if k == "name"]
            cur = fonts.get(names[-1]) if names else None
        elif op in (b"Tj", b"'", b'"'):
            if op != b"Tj":
                emit("\n")
            strs = [v for k, v in stack if k == "str"]
            if strs:
                emit(cur.decode(strs[-1]) if cur else strs[-1].decode("latin-1"))
        elif op == b"TJ":
            arrs = [v for k, v in stack if k == "arr"]
            for k, v in (arrs[-1] if arrs else []):
                if k == "str":
                    emit(cur.decode(v) if cur else v.decode("latin-1"))
                elif k == "num" and v < -180:
                    emit(" ")
        elif op in (b"Td", b"TD"):
            if len(nums) >= 2:
                if abs(nums[-1]) > 0.01:
                    emit("\n")
                elif abs(nums[-2]) > 0.01 and out and not out[-1].endswith(" "):
                    emit(" ")
        elif op == b"T*":
            emit("\n")
        elif op == b"Tm":
            if len(nums) >= 6:
                y = nums[-1]
                if last_y is None or abs(y - last_y) > 0.5:
                    emit("\n")
                elif out and not out[-1].endswith(" "):
                    emit(" ")
                last_y = y
        elif op == b"Do" and depth < 3:
            names = [v for k, v in stack if k == "name"]
            num = xobjs.get(names[-1]) if names else None
            if num is not None:
                head = pdf.objs.get(num, (b"", None))[0]
                if re.search(rb"/Subtype\s*/Form", head):
                    sub_res = entry(head, b"Resources")
                    emit("\n" + run(pdf, pdf.stream(num), sub_res if sub_res is not None else res, depth + 1) + "\n")
        stack = []
    text = "".join(out)
    text = re.sub(r"[ \t\u00a0]+", " ", text)
    return "\n".join(line.strip() for line in text.split("\n") if line.strip())


def pdf_to_text(path):
    data = open(path, "rb").read()
    try:
        pages, how = Pdf(data).page_texts(), "propio"
    except Exception:  # noqa: BLE001
        pages, how = [], "propio (falló)"
    if sum(len(t) for t in pages) < 500:  # scanned or unusual PDF: try pypdf if it is installed
        try:
            import pypdf  # noqa: PLC0415
            pages, how = [(p.extract_text() or "") for p in pypdf.PdfReader(path).pages], "pypdf"
        except Exception:  # noqa: BLE001
            pass
    return how, "".join(f"\n\n===== página del PDF {k + 1} =====\n{t}" for k, t in enumerate(pages))


if __name__ == "__main__":
    import sys
    print(Pdf(open(sys.argv[1], "rb").read()).page_texts()[int(sys.argv[2]) if len(sys.argv) > 2 else 0])
