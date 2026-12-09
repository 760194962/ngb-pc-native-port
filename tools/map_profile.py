"""A BuildProfile's addresses for another build of the same game's code, carried over from a known build's by matching
code (x21_map.CodeMap) and checked against the other build's bytes. Prints each value with how it was found; a value
that cannot be found or does not check is reported, never guessed (project/docs/13: the European releases).

Usage: python -I tools/map_profile.py <work dir> <from: x21 | ng04disc> <other xbe> <other functions.csv>
  x21       Ninja Gaiden Black x2.1 (the US code's addresses: ngb_family in build_profile.h)
  ng04disc  Ninja Gaiden (2004)'s US disc 1.02.04 (kProfileNg04Disc)
Output holds addresses only, no game code.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import x21_map  # noqa: E402

work, source, xbe2, csv2 = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]

# Each known build's profile addresses (build_profile.h) and where its program and function list are
SOURCES = {
    'x21': dict(
        xbe=os.path.join(work, '..', 'game', 'x21', 'default.xbe'), csv=os.path.join(work, 'functions_x21.csv'),
        switch_to_fiber=0x0032A293, fiber_tls_index=0x0045E84C, xdevice_type_gamepad=0x003D9694,
        rdtsc=(0x0030CA3F, 0x0030CAA1, 0x0030E060, 0x0030E284, 0x0030E58E, 0x00376E44),
        load=(0x00D21680, 0x00D21690, 0x00D21698), load_callback=0x0030E060, aspect=0x00414AF8,
        wide2d=(0x0031DB8C, 0x0013A8E6, 0x00222730, 0x0022281A),
        init=((0x4162C0, 0x4162CC), (0x4162D0, 0x41634C), (0x416350, 0x416368))),
    'ng04disc': dict(
        xbe=os.path.join(work, 'ng04', 'disc_default.xbe'), csv=os.path.join(work, 'functions_NG04DISC.csv'),
        switch_to_fiber=0x0030700B, fiber_tls_index=0x00422A7C, xdevice_type_gamepad=0x003AC674,
        rdtsc=(0x002EA58F, 0x002EA5F1, 0x002EBB60, 0x002EBD7A, 0x002EC06E, 0x0034D554),
        load=(0x00DDD1A0, 0x00DDD1B0, 0x00DDD1B8), load_callback=0x002EBB60, aspect=0x003DE74C,
        wide2d=(0x002FB15C, 0x00129A26, 0x002007A0, 0x0020088A),
        init=((0x3E00E0, 0x3E00EC), (0x3E00F0, 0x3E013C), (0x3E0140, 0x3E0158))),
}
src = SOURCES[source]
xbe1 = src['xbe']
m = x21_map.CodeMap(xbe1, src['csv'], xbe2, csv2)


def load(path):
    d = open(path, 'rb').read()
    base = struct.unpack_from('<I', d, 0x104)[0]
    n, hdr = struct.unpack_from('<II', d, 0x11C)
    secs = []
    for i in range(n):
        o = hdr - base + i * 56
        flags, va, vs, raw, rs, name = struct.unpack_from('<IIIIII', d, o)
        nm = d[name - base:d.index(b'\0', name - base)].decode()
        secs.append((nm, va, vs, raw, rs))
    return d, secs


d1, s1 = load(xbe1)
d2, s2 = load(xbe2)


def read(d, secs, va, n):
    for nm, sva, vs, raw, rs in secs:
        if sva <= va < sva + rs:
            return d[raw + va - sva:raw + va - sva + n]
    return None


def section_of(secs, va):
    for nm, sva, vs, raw, rs in secs:
        if sva <= va < sva + vs:
            return nm, sva
    return None, None


bad = []


def by_bytes(a):
    """a code address whose function is not paired: the bytes around it, every dword that looks like an address masked,
    found once in the other build's .text for three window sizes, at the same place each time; else None"""
    import re
    t1 = [x for x in s1 if x[0] == '.text'][0]
    t2 = [x for x in s2 if x[0] == '.text'][0]
    b1, b2 = d1[t1[3]:t1[3] + t1[4]], d2[t2[3]:t2[3] + t2[4]]
    found = set()
    for before, after in ((0x40, 0x18), (0x30, 0x10), (0x20, 0x8)):
        w = b1[a - t1[1] - before:a - t1[1] + after]
        mask = [False] * len(w)
        for j in range(len(w) - 3):
            if 0x10000 <= struct.unpack_from('<I', w, j)[0] < 0xF00000:
                mask[j:j + 4] = [True] * 4
        rx = b''.join(b'.' if mask[k] else re.escape(bytes([w[k]])) for k in range(len(w)))
        hits = [t2[1] + h.start() + before for h in re.finditer(rx, b2, re.S)]
        if len(hits) != 1:
            return None
        found.add(hits[0])
    return found.pop() if len(found) == 1 else None


