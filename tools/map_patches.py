"""The game patches' addresses (loader/src/games/patch_sites.h) for another build of the same code: each known set
carried over by matching code (build_map.Mapper) and checked against the other build's bytes as the patch itself
checks them when it installs (the instructions it replaces, the calls' targets, the data its instructions name).
Prints the new sets in patch_sites.h's form; a value that cannot be found or does not check is reported, never guessed.

Usage: python -I tools/map_patches.py <work dir> <from: x21 | ng04disc> <other xbe> <other functions.csv> <suffix>
  x21       Ninja Gaiden Black's US code (kNgbExitMenuUs, kLiveBoxesNgbUs), from x2.1's program
  ng04disc  Ninja Gaiden (2004)'s US disc 1.02.04 (kNg04ExitMenuDisc, kLiveBoxesNg04Disc)
  suffix    the new sets' name ending (kNgbExitMenu<suffix>, ...)
Output holds addresses only, no game code.
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_map  # noqa: E402

work, source, xbe2, csv2, suffix = sys.argv[1:6]
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SITES = os.path.join(root, 'loader', 'src', 'games', 'patch_sites.h')
SOURCES = {
    'x21': dict(xbe=os.path.join(work, '..', 'game', 'x21', 'default.xbe'), csv=os.path.join(work, 'functions_x21.csv'),
                exit_menu=('NgbExitMenuSites', 'kNgbExitMenuUs'), live='kLiveBoxesNgbUs'),
    'ng04disc': dict(xbe=os.path.join(work, 'ng04', 'disc_default.xbe'), csv=os.path.join(work, 'functions_NG04DISC.csv'),
                     exit_menu=('Ng04ExitMenuSites', 'kNg04ExitMenuDisc'), live='kLiveBoxesNg04Disc'),
}
src = SOURCES[source]
mp = build_map.Mapper(src['xbe'], src['csv'], xbe2, csv2)


def parse_sets(path):
    """name -> list of (field, value or [values]) for the structs, in their fields' order; name -> [(from, to)] for the
    jump arrays"""
    s = open(path, encoding='utf-8').read()
    order = {}
    for m in re.finditer(r'struct (\w+) \{(.*?)\n\};', s, re.S):
        names = []
        for decl in re.findall(r'(?m)^\s*uint(?:8|32)_t ([^;]+);', m.group(2)):
            names += [re.sub(r'\[.*', '', n).strip() for n in decl.split(',')]
        order[m.group(1)] = names
    sets = {}
    for m in re.finditer(r'inline const (\w+) (\w+)(\[\w+\])? = \{(.*?)\};', s, re.S):  # to the first "};"
        body = re.sub(r'//[^\n]*', '', m.group(4))
        num = lambda x: int(x, 0)  # noqa: E731
        if m.group(1) == 'LiveBoxJump':
            sets[m.group(2)] = [(num(a), num(b)) for a, b in re.findall(r'\{(0x\w+), (0x\w+)\}', body)]
        elif order.get(m.group(1)):  # the address sets (not PatchSites, which points at them)
            values = [[num(x) for x in re.findall(r'0x\w+|\d+', v)] if v.startswith('{') else num(v)
                      for v in re.findall(r'\{[^}]*\}|0x\w+|\b\d+\b', body)]
            assert len(values) == len(order[m.group(1)]), (m.group(2), len(values), len(order[m.group(1)]))
            sets[m.group(2)] = list(zip(order[m.group(1)], values))
    return sets


def u32(v):
    return struct.pack('<I', v)


def call_to(at, target):
    """the bytes of a call at `at` of `target`"""
    return b'\xE8' + struct.pack('<i', target - (at + 5))


def moved_entry(name, at):
    """a function's first whole instructions, 5 bytes or more, that a hook can move (none relative: no jump or call)"""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    n, text = 0, []
    for ins in md.disasm(mp.read2(at, 32), at):
        if any(g in ins.groups for g in (capstone.CS_GRP_JUMP, capstone.CS_GRP_CALL, capstone.CS_GRP_RET,
                                         capstone.CS_GRP_BRANCH_RELATIVE)):
            mp.bad.append('%s: 0x%08x, a %s in its first 5 bytes' % (name, at, ins.mnemonic))
            return None, None
        n += ins.size
        text.append('%s %s' % (ins.mnemonic, ins.op_str))
        if n >= 5:
            break
    print('%-22s 0x%08x: %s (%d bytes)' % (name, at, '; '.join(text), n))
    return mp.read2(at, n), '; '.join(text)


