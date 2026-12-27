#!/usr/bin/env python3
"""Draws lock.png from the same shapes as lock.py. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import pebble as p
import lock as l
from draw import DARK, MINT, WHITE, canvas, caption, draw, part, save, svg, turn

O, SAND, SILVER = (0, 0, 0), (.50, .52, .53), (.72, .74, .76)
def shift(mesh, x=0, y=0, z=0): return mesh[0] + [x, y, z], mesh[1]
GLASS = part((lambda x, y, z: m.round_both(m.hyp(x, y) - 23.1, m.between(z, -.55, 1.1), .3), (-25, -25, -.6), (25, 25, 1.2), .3))
def chain(x, y, z):
    a = np.abs(x); up = l.EYE_Y + .1 + np.maximum(a - 19, 0) ** 1.25 * .95; return np.hypot(y - up, z - l.EYE_Z) * .62 - .62 - .22 * np.cos(x * 2.4)
CHAIN = part((lambda x, y, z: m.both(chain(x, y, z), np.abs(x) - 38), (-39, 29, l.EYE_Z - 2.5), (39, 80, l.EYE_Z + 2.5), .4))
def magnets(z0): return part((lambda x, y, z: m.both(p.pair(x, y, p.UP_AT) - 3, m.between(z, z0, z0 + 3)), (-22, 22, z0), (22, 29, z0 + 3), .2))
def face(to):
    a, r, u = (to(np.array(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - a, a - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {a[0]:.1f} {a[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.5, 6.5)) + '</g>')
parts = {}
for n in l.SHAPES:
    l.use(n); m.PARTS.update(l.PARTS(n)); parts[n] = [part(f'{n}_{w}') for w in ('front', 'back', 'cap')] + [part((p.keys, (-37, -27, 5), (-16, 27, 10.5), .2))]
hook = part('lock_hook')
img = canvas(((300, 330, 380), (800, 330, 380), (1390, 330, 460), (300, 900, 300), (900, 900, 300), (1500, 900, 300)))
for n, cx, name, size in (('lock', 300, 'With the loudspeaker', '58 x 78 mm, before 64 x 78'), ('quiet', 800, 'Without it', '58 x 70 mm, for a voice in your earphones')):
    front, back, cap, keys = parts[n]; to = draw(img, [(front, O, SAND, .15), (back, O, SAND, .15), (cap, O, SAND, .15), (keys, O, SAND, .15), (CHAIN, O, SILVER, .6), (GLASS, O, DARK, .5)], turn(-16, 5), (cx, 370), 5.3); face(to); caption(cx, 640, name, size)
front, back, cap, _ = parts['lock']
draw(img, [(front, O, SAND, .15), (back, O, SAND, .15), (magnets(p.FACE_Z - p.UP_H - 3), O, SILVER, .6), (shift(cap, y=20, z=8), O, SAND, .15), (shift(hook, y=20, z=8), O, MINT, .2), (shift(CHAIN, y=20, z=8), O, SILVER, .6)], turn(28, 24, False), (1390, 385), 4.5)
caption(1390, 640, 'The chain holds the hook, the hook holds the pendant', 'the cap only covers it and carries two magnets')
# ---------- a cut through the middle: put on, let down, locked ----------
l.use('lock'); C = 13.0; Sx = 2; y0, y1, z0, z1 = 20.0, 41.0, -2.0, 31.0
def cut_at(cx, cy, dy, dz):
    w, h = int((z1 - z0) * C * Sx), int((y1 - y0) * C * Sx); z = z0 + (np.arange(w) + .5) / C / Sx; y = y1 - (np.arange(h) + .5) / C / Sx; z, y = np.meshgrid(z, y); x = np.full_like(z, .3)
    x0, t = int((cx + 2.5 * C) * Sx - w / 2), int(cy * Sx - h / 2); view = img[t:t + h, x0:x0 + w]
    for f, colour in ((lambda: np.minimum(l.front(x, y, z), l.back(x, y, z)), SAND), (lambda: l.cap(x, y - dy, z - dz), (.36, .38, .39)), (lambda: l.hook(x, y - dy, z - dz), MINT), (lambda: np.hypot(y - dy - l.EYE_Y - 1.2, z - dz - l.EYE_Z) - 1.0, SILVER)):
        a = np.clip(.5 - f() * C * Sx, 0, 1)[..., None]; view[:] = view * (1 - a) + np.array(colour) * a
for cx, dy, dz, a, b in ((300, -l.SLIDE, 4.5, '1  Hold the pendant a little high', 'the hook goes into it'), (900, -l.SLIDE, .1, '2  The magnets pull it in', 'nothing holds yet'), (1500, 0, 0, '3  Let it down: click', 'the hook is behind the lip, its weight keeps it there')):
    cut_at(cx, 890, dy, dz); caption(cx, 1090, a, b)
save(img, 'lock.png')
