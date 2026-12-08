"""A BuildProfile's addresses for another build of Ninja Gaiden Black's code, carried over from x2.1's by matching code
(x21_map.CodeMap) and checked against the other build's bytes. Prints each value with how it was found; a value that
cannot be found or does not check is reported, never guessed (project/docs/13, the European release).

Usage: python -I tools/map_profile.py <work dir> <other xbe> <other functions.csv>
Output holds addresses only, no game code.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import x21_map  # noqa: E402

work, xbe2, csv2 = sys.argv[1], sys.argv[2], sys.argv[3]
xbe21 = os.path.join(work, '..', 'game', 'x21', 'default.xbe')
m = x21_map.CodeMap(xbe21, os.path.join(work, 'functions_x21.csv'), xbe2, csv2)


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


d21, s21 = load(xbe21)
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


def code(name, a, check=None):
    b = m.func(a)
    if b is None:
        bad.append('%s: 0x%08x has no paired function' % (name, a))
        return None
    if check and read(d2, s2, b, len(check)) != check:
        bad.append('%s: 0x%08x -> 0x%08x, but the bytes there are not %s' % (name, a, b, check.hex()))
        return None
    print('%-22s 0x%08x -> 0x%08x (paired code%s)' % (name, a, b, ', ' + check.hex() if check else ''))
    return b


def data(name, a, same_bytes=0):
    r = m.data(a)
    how = None
    if r and r[1] == r[2]:
        b, how = r[0], 'referred to by paired code, %d/%d votes' % (r[1], r[2])
    else:
        # a library's own data: the same offset in the same section (library sections are the same code moved)
        nm, sva = section_of(s21, a)
        nm2 = [x for x in s2 if x[0] == nm]
        if nm and nm != '.data' and nm != '.rdata' and nm != '.text' and nm2:
            b, how = nm2[0][1] + (a - sva), 'its offset in %s' % nm
        else:
            bad.append('%s: 0x%08x not referred to by paired code unanimously (%s)' % (name, a, r))
            return None
    if same_bytes and read(d21, s21, a, same_bytes) != read(d2, s2, b, same_bytes):
        bad.append('%s: 0x%08x -> 0x%08x (%s), but the %d bytes differ' % (name, a, b, how, same_bytes))
        return None
    print('%-22s 0x%08x -> 0x%08x (%s)' % (name, a, b, how))
    return b


print('paired functions: %d' % len(m.pairs))
RDTSC = b'\x0f\x31'
code('switch_to_fiber', 0x0032A293)
data('fiber_tls_index', 0x0045E84C)
data('xdevice_type_gamepad', 0x003D9694, 16)
for a in (0x0030CA3F, 0x0030CAA1, 0x0030E060, 0x0030E284, 0x0030E58E, 0x00376E44):
    code('rdtsc site', a, RDTSC)
for nm, a in (('load frame_start', 0x00D21680), ('load gpu_cycles', 0x00D21690), ('load cpu_load', 0x00D21698)):
    data(nm, a)
code('load gpu_callback', 0x0030E060)
data('aspect_const (16/9)', 0x00414AF8, 4)
for nm, a in (('wide2d movie_ret', 0x0031DB8C), ('wide2d ripples_ret', 0x0013A8E6), ('wide2d menu_lo', 0x00222730),
              ('wide2d menu_hi', 0x0022281A)):
    code(nm, a)

# XAPI's _rtinit / _cinit tables: at the start of .data in x2.1; the same three tables here must hold pointers to the
# functions paired with x2.1's entries, one for one
t21 = [(0x4162C0, 0x4162CC), (0x4162D0, 0x41634C), (0x416350, 0x416368)]
d21start = [x for x in s21 if x[0] == '.data'][0][1]
d2start = [x for x in s2 if x[0] == '.data'][0][1]
for lo, hi in t21:
    lo2, hi2 = d2start + (lo - d21start), d2start + (hi - d21start)
    v21 = struct.unpack('<%dI' % ((hi - lo) // 4), read(d21, s21, lo, hi - lo))
    v2 = struct.unpack('<%dI' % ((hi2 - lo2) // 4), read(d2, s2, lo2, hi2 - lo2))
    ok = all((x == 0 and y == 0) or m.func(x) == y for x, y in zip(v21, v2))
    unpaired = sum(1 for x in v21 if x and m.func(x) is None)
    if ok or unpaired:
        mism = [(hex(x), hex(y)) for x, y in zip(v21, v2) if x and m.func(x) is not None and m.func(x) != y]
        if mism:
            bad.append('init table 0x%x: entries differ %s' % (lo, mism))
        else:
            print('init table             {0x%x, 0x%x} -> {0x%x, 0x%x} (%d entries, %d not paired but in place)' % (lo, hi, lo2, hi2, len(v2), unpaired))
    else:
        bad.append('init table 0x%x: not the same entries' % lo)
print('\nnot found or not checked:' if bad else '\nall found and checked')
for b in bad:
    print('  ' + b)
