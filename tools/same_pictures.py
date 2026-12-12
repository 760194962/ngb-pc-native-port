"""Two folders of PNG pictures the same pixel for pixel (tools/ngb_checks.ps1: the launcher's pages before and after a
change that must not show; docs/33).

Usage: python -I tools/same_pictures.py <before folder> <after folder>   (exit status 1: a picture differs or is missing)
"""
import os
import sys

from PIL import Image, ImageChops

before, after = sys.argv[1], sys.argv[2]
names = sorted(n for n in os.listdir(before) if n.lower().endswith('.png'))
bad = []
for n in names:
    b = os.path.join(after, n)
    if not os.path.exists(b):
        bad.append(n + ' (missing)')
        continue
    x, y = Image.open(os.path.join(before, n)).convert('RGBA'), Image.open(b).convert('RGBA')
    if x.size != y.size:
        bad.append('%s (size %dx%d, was %dx%d)' % (n, y.size[0], y.size[1], x.size[0], x.size[1]))
        continue
    box = ImageChops.difference(x, y).getbbox(alpha_only=False)  # every channel, not only the alpha (Pillow's default for RGBA)
    if box:
        bad.append('%s (differs in %s)' % (n, box))
print('%d pictures compared; different: %s' % (len(names), ', '.join(bad) or 'none'))
sys.exit(1 if bad or not names else 0)