def code(name, a, check=None):
    b = m.func(a)
    how = 'paired code'
    if b is None:
        b, how = by_bytes(a), 'the masked bytes around it, found once'
    if b is None:
        bad.append('%s: 0x%08x has no paired function, nor bytes found once' % (name, a))
        return None
    if how != 'paired code':
        print('%-22s 0x%08x -> 0x%08x (%s)' % (name, a, b, how))
        return b
    if check and read(d2, s2, b, len(check)) != check:
        bad.append('%s: 0x%08x -> 0x%08x, but the bytes there are not %s' % (name, a, b, check.hex()))
        return None
    print('%-22s 0x%08x -> 0x%08x (paired code%s)' % (name, a, b, ', ' + check.hex() if check else ''))
    return b


def data(name, a, same_bytes=0):
    r = m.data(a)
    if r and r[1] == r[2]:
        b, how = r[0], 'referred to by paired code, %d/%d votes' % (r[1], r[2])
    else:
        # a library's own data: the same offset in the same section (library sections are the same code moved)
        nm, sva = section_of(s1, a)
        nm2 = [x for x in s2 if x[0] == nm]
        if nm and nm not in ('.data', '.rdata', '.text') and nm2:
            b, how = nm2[0][1] + (a - sva), 'its offset in %s' % nm
        else:
            bad.append('%s: 0x%08x not referred to by paired code unanimously (%s)' % (name, a, r))
            return None
    if same_bytes and read(d1, s1, a, same_bytes) != read(d2, s2, b, same_bytes):
        bad.append('%s: 0x%08x -> 0x%08x (%s), but the %d bytes differ' % (name, a, b, how, same_bytes))
        return None
    print('%-22s 0x%08x -> 0x%08x (%s)' % (name, a, b, how))
    return b


def function_end(name, a, start1, start2):
    """an address at the end of a function: the paired function's start plus the same offset, if both are as long"""
    sz = {}
    for path, key in ((src['csv'], start1), (csv2, start2)):
        for line in open(path, encoding='utf-8'):
            p = line.split(',')
            if p[0].lower() == '%08x' % key:
                sz[path] = int(p[2])
    if len(set(sz.values())) == 1 and a - start1 == list(sz.values())[0]:
        b = start2 + (a - start1)
        print('%-22s 0x%08x -> 0x%08x (the paired function\'s end: both %d bytes)' % (name, a, b, a - start1))
        return b
    bad.append('%s: 0x%08x, the function sizes %s' % (name, a, sz))
    return None


print('from %s; paired functions: %d' % (source, len(m.pairs)))
RDTSC = b'\x0f\x31'
code('switch_to_fiber', src['switch_to_fiber'])
data('fiber_tls_index', src['fiber_tls_index'])
data('xdevice_type_gamepad', src['xdevice_type_gamepad'], 16)
for a in src['rdtsc']:
    code('rdtsc site', a, RDTSC)
for nm, a in zip(('load frame_start', 'load gpu_cycles', 'load cpu_load'), src['load']):
    data(nm, a)
code('load gpu_callback', src['load_callback'])
data('aspect_const (16/9)', src['aspect'], 4)
w = src['wide2d']
code('wide2d movie_ret', w[0])
code('wide2d ripples_ret', w[1])
lo2 = code('wide2d menu_lo', w[2])
if m.func(w[3]) is not None:
    code('wide2d menu_hi', w[3])
elif lo2 is not None:
    function_end('wide2d menu_hi', w[3], w[2], lo2)

# XAPI's _rtinit / _cinit tables at the start of .data: the same three tables here must hold pointers to the functions
# paired with the known build's entries, one for one
d1start = [x for x in s1 if x[0] == '.data'][0][1]
d2start = [x for x in s2 if x[0] == '.data'][0][1]
for lo, hi in src['init']:
    lo2, hi2 = d2start + (lo - d1start), d2start + (hi - d1start)
    v1 = struct.unpack('<%dI' % ((hi - lo) // 4), read(d1, s1, lo, hi - lo))
    v2 = struct.unpack('<%dI' % ((hi2 - lo2) // 4), read(d2, s2, lo2, hi2 - lo2))
    mism = [(hex(x), hex(y)) for x, y in zip(v1, v2) if x and m.func(x) is not None and m.func(x) != y]
    zeros = [(hex(x), hex(y)) for x, y in zip(v1, v2) if (x == 0) != (y == 0)]
    unpaired = sum(1 for x in v1 if x and m.func(x) is None)
    if mism or zeros:
        bad.append('init table 0x%x: entries differ %s %s' % (lo, mism, zeros))
    else:
        print('init table             {0x%x, 0x%x} -> {0x%x, 0x%x} (%d entries, %d not paired but in place)' % (
            lo, hi, lo2, hi2, len(v2), unpaired))
print('\nnot found or not checked:' if bad else '\nall found and checked')
for b in bad:
    print('  ' + b)
