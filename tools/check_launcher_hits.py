"""Launcher controls that would do nothing when clicked.

The launcher (launcher/src/main.cpp) registers a click area with an id while it draws (button(), segmented(), drop_list(),
slider(), g_hits.push_back), and what a click does is decided far away, in wndproc's WM_LBUTTONUP, by comparing the id.
Nothing links the two: a control drawn and never handled compiles and runs, and does nothing (Dead or Alive's port
shipped a dead "How to register" button for three releases that way; its docs/06 item 17).

This lists every kHit id registered while drawing that no code compares against (==, !=, <, >, case, or a range's
"id - kHitX"). Docs/33 stage 4 gives each control its action instead; until then this is the check.

Usage: python -I tools/check_launcher_hits.py [launcher/src/main.cpp]   (exit status 1: some found)
"""
import os
import re
import sys

path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'launcher', 'src', 'main.cpp')
src = open(path, encoding='utf-8').read()
# comments out: an id named in a comment is neither registered nor handled
code = re.sub(r'//[^\n]*', '', src)

registered = {}
for m in re.finditer(r'\b(?:button|segmented|drop_list|slider|on_off|g_hits\.push_back)\(\s*\{?\s*(kHit\w+)', code):
    registered.setdefault(m.group(1), code.count('\n', 0, m.start()) + 1)

handled = set()
for m in re.finditer(r'(?:==|!=|>=|<=|[<>]|\bcase|-)\s*(kHit\w+)', code):
    handled.add(m.group(1))
for m in re.finditer(r'(kHit\w+)\s*(?:==|!=|>=|<=|[<>](?!>))', code):
    handled.add(m.group(1))

# Ids that take a click on purpose and need no handler of their own
EXEMPT = {
    'kHitListClose': 'the window under an open list: any click with a list open closes it (WM_LBUTTONUP g.list_open)',
}
bad = sorted((line, name) for name, line in registered.items() if name not in handled and name not in EXEMPT)
print('launcher: %d click ids registered while drawing; never handled: %s'
      % (len(registered), ', '.join('%s (line %d)' % (n, l) for l, n in bad) or 'none'))
sys.exit(1 if bad else 0)
