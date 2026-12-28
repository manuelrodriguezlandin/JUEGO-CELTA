#!/usr/bin/env python3
"""Makes the MP4 of a film of the game (primera.ps1 -Video) and its sheet of stills, with nothing to install.

    python tools/unreal/video.py game/Saved/Video docs/capturas/video/partida.mp4 --fps 12 --kbps 700

The frames (f_00001.png...) are drawn on a canvas in the Edge that Windows brings, with no window, and its
MediaRecorder writes the H.264 MP4 (a WebM if that Edge cannot); it goes at the speed of the film. The sheet, six
frames in 3 x 2, goes beside it with the same name and "-lamina.jpg". Only the standard library.
"""
import argparse
import http.server
import pathlib
import struct
import subprocess
import sys
import tempfile
import threading

PAGE = """<!doctype html><meta charset="utf-8"><canvas id="c"></canvas><script>
const N=%(count)d, FPS=%(fps)s, BPS=%(bps)d, STILLS=%(stills)s;
const c=document.getElementById('c'), x=c.getContext('2d');
const load=i=>new Promise((ok,no)=>{const m=new Image();m.onload=()=>m.decode().then(()=>ok(m),no);m.onerror=no;m.src='/f/'+i;});
const post=(p,b)=>fetch(p,{method:'POST',body:b});
(async()=>{try{
  const first=await load(0); c.width=first.width&~1; c.height=first.height&~1;
  const w=c.width/2|0,h=c.height/2|0, s=document.createElement('canvas'); s.width=w*3; s.height=h*2;
  for(let k=0;k<STILLS.length;k++) s.getContext('2d').drawImage(await load(STILLS[k]),(k%%3)*w,(k/3|0)*h,w,h);
  await post('/sheet',await new Promise(r=>s.toBlob(r,'image/jpeg',0.86)));
  const type=['video/mp4;codecs=avc1.640028','video/mp4;codecs=avc1.42E01F','video/mp4','video/webm;codecs=vp9'].find(t=>MediaRecorder.isTypeSupported(t));
  const stream=c.captureStream(0), track=stream.getVideoTracks()[0];
  const rec=new MediaRecorder(stream,{mimeType:type,videoBitsPerSecond:BPS}), parts=[];
  rec.ondataavailable=e=>parts.push(e.data); const done=new Promise(r=>rec.onstop=r);
  const next=[]; let asked=0; const fill=()=>{while(next.length<24&&asked<N) next.push(load(asked++));};
  fill(); await Promise.all(next.slice(0,12)); x.drawImage(first,0,0); rec.start(); const t0=performance.now();
  for(let i=0;i<N;i++){const m=await next.shift(); fill();
    const wait=t0+i*1000/FPS-performance.now(); if(wait>0) await new Promise(r=>setTimeout(r,wait));
    x.drawImage(m,0,0); track.requestFrame();}
  await new Promise(r=>setTimeout(r,1000/FPS)); rec.stop(); await done;
  await post('/video?'+encodeURIComponent(type),new Blob(parts));
}catch(e){await post('/error',String(e&&e.stack||e));}})();
</script>"""


def boxes(data: bytes, start: int, end: int):
    """The MP4 boxes between two offsets: (type, start of the content, end)."""
    while start + 8 <= end:
        size, kind = struct.unpack(">I4s", data[start:start + 8])
        head = 8
        if size == 1:
            size, head = struct.unpack(">Q", data[start + 8:start + 16])[0], 16
        size = size or end - start
        yield kind, start + head, start + size
        start += size


def inside(data: bytes, start: int, end: int, *path: bytes):
    """The content of the first box of a path (b"moov", b"trak"...)."""
    for kind, a, b in boxes(data, start, end):
        if kind == path[0]:
            return (a, b) if len(path) == 1 else inside(data, a, b, *path[1:])
    raise ValueError(f"no box {path[0]!r}")


