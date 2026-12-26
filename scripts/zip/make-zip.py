#!/usr/bin/env python3
"""make-zip.py system.img boot.img NAME output.zip : flashable zip for TWRP (see update-binary).

system.img is the Android sparse image of the build. It is unpacked and stored as gzip, the only
compression that TWRP for the Note8 has besides the zip's own (which stops at 4 GB)."""
import concurrent.futures as cf, gzip, hashlib, os, struct, sys, zipfile
src, boot, name, dst = sys.argv[1:5]; STEP = 16 << 20

def raw(path):
    """Yield the unpacked image in pieces."""
    with open(path, "rb") as f:
        magic, major, _, fh, ch, blk, blocks, chunks, _ = struct.unpack("<I4H4I", f.read(28))
        assert magic == 0xed26ff3a and major == 1, "not a sparse image"
        f.seek(fh); done = 0
        for _ in range(chunks):
            kind, _, n, total = struct.unpack("<2H2I", f.read(12)); f.seek(ch - 12, 1); left = n * blk; done += n
            if kind == 0xcac1:
                assert total == ch + left
                while left: b = f.read(min(left, STEP)); assert b; left -= len(b); yield b
            elif kind in (0xcac2, 0xcac3):
                fill = f.read(4) if kind == 0xcac2 else b"\0" * 4
                while left: k = min(left, STEP); left -= k; yield fill * (k // 4)
            elif kind == 0xcac4: f.read(total - ch); done -= n
            else: raise SystemExit("unknown chunk %x" % kind)
        assert done == blocks, (done, blocks)

def pieces(path):
    buf = bytearray()
    for b in raw(path):
        buf += b
        while len(buf) >= STEP: yield bytes(buf[:STEP]); del buf[:STEP]
    if buf: yield bytes(buf)

tmp = dst + ".system.gz"; h, hz, size = hashlib.sha256(), hashlib.sha256(), 0
with open(tmp, "wb") as out, cf.ThreadPoolExecutor() as pool:
    q = []
    def put():
        z = q.pop(0).result(); hz.update(z); out.write(z)
    for b in pieces(src):
        h.update(b); size += len(b); q.append(pool.submit(gzip.compress, b, 9, mtime=0))
        if len(q) > 2 * (os.cpu_count() or 4): put()
    while q: put()
bd = open(boot, "rb").read()
info = f'''NAME="{name}"
SYSTEM_SIZE={size}
SYSTEM_SHA={h.hexdigest()}
SYSTEM_GZ_SHA={hz.hexdigest()}
BOOT_SIZE={len(bd)}
BOOT_SHA={hashlib.sha256(bd).hexdigest()}
'''
here = os.path.dirname(os.path.abspath(__file__)); M = "META-INF/com/google/android/"
with zipfile.ZipFile(dst, "w", zipfile.ZIP_STORED, allowZip64=False) as z:
    ub = open(os.path.join(here, "update-binary"), "rb").read(); assert b"\r" not in ub
    z.writestr(M + "update-binary", ub); z.writestr(M + "updater-script", "# see update-binary\n"); z.writestr("info", info)
    z.write(boot, "boot.img"); z.write(tmp, "system.img.gz")
os.remove(tmp); print(info + f"{dst}: {os.path.getsize(dst)} bytes")