sets = parse_sets(SITES)

# ---- the EXIT GAME row ----
kind, name = src['exit_menu']
entry_text = ''
known = dict(sets[name])
new = {}
if kind == 'NgbExitMenuSites':
    for f in ('spacing',):
        new[f] = mp.data(f, known[f], 18)  # 0 .. 8 rows
    for f in ('menu', 'pads', 'text_on', 'column', 'style1', 'style2', 'language'):
        new[f] = mp.data(f, known[f])
    for f in ('enter', 'leave', 'select', 'sound', 'box'):
        new[f] = mp.code(f, known[f])
    new['layout_row'] = mp.code('layout_row', known['layout_row'], bytes.fromhex('8B5424085355'))
    if new['spacing']:
        new['spacing_load'] = mp.code('spacing_load', known['spacing_load'], bytes.fromhex('668B3C75') + u32(new['spacing']))
    # the text lookup and the menu's frame were changed for the five languages: the functions the paired calls call
    for call, fn, check in (('row_text_call', 'text', bytes.fromhex('538A5C240857')), ('draw_call', 'draw', None)):
        new[call] = mp.code(call, known[call], b'\xE8')
        new[fn] = mp.code(fn, known[fn], check, alt=lambda c=new[call]: mp.call_target(c))

    def call_of(name, a, fn):
        """a call of fn (already carried over): the paired one, else the one in its place among fn's calls"""
        alt = lambda: mp.caller(a, known[fn], new[fn])  # noqa: E731
        b = mp.m.func(a) or (alt() or (None,))[0]
        return mp.code(name, a, call_to(b, new[fn]) if b and new[fn] else None, alt=alt)
    new['leave_call'] = call_of('leave_call', known['leave_call'], 'leave')
    new['select_call'] = call_of('select_call', known['select_call'], 'select')
    new['enter_calls'] = [call_of('enter_calls[%d]' % i, a, 'enter') for i, a in enumerate(known['enter_calls'])]
    # the menu's input holds its select call; its first instructions (the build's own) are what the hook moves, and they
    # read the object's state [ebx+0xB4] as x2.1's do
    new['input'] = mp.code('input', known['input'], alt=lambda: mp.function_containing(new['select_call']))
    entry, how = moved_entry('input_entry', new['input']) if new['input'] else (None, None)
    if entry and '[ebx + 0xb4]' not in how:
        mp.bad.append('input_entry: %s does not read [ebx + 0xb4]' % how)
        entry = None
    new['input_entry'], new['input_entry_len'], entry_text = (list(entry), len(entry), how) if entry else (None, None, '')
