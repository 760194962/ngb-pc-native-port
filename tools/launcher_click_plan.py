"""The clicks tools/launcher_clicks.ps1 makes: for each state the launcher was drawn in (its --hits file), each click area
whose middle is not covered by a later one (the topmost takes the click), except those that leave the launcher (a file
dialog, the game, the browser, the network, an install): docs/33 stage 4.

Usage: python -I tools/launcher_click_plan.py <hits folder> <launcher/src/main.cpp>
Prints "state<TAB>id<TAB>x<TAB>y" lines; a hits file is named <state>.txt.
"""
import os
import re
import sys

hits_dir, main_cpp = sys.argv[1], sys.argv[2]
src = re.sub(r'//[^\n]*', '', open(main_cpp, encoding='utf-8').read())

# the kHit... and kAsk... values, from their enums (explicit values and the ones counted on from them)
val = {}
for body in re.findall(r'enum\s*\{([^}]*)\}', src):
    n = -1
    for item in body.split(','):
        item = item.strip()
        if not item:
            continue
        m = re.match(r'^(k\w+)\s*(?:=\s*(.+))?$', item, re.S)
        if not m:
            continue
        if m.group(2):
            expr = m.group(2).strip()
            try:
                n = int(eval(re.sub(r'\bk\w+', lambda x: str(val[x.group()]), expr)))
            except Exception:
                continue
        else:
            n += 1
        val[m.group(1)] = n


def v(name):
    return val[name]


# leave the launcher or wait on the user: never clicked
SKIP = {v(k) for k in ('kHitStart', 'kHitPickIso', 'kHitPickDest', 'kHitPickGame', 'kHitPickDlc', 'kHitPickXrevive',
                       'kHitPickEeprom', 'kHitPickHdd', 'kHitInstall', 'kHitInstallDlc', 'kHitExportDlc', 'kHitOpenSaves',
                       'kHitOpenBackups', 'kHitInsignia', 'kHitRegister', 'kHitDashboard', 'kHitImportXemu', 'kHitNetCheck',
                       'kHitDnsFind') if k in val}
SKIP |= {v('kHitWebsite') + i for i in range(5)}
# confirmations whose yes (or "don't save") starts something outside: an install, the game, the game program's own tasks
ASK_YES_SKIP = {v(k) for k in ('kAskOverwrite', 'kAskNonEmpty', 'kAskUnsavedStart', 'kAskUninstall', 'kAskNewConsole',
                               'kAskRebuildConsole')}
ASK_ALT_SKIP = {v('kAskUnsavedStart')}

def read(state):
    rows = []
    for line in open(os.path.join(hits_dir, state + '.txt')):
        p = line.split()
        if len(p) == 5:
            rows.append((int(p[0]), *map(float, p[1:])))
    return rows


for f in sorted(os.listdir(hits_dir)):
    if not f.endswith('.txt'):
        continue
    state = f[:-4]
    rows = read(state)
    # A state opened over a page (a confirmation, a panel, a list, the pad tab) clicks only what it adds: the page's own
    # areas are clicked in the page's state
    m = re.match(r'^list-.*-(p\d)$', state)
    base = m.group(1) if m else 'p0' if state.startswith(('ask-', 'help-')) else 'p4' if state == 'p4-tab1' else None
    if base and os.path.exists(os.path.join(hits_dir, base + '.txt')):
        own = set(read(base))
        added = [h for h in rows if h not in own]
    else:
        added = rows
    ask = int(re.search(r'ask-(\d+)', state).group(1)) if 'ask-' in state else 0
    seen = set()
    for hid, l, t, r, b in added:
        if hid in SKIP or hid == 0x7fff or (hid, l, t) in seen:
            continue
        if ask and hid == v('kHitAskYes') and ask in ASK_YES_SKIP:
            continue
        if ask and hid == v('kHitAskAlt') and ask in ASK_ALT_SKIP:
            continue
        x, y = (l + r) / 2, (t + b) / 2
        top = next((h for h in reversed(rows) if h[1] <= x < h[3] and h[2] <= y < h[4]), None)
        if top is None or top[0] != hid:
            continue  # covered: a click there is another's
        seen.add((hid, l, t))
        print('%s\t%d\t%.1f\t%.1f' % (state, hid, x, y))
