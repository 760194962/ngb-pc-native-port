"""Game addresses written into the loader's shared code (docs/33 stage 1).

A game's addresses belong in its tables (generated: auxtab/, ngb/; written: the H() / HN() / NATIVE() entries), its
BuildProfile (build_profile.h) or its own feature files, which only run for it (game_features.cpp). Written into code
every program runs, they read or patch whatever lies there in another game: the 2.3.1.1 load meter (Black's range for
2004) and the "game code" range of two diagnostics (BLACK's for Ninja Gaiden Black) were that.

This lists every number in the range of an Xbox game's image (0x10000-0xE80000) written as an address (eight digits as
0x002D12E4, cast to a pointer, or compared with; not a round size or mask) in the code of loader/src, leaving out comments, table entries and the files that are one game's own (GAME_FILES,
until docs/33 stage 2 moves them into games/). Exit status 1 when any is found that is not in ALLOWED.

Usage: python -I tools/check_addresses.py [--all]   (--all also lists the game files' addresses, by file)
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'loader', 'src')

# One game's own code: runs only for it (game_features.cpp Patches, or a game check where it is called)
GAME_FILES = {
    # BLACK (Patches::black)
    'timing.cpp', 'fov.cpp', 'input/mouselook.cpp', 'input/autoaim.cpp', 'input/bindings.cpp', 'input/movies.cpp',
    'fe/calls.cpp', 'fe/vars.cpp', 'fe/pages.cpp', 'fe/apt.cpp', 'fe/bind_list.cpp', 'fe/pause_ui.cpp', 'fe/pc_settings.cpp',
    # Ninja Gaiden Black
    'ngb_exitmenu.cpp', 'ngb_livedash.cpp', 'ngb_aspect.cpp', 'ngb_cpu_textures.cpp', 'ngb_sound_boot.cpp', 'ngb/d3d_ngb.cpp',
    # Ninja Gaiden 2004
    'ng04_exitmenu.cpp',
}
# Tables and profiles: addresses are what they hold
TABLE_FILES = {'build_profile.h', 'game_load.cpp'}
TABLE_DIRS = ('auxtab/',)
# Shared code that keeps a game's address on purpose, with the reason (file, number)
ALLOWED = {
    ('d3d/draw.cpp', '0xc0c0c0'): 'a colour (the --debug-draws text: light or dark blend)',
    ('kernel/k_misc.cpp', '0x00400100'): 'an EEPROM value (video flags), not an address',
    ('net/online.cpp', '0x00400100'): 'the same EEPROM value',
    ('input/xinput.cpp', '0x002d12e4'): "BLACK's hint test (show_hint), refused for any other program",
    ('input/xinput.cpp', '0x0012b3c0'): 'the same',
}

NUM = re.compile(r'\b0x([0-9A-Fa-f]{6,8})\b')
TABLE_LINE = re.compile(r'^\s*(H|HN|NATIVE|HLE|E)\(|^\s*inline constexpr DataLayout k\w+ = \{')  # table entries; a build's device layout (xd3d.h)


def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group().count('\n'), text, flags=re.S)
    return [re.sub(r'//.*', '', l) for l in text.split('\n')]


found, by_game_file = [], {}
for dirpath, _, files in os.walk(ROOT):
    for f in files:
        if not f.endswith(('.cpp', '.h', '.c')):
            continue
        rel = os.path.relpath(os.path.join(dirpath, f), ROOT).replace('\\', '/')
        if rel in TABLE_FILES or rel.startswith(TABLE_DIRS):
            continue
        lines = strip_comments(open(os.path.join(dirpath, f), encoding='utf-8', errors='replace').read())
        for n, line in enumerate(lines, 1):
            if TABLE_LINE.match(line):
                continue
            for m in NUM.finditer(line):
                v = int(m.group(1), 16)
                if not (0x10000 <= v < 0xE80000) or not (v & 0xFFFF):
                    continue  # outside an image, or a round size / mask
                # written as an address: eight digits (0x002D12E4), cast to a pointer, or compared with
                before = line[:m.start()]
                if not (len(m.group(1)) == 8 or re.search(r'\(uintptr_t\)\s*$', before) or re.search(r'[<>]=?\s*$', before)):
                    continue  # a constant (DSP coefficients, register numbers)
                if rel in GAME_FILES:
                    by_game_file[rel] = by_game_file.get(rel, 0) + 1
                elif (rel, m.group(0).lower()) not in ALLOWED:
                    found.append('%s:%d: %s' % (rel, n, line.strip()[:110]))

if '--all' in sys.argv:
    print('in one game\'s own files (docs/33 stage 2 moves them into games/):')
    for f, c in sorted(by_game_file.items(), key=lambda x: -x[1]):
        print('  %4d  %s' % (c, f))
print('game addresses in shared code: %d' % len(found))
for l in found:
    print('  ' + l)
sys.exit(1 if found else 0)
