"""One build's addresses carried over to another build of the same game's code, each checked against the other build's
bytes: the helpers tools/map_profile.py (a BuildProfile's addresses) and tools/map_patches.py (the game patches'
addresses) share. A value that cannot be found or does not check is collected in Mapper.bad, never guessed.
Holds no game code; it reads the two programs given.
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import x21_map  # noqa: E402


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


class Mapper:
    """xbe1 / csv1: the known build and its function list; xbe2 / csv2: the other build"""

    def __init__(self, xbe1, csv1, xbe2, csv2):
        self.csv1, self.csv2 = csv1, csv2
        self.m = x21_map.CodeMap(xbe1, csv1, xbe2, csv2)
        self.d1, self.s1 = load(xbe1)
        self.d2, self.s2 = load(xbe2)
        self.bad = []

    def read1(self, va, n):
        return read(self.d1, self.s1, va, n)

    def read2(self, va, n):
        return read(self.d2, self.s2, va, n)

    def by_bytes(self, a):
        """a code address whose function is not paired: the bytes around it, every dword that looks like an address
        masked, found once in the other build's .text for three window sizes, at the same place each time; else None"""
        t1 = [x for x in self.s1 if x[0] == '.text'][0]
        t2 = [x for x in self.s2 if x[0] == '.text'][0]
        b1, b2 = self.d1[t1[3]:t1[3] + t1[4]], self.d2[t2[3]:t2[3] + t2[4]]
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

    # Where a function was changed in the other build (not paired), its calls still tell it: these give (address, how)
    # or None, for code()'s `alt`.
    def call_target(self, call2):
        """the function a call in the other build calls"""
        b = self.read2(call2, 5) if call2 else None
        if not b or b[0] != 0xE8:
            return None
        return call2 + 5 + struct.unpack('<i', b[1:])[0], 'the function the call at 0x%08x calls' % call2

    def _calls(self, d, secs, fn):
        nm, va, vs, raw, rs = [x for x in secs if x[0] == '.text'][0]
        return [va + m.start() for m in re.finditer(b'\xE8', d[raw:raw + rs])
                if va + m.start() + 5 + struct.unpack_from('<i', d, raw + m.start() + 1)[0] == fn]

    def caller(self, a, fn1, fn2):
        """call site a of fn1: of fn2's calls in the other build, the one in a's place (fn1 and fn2 called as often)"""
        c1, c2 = self._calls(self.d1, self.s1, fn1), self._calls(self.d2, self.s2, fn2) if fn2 else []
        if a not in c1 or len(c1) != len(c2):
            return None
        return c2[c1.index(a)], 'call %d of %d of 0x%08x' % (c1.index(a) + 1, len(c2), fn2)

    def called_function(self, fn1):
        """fn1's counterpart by its callers: what the other build's paired call sites call, if every one agrees"""
        targets = {}
        for c in self._calls(self.d1, self.s1, fn1):
            c2 = self.m.func(c)
            r = self.call_target(c2) if c2 else None
            if r:
                targets[r[0]] = targets.get(r[0], 0) + 1
        if len(targets) != 1:
            return None
        (t, n), = targets.items()
        return t, 'what its %d paired call sites call' % n

    def function_containing(self, inner2):
        """the function of the other build's function list that holds inner2"""
        for line in open(self.csv2, encoding='utf-8'):
            p = line.split(',')
            if p[0] != 'address' and inner2 and int(p[0], 16) <= inner2 < int(p[0], 16) + int(p[2]):
                return int(p[0], 16), 'the function holding 0x%08x' % inner2
        return None

    def code(self, name, a, check=None, alt=None):
        """a code address: in the paired function at the same offset, else by its masked bytes, else as alt() finds it
        (call_target / caller / function_containing); check: the bytes that must be there in the other build"""
        b = self.m.func(a)
        how = 'paired code'
        if b is None:
            b, how = self.by_bytes(a), 'the masked bytes around it, found once'
        if b is None and alt:
            r = alt()
            if r:
                b, how = r
        if b is None:
            self.bad.append('%s: 0x%08x has no paired function, nor bytes found once' % (name, a))
            return None
        if check and self.read2(b, len(check)) != check:
            self.bad.append('%s: 0x%08x -> 0x%08x (%s), but the bytes there are not %s' % (name, a, b, how, check.hex()))
            return None
        print('%-22s 0x%08x -> 0x%08x (%s%s)' % (name, a, b, how, ', ' + check.hex() if check else ''))
        return b

    def data(self, name, a, same_bytes=0):
        """a data address: what the paired code refers to (every reference agreeing), else a library section's own data
        at the same offset; same_bytes: that many bytes must be the same in both builds"""
        r = self.m.data(a)
        if r and r[1] == r[2]:
            b, how = r[0], 'referred to by paired code, %d/%d votes' % (r[1], r[2])
        else:
            nm, sva = section_of(self.s1, a)
            nm2 = [x for x in self.s2 if x[0] == nm]
            if nm and nm not in ('.data', '.rdata', '.text') and nm2:
                b, how = nm2[0][1] + (a - sva), 'its offset in %s' % nm
            else:
                self.bad.append('%s: 0x%08x not referred to by paired code unanimously (%s)' % (name, a, r))
                return None
        if same_bytes and self.read1(a, same_bytes) != self.read2(b, same_bytes):
            self.bad.append('%s: 0x%08x -> 0x%08x (%s), but the %d bytes differ' % (name, a, b, how, same_bytes))
            return None
        print('%-22s 0x%08x -> 0x%08x (%s)' % (name, a, b, how))
        return b

    def function_end(self, name, a, start1, start2):
        """an address at the end of a function: the paired function's start plus the same offset, if both are as long"""
        sz = {}
        for path, key in ((self.csv1, start1), (self.csv2, start2)):
            for line in open(path, encoding='utf-8'):
                p = line.split(',')
                if p[0].lower() == '%08x' % key:
                    sz[path] = int(p[2])
        if len(set(sz.values())) == 1 and a - start1 == list(sz.values())[0]:
            b = start2 + (a - start1)
            print('%-22s 0x%08x -> 0x%08x (the paired function\'s end: both %d bytes)' % (name, a, b, a - start1))
            return b
        self.bad.append('%s: 0x%08x, the function sizes %s' % (name, a, sz))
        return None

    def report(self):
        print('\nnot found or not checked:' if self.bad else '\nall found and checked')
        for b in self.bad:
            print('  ' + b)
        return not self.bad