def whole(data: bytes) -> bytes:
    """The recorder's MP4 comes in fragments, with no index: many players would show only its first seconds. The same
    pictures with one index in front (one video track, no sound)."""
    def box(kind: bytes, *parts: bytes) -> bytes:
        body = b"".join(parts)
        return struct.pack(">I4s", len(body) + 8, kind) + body

    top = (0, len(data))
    media = (b"moov", b"trak", b"mdia")
    a, _ = inside(data, *top, *media, b"mdhd")
    scale = struct.unpack(">I", data[a + 20:a + 24] if data[a] == 1 else data[a + 12:a + 16])[0]
    a, b = inside(data, *top, *media, b"minf", b"stbl", b"stsd")
    description = box(b"stsd", data[a:b])
    a, b = inside(data, *top, b"moov", b"trak", b"tkhd")
    size = data[b - 8:b]
    samples = []  # (offset, size, duration, key)
    for kind, at, end in boxes(data, *top):
        if kind != b"moof":
            continue
        a, b = inside(data, at, end, b"traf", b"tfhd")
        flags = struct.unpack(">I", data[a:a + 4])[0] & 0xFFFFFF
        cursor = a + 8
        base = at - 8
        common = {"duration": 0, "size": 0, "flags": 0}
        if flags & 0x1:
            base = struct.unpack(">Q", data[cursor:cursor + 8])[0]
            cursor += 8
        cursor += 4 if flags & 0x2 else 0
        for bit, name in ((0x8, "duration"), (0x10, "size"), (0x20, "flags")):
            if flags & bit:
                common[name] = struct.unpack(">I", data[cursor:cursor + 4])[0]
                cursor += 4
        traf = inside(data, at, end, b"traf")
        for part, a, b in boxes(data, *traf):
            if part != b"trun":
                continue
            flags, count = struct.unpack(">II", data[a:a + 8])
            cursor, offset, first = a + 8, base, None
            if flags & 0x1:
                offset = base + struct.unpack(">i", data[cursor:cursor + 4])[0]
                cursor += 4
            if flags & 0x4:
                first = struct.unpack(">I", data[cursor:cursor + 4])[0]
                cursor += 4
            for index in range(count):
                one = dict(common)
                if index == 0 and first is not None:
                    one["flags"] = first
                for bit, name in ((0x100, "duration"), (0x200, "size"), (0x400, "flags")):
                    if flags & bit:
                        one[name] = struct.unpack(">I", data[cursor:cursor + 4])[0]
                        cursor += 4
                cursor += 4 if flags & 0x800 else 0
                samples.append((offset, one["size"], one["duration"], not one["flags"] & 0x10000))
                offset += one["size"]
    if not samples:
        return data  # already whole
    total = sum(s[2] for s in samples)
    matrix = struct.pack(">9i", 0x10000, 0, 0, 0, 0x10000, 0, 0, 0, 0x40000000)
    keys = [i + 1 for i, s in enumerate(samples) if s[3]]

    def moov(first: int) -> bytes:
        table = box(b"stbl", description,
                    box(b"stts", struct.pack(">II", 0, len(samples)), *(struct.pack(">II", 1, s[2]) for s in samples)),
                    box(b"stss", struct.pack(">II", 0, len(keys)), *(struct.pack(">I", k) for k in keys)),
                    box(b"stsc", struct.pack(">IIIII", 0, 1, 1, len(samples), 1)),
                    box(b"stsz", struct.pack(">III", 0, 0, len(samples)), *(struct.pack(">I", s[1]) for s in samples)),
                    box(b"stco", struct.pack(">III", 0, 1, first)))
        information = box(b"minf", box(b"vmhd", struct.pack(">I8x", 1)),
                          box(b"dinf", box(b"dref", struct.pack(">II", 0, 1), box(b"url ", struct.pack(">I", 1)))), table)
        track = box(b"trak", box(b"tkhd", struct.pack(">IIIIII8xHHHH", 3, 0, 0, 1, 0, total, 0, 0, 0, 0), matrix, size),
                    box(b"mdia", box(b"mdhd", struct.pack(">IIIIIHH", 0, 0, 0, scale, total, 0x55C4, 0)),
                        box(b"hdlr", struct.pack(">II4s12x", 0, 0, b"vide"), b"video\0"), information))
        return box(b"moov", box(b"mvhd", struct.pack(">IIIIIIH10x", 0, 0, 0, scale, total, 0x10000, 0x100), matrix, bytes(24),
                                struct.pack(">I", 2)), track)

    head = box(b"ftyp", b"isom", struct.pack(">I", 512), b"isomiso2avc1mp41")
    start = len(head) + len(moov(0)) + 8
    return head + moov(start) + box(b"mdat", *(data[s[0]:s[0] + s[1]] for s in samples))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("frames", type=pathlib.Path)
    parser.add_argument("out", type=pathlib.Path)
    parser.add_argument("--fps", type=float, default=12.0)
    parser.add_argument("--kbps", type=int, default=700)
    parser.add_argument("--stills", default="", help="six frame numbers for the sheet (default: evenly)")
    parser.add_argument("--edge", default=r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
    args = parser.parse_args()
    frames = sorted(args.frames.glob("f_*.png"))
    if not frames:
        print("VIDEO: ERROR no hay fotogramas en", args.frames)
        return 1
    count = len(frames)
    stills = [min(count - 1, int(s) - 1) for s in args.stills.split(",")] if args.stills else [int((k + 0.5) * count / 6) for k in range(6)]
    page = (PAGE % {"count": count, "fps": args.fps, "bps": args.kbps * 1000, "stills": stills}).encode()
    args.out.parent.mkdir(parents=True, exist_ok=True)
    sheet = args.out.with_name(args.out.stem + "-lamina.jpg")
    done = threading.Event()
    result = {"error": "Edge no ha contestado"}

    class Handler(http.server.BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def do_GET(self):
            body, kind = page, "text/html"
            if self.path.startswith("/f/"):
                body, kind = frames[int(self.path[3:])].read_bytes(), "image/png"
            elif self.path != "/":
                body = b""
            self.send_response(200)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_POST(self):
            body = self.rfile.read(int(self.headers["Content-Length"]))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            if self.path == "/sheet":
                sheet.write_bytes(body)
            elif self.path.startswith("/video"):
                target = args.out if "mp4" in self.path else args.out.with_suffix(".webm")
                body = whole(body) if "mp4" in self.path else body
                target.write_bytes(body)
                result.clear()
                result["ok"] = f"{target} ({len(body) / 1e6:.1f} MB, {count / args.fps:.0f} s)"
                done.set()
            else:
                result["error"] = body.decode(errors="replace")
                done.set()

    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        edge = subprocess.Popen([args.edge, "--headless=new", "--no-first-run", "--disable-background-timer-throttling",
                                 f"--user-data-dir={profile}", f"http://127.0.0.1:{server.server_address[1]}/"],
                                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        done.wait(count / args.fps * 3 + 120)
        edge.terminate()
        edge.wait(20)
    server.shutdown()
    print("VIDEO: OK " + result["ok"] if "ok" in result else "VIDEO: ERROR " + result["error"])
    return 0 if "ok" in result else 1


if __name__ == "__main__":
    sys.exit(main())
