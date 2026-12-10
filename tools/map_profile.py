"""A BuildProfile's addresses for another build of the same game's code, carried over from a known build's by matching
code (x21_map.CodeMap) and checked against the other build's bytes. Prints each value with how it was found; a value
that cannot be found or does not check is reported, never guessed (project/docs/13: the European releases).

Usage: python -I tools/map_profile.py <work dir> <from: x21 | ng04disc | ng04tu> <other xbe> <other functions.csv>
  x21       Ninja Gaiden Black x2.1 (the US code's addresses: ngb_family in build_profile.h)
  ng04disc  Ninja Gaiden (2004)'s US disc 1.02.04 (kProfileNg04Disc)
  ng04tu    Ninja Gaiden (2004)'s US title update 1.06.04 (kProfileNg04Tu)
Output holds addresses only, no game code.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_map  # noqa: E402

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
    'ng04tu': dict(
        xbe=os.path.join(work, 'ng04', 'tu_default.xbe'), csv=os.path.join(work, 'functions_NG04TU.csv'),
        switch_to_fiber=0x0031AF77, fiber_tls_index=0x0043EF3C, xdevice_type_gamepad=0x003C0234,
        rdtsc=(0x002FE53F, 0x002FE5A1, 0x002FFAC0, 0x002FFCDA, 0x002FFFCE, 0x00361474),
        load=(0x00DFB2A0, 0x00DFB2B0, 0x00DFB2B8), load_callback=0x002FFAC0, aspect=0x003F5284,
        wide2d=(0x0030F0EC, 0x00137B26, 0x00212410, 0x002124FA),
        init=((0x3F6C00, 0x3F6C0C), (0x3F6C10, 0x3F6C5C), (0x3F6C60, 0x3F6C78))),
}
src = SOURCES[source]
mp = build_map.Mapper(src['xbe'], src['csv'], xbe2, csv2)
m, code, data, function_end = mp.m, mp.code, mp.data, mp.function_end
d1, s1, d2, s2, read, bad = mp.d1, mp.s1, mp.d2, mp.s2, build_map.read, mp.bad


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
mp.report()
