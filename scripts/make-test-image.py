"""Make a greatlte test boot.img from a working one (Android header v0, one DTB in a DTBH container).
usage: make-test-image.py in.img out.img [--kernel Image] [--gpu KHZ] [--little KHZ] [--camera]
 --kernel  replace the kernel
 --gpu     572000, 683000 or 764000: highest GPU clock (839 MHz hung in the test). Needs a kernel with patch 0010.
           Steps above 572 get the voltage of Samsung's own table (ECT table 1, group 0), and
           the big cores are held to 2002 MHz at those steps, as Samsung does at 546 MHz.
 --little  1794000: highest clock of the little cores (1690 without it). Needs a kernel with patch 0010.
 --camera  camera RAM 350 -> 352 MB, lent out as file cache while the camera is closed"""
import argparse, hashlib, struct
VOLT = {683000: 768750, 764000: 781250}
# load in % below / above which the GPU goes a step down / up. Samsung's 98/100 for these steps can never go up.
LOAD = {546000: (78, 95), 572000: (78, 95), 683000: (78, 95)}
a = argparse.ArgumentParser(); a.add_argument('src'); a.add_argument('dst'); a.add_argument('--kernel')
a.add_argument('--gpu', type=int, choices=[572000, 683000, 764000]); a.add_argument('--little', type=int, choices=[1794000]); a.add_argument('--camera', action='store_true'); a = a.parse_args()
src = open(a.src, 'rb').read()
h = list(struct.unpack('<10I', src[8:48])); ks, rs, ss, ps, ds = h[0], h[2], h[4], h[7], h[8]
up = lambda n: (n + ps - 1) // ps * ps
k, r = ps, ps + up(ks); s = r + up(rs); d = s + up(ss); end = d + up(ds)
K, Rd, Se, D, tail = src[k:k + ks], src[r:r + rs], src[s:s + ss], src[d:d + ds], src[end:]
assert src[:8] == b'ANDROID!' and D[:4] == b'DTBH' and struct.unpack('<I', D[8:12])[0] == 1 and tail == b'SEANDROIDENFORCE'
if a.kernel:
    new = open(a.kernel, 'rb').read(); assert new[56:60] == K[56:60] == b'ARM\x64', 'not a raw arm64 Image'; K = new
off, slot = struct.unpack('<2I', D[32:40]); assert off + slot == ds
f = bytearray(D[off:off + slot]); H = list(struct.unpack('>10I', f[:40])); f = f[:H[1]]
u32 = lambda *v: struct.pack('>%dI' % len(v), *v)
def edit(f, node, change=None, add=None):
    """change: {name: function(old bytes) -> new bytes of the same length}; add: {name: bytes}, put first in the node"""
    H = list(struct.unpack('>10I', f[:40])); st, sg, sgl, stl = H[2], H[3], H[8], H[9]; assert st + stl == sg and sg + sgl == H[1]
    pos, path, seen, ins = st, [], set(), None; change = change or {}; add = add or {}
    while True:
        t, = struct.unpack('>I', f[pos:pos + 4]); pos += 4
        if t == 1:
            e = f.index(0, pos); path.append(f[pos:e].decode()); pos = (e + 4) & ~3
            if '/'.join(path) == node: assert ins is None; ins = pos
        elif t == 2: path.pop()
        elif t == 3:
            n, o = struct.unpack('>2I', f[pos:pos + 8]); pos += 8
            if '/'.join(path) == node:
                name = f[sg + o:f.index(0, sg + o)].decode(); assert name not in add, name + ' exists'
                if name in change:
                    new = change[name](bytes(f[pos:pos + n])); assert len(new) == n; f[pos:pos + n] = new; seen.add(name)
            pos = (pos + n + 3) & ~3
        elif t == 9: break
        else: assert t == 4
    assert ins and seen == set(change), (node, seen)
    st_new = b''; str_new = b''
    for name, val in add.items():
        assert len(val) % 4 == 0; st_new += u32(3, len(val), sgl + len(str_new)) + val; str_new += name.encode() + b'\0'
    f = f[:ins] + st_new + f[ins:] + str_new
    H[1] += len(st_new) + len(str_new); H[3] += len(st_new); H[8] += len(str_new); H[9] += len(st_new); f[:40] = u32(*H); assert len(f) == H[1]
    return f
def was(old, new):
    def g(v): assert v == old, v.hex(); return new
    return g
if a.gpu:
    def table(v):
        t = [list(struct.unpack('>7I', v[i:i + 28])) for i in range(0, len(v), 28)]
        assert [x[0] for x in t[:5]] == [839000, 764000, 683000, 572000, 546000] and t[4][6] == 2002000
        for x in t[:4]:
            assert x[6] == 0; x[6] = 2002000
        for x in t:
            if x[0] in LOAD and x[0] < a.gpu: x[1], x[2] = LOAD[x[0]]
        return b''.join(u32(*x) for x in t)
    add = {'gpu_max_clock_force': u32(a.gpu)}
    pairs = [x for c, v in VOLT.items() if c <= a.gpu for x in (c, v)]
    if pairs: add['gpu_extra_volt'] = u32(*pairs)
    f = edit(f, '/mali@13900000', {'gpu_dvfs_table': table}, add)
if a.little: f = edit(f, '/cpufreq/domain@0', {}, {'max-freq-force': u32(a.little)})
if a.camera:
    f = edit(f, '/reserved-memory/camera', {'reg': was(u32(8, 0x80000000, 0x15e00000), u32(8, 0x80000000, 0x16000000))}, {'ion,recyclable': b''})
assert len(f) <= slot, (len(f), slot)
D = D[:off] + bytes(f) + bytes(slot - len(f))
sha = hashlib.sha1()
for part in (K, Rd, Se, D): sha.update(part); sha.update(struct.pack('<I', len(part)))
hd = bytearray(src[:ps]); hd[8:12] = struct.pack('<I', len(K)); hd[576:608] = sha.digest() + bytes(12)
pad = lambda b: b + bytes(up(len(b)) - len(b))
out = bytes(hd) + pad(K) + pad(Rd) + pad(Se) + pad(D) + tail
assert len(out) <= 41943040, 'too big for BOOT'
open(a.dst, 'wb').write(out); print('ok', a.dst, len(out), 'kernel', len(K))