else:
    for f in ('ids', 'p2', 'count', 'pad', 'port', 'text_on'):
        new[f] = mp.data(f, known[f])
    # the texture table: paired code names only its second dword (the palettes, in the sprite routine)
    pal = mp.data('tex_table + 4', known['tex_table'] + 4)
    new['tex_table'] = pal - 4 if pal else None
    for f in ('menu_draw', 'box', 'sound', 'sprite'):
        new[f] = mp.code(f, known[f])
    # the text lookup was changed for the languages: what the paired calls of it call
    new['text'] = mp.code('text', known['text'], bytes.fromhex('538A5C240857'),
                          alt=lambda: mp.called_function(known['text']))
    new['pad_test'] = mp.code('pad_test', known['pad_test'], bytes.fromhex('33C081F900200000'))
    if new['count']:
        new['append'] = mp.code('append', known['append'], b'\x88\x0D' + u32(new['count']))
    if new['ids']:
        new['ids_write'] = mp.code('ids_write', known['ids_write'], b'\x88\x81' + u32(new['ids']))
        new['select'] = mp.code('select', known['select'], b'\x0F\xB6\x91' + u32(new['ids']))
        new['ids_read2'] = mp.code('ids_read2', known['ids_read2'], b'\x0F\xB6\x88' + u32(new['ids']))
    b = mp.m.func(known['select_skip'])
    new['select_skip'] = mp.code('select_skip', known['select_skip'],
                                 call_to(b, new['menu_draw']) if b and new['menu_draw'] else None)
    # the texture table's size: the bound the game checks a texture number against before each look-up,
    # cmp e?x, imm32 then (within a few instructions) lea r, [r*8 + table]; every such bound the same
    def bounds(d, secs, table):
        nm, va, vs, raw, rs = [x for x in secs if x[0] == '.text'][0]
        found = set()
        for m in re.finditer(re.escape(struct.pack('<I', table)), d[raw:raw + rs]):
            at = m.start()
            w = d[raw + at - 24:raw + at]
            c = [w.rfind(op) for op in (b'\x3D', b'\x81\xF9', b'\x81\xFA', b'\x81\xFB', b'\x81\xFE', b'\x81\xFF')]
            for op, i in zip((b'\x3D', b'\x81\xF9', b'\x81\xFA', b'\x81\xFB', b'\x81\xFE', b'\x81\xFF'), c):
                if i >= 0 and i + len(op) + 4 <= len(w):
                    found.add(struct.unpack_from('<I', w, i + len(op))[0])
                    break
        return found
    b1 = bounds(mp.d1, mp.s1, known['tex_table'])
    b2 = bounds(mp.d2, mp.s2, new['tex_table']) if new['tex_table'] else set()
    if b1 == {known['tex_count']} and len(b2) == 1:
        new['tex_count'] = b2.pop()
        print('%-22s 0x%x -> 0x%x (the bound checked before the table\'s look-ups, the same as the known build\'s)' % (
            'tex_count', known['tex_count'], new['tex_count']))
    else:
        new['tex_count'] = None
        mp.bad.append('tex_count: 0x%x, bounds found %s / %s' % (known['tex_count'], b1, b2))

# ---- the Live boxes ----
jumps = []
for i, (a, b) in enumerate(sets[src['live']]):
    jumps.append((mp.code('live %d from' % i, a, bytes.fromhex('6A406A05E8')), mp.code('live %d to' % i, b)))

ok = mp.report()


def value(v, nv, f):
    if f == 'input_entry_len':
        return str(nv) if nv else 'MISSING'
    if isinstance(v, list):
        width = 2 if f == 'input_entry' else 8
        return '{%s}' % ', '.join(('0x%0*X' % (width, x)) if x is not None else 'MISSING' for x in (nv or [None] * len(v)))
    return ('0x%08X' % nv) if nv else 'MISSING'


base = re.sub(r'(Us|Disc)$', '', name)
print('\n// carried over from %s by tools/map_patches.py' % name)
print('inline const %s %s%s = {' % (kind, base, suffix))
for f, v in sets[name]:
    note = ': ' + entry_text if f == 'input_entry' and kind == 'NgbExitMenuSites' and entry_text else ''
    print('    %s, // %s%s' % (value(v, new.get(f), f), f, note))
print('};')
print('inline const LiveBoxJump %s%s[kLiveBoxJumps] = {' % (re.sub(r'(Us|Disc)$', '', src['live']), suffix))
for i in range(0, len(jumps), 3):
    print('    ' + ' '.join('{%s, %s},' % tuple(('0x%08X' % x) if x else 'MISSING' for x in j) for j in jumps[i:i + 3]))
print('};')
sys.exit(0 if ok else 1)
