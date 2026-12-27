#!/usr/bin/env python3
"""Draws ideas/below.png: the loudspeaker behind the board and the battery below the screen, with three batteries, at one scale. Real sizes of all parts,
the outside is wrapped tightly around them. Only the first one is a finished case (thin.py)."""
import sys
from pathlib import Path
sys.dont_write_bytecode = True
import numpy as np
import make as m
import draw as page
import pebble as p
import thin
from draw import DARK, canvas, caption, draw, part, save, svg, turn
from make import both, cut, join, hyp, between, rect, round_both

O, SHELL, SILVER = (0, 0, 0), (.50, .52, .53), (.72, .74, .76)
BOARD, CELL, VOICE = (.10, .34, .24), (.25, .45, .70), (.84, .45, .20)
H, R, STEP = .45, 6.0, .4
LETTERS = Path(__file__).parent.parent / 'build'
def words(x, y, mid, text, wide, n, at=0.0): return p.written(-(x - at), y, mid, text, wide, apart=10, kept=LETTERS / f'letters_front_{n}.npz')      # seen from the front

def wrapped(points):                       # distance to the hull of these points, R further out; drawn once on a grid
    P = sorted(set((round(float(x), 3), round(float(y), 3)) for x, y in points)); turn_ = lambda o, a, b: (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    def half(q):
        h = []
        for c in q:
            while len(h) > 1 and turn_(h[-2], h[-1], c) <= 0: h.pop()
            h.append(c)
        return h[:-1]
    A = np.array(half(P) + half(P[::-1])); B = np.roll(A, -1, 0); gx, gy = np.arange(-40, 40, STEP), np.arange(-66, 44, STEP); X, Y = np.meshgrid(gx, gy)
    far, side = np.full(X.shape, 1e9), np.full(X.shape, -1e9)
    for a, b in zip(A, B):
        e = b - a; l = np.hypot(*e); t = np.clip(((X - a[0]) * e[0] + (Y - a[1]) * e[1]) / l ** 2, 0, 1)
        far = np.minimum(far, np.hypot(X - a[0] - t * e[0], Y - a[1] - t * e[1])); side = np.maximum(side, ((X - a[0]) * e[1] - (Y - a[1]) * e[0]) / l)
    D = np.where(side > 0, far, side) - R
    def f(x, y):
        u, v = np.clip((x + 40) / STEP, 0, len(gx) - 1.001), np.clip((y + 66) / STEP, 0, len(gy) - 1.001); i, j = u.astype(int), v.astype(int); a, b = u - i, v - j
        return (D[j, i] * (1 - a) + D[j, i + 1] * a) * (1 - b) + (D[j + 1, i] * (1 - a) + D[j + 1, i + 1] * a) * b
    inside = np.argwhere(D < 0); return f, (gx[inside[:, 1].min()], gx[inside[:, 1].max()], gy[inside[:, 0].min()], gy[inside[:, 0].max()])
a = np.linspace(0, 2 * np.pi, 181); t = lambda q: np.radians(q)
AROUND = [(20.84 * np.cos(q), 20.84 * np.sin(q)) for q in a] + [(8.5 * np.cos(q), 19.3 + 8.5 * np.sin(q)) for q in a] + [(23.2 * np.cos(t(g)) - c * np.sin(t(g)), 23.2 * np.sin(t(g)) + c * np.cos(t(g))) for g in m.BTN_ANGLE for c in (-1, 1)]
def corner(x, y, soft=10.0, wall=1.2): k = (soft - wall) / 2 ** .5; return [(s * (x - k) + (soft - R) * np.cos(q), y + k + (soft - R) * np.sin(q)) for s in (-1, 1) for q in a[::6]]      # round there, and still around the battery's corner

GLASS = part((lambda x, y, z: round_both(hyp(x, y) - 23.1, between(z, -.55, 1.1), .3), (-25, -25, -1), (25, 25, 1.6), .4))
board = part((lambda x, y, z: join(both(hyp(x, y) - 23, between(z, 1.2, 6.9)), both(np.abs(np.abs(x) - 6.7) - 4, np.abs(y - 18) - 2.3, between(z, 6, 11.7)), both(rect(x, y + 18.75, 10.4, 1.4, .2), between(z, 6, 12.4))), (-25, -25, 0), (25, 25, 14), H))
box = lambda x, y0, y1, z0, z1: part((lambda X, y, z: both(rect(X, y - (y0 + y1) / 2, x, (y1 - y0) / 2, 1.5), between(z, z0, z1)), (-x - 1, y0 - 1, z0 - 1), (x + 1, y1 + 1, z1 + 1), H))
speaker = (15.15, -5.9, 14.4, 8.5, 15.5)                                                          # on the flat chips, between the sockets
KINDS = (                                                                                       # name, below, battery (half as wide, lower and upper end, from, to), loudspeaker, thick
    ('Slimmest', 'no speaker, 503040', (21, -15.2, 15.2, 11.6, 16.8), None, 19.5),
    ('A   602530, 500 mAh', '', (15, -45.9, -20.6, 7.4, 13.4), speaker, 18.5),
    ('B   701555, 500 mAh', '', (27.5, -35.9, -20.6, 7.4, 14.4), speaker, 18.5),
    ('C   your battery, 1100 mAh', '', (22, -51.4, -20.6, 7.4, 16.8), speaker, 19.4),
)
page.H = 1150
img = canvas([(cx, cy, 330) for cy in (300, 820) for cx in (230, 670, 1120, 1570)])
def face(to):
    a, r, u = (to(np.array(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - a, a - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {a[0]:.1f} {a[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.5, 6.5)) + '</g>')
S = 4.0
for i, ((name, say, cell, voice, thick), cx) in enumerate(zip(KINDS, (230, 670, 1120, 1570))):
    pts = AROUND + (corner(cell[0], cell[1]) + corner(cell[0], -21 - 10, 6) if voice else [])
    line, (x0, x1, y0, y1) = wrapped(pts) if voice else (thin.s.outline, (-27.6, 26.8, -27.2, 33.8)); end = thick - .8; print(name, f'{x1 - x0:.1f} x {y1 - y0:.1f} x {thick}')
    def whole(x, y, z):
        d = round_both(line(x, y), between(z, -.8, end), 3.2); d = cut(d, both(hyp(x, y) - 23.2, z - 1.4), both(hyp(y - 28, z - 10.4) - 2.2))
        if voice:
            top, right = (-29.0, -14.5) if i == 2 else (y0 + 13.5, -3.5 if i == 1 else -10.5)
            d = cut(d, both(words(x, y, top, 'Cauta Labs', 27.0, 1, at=12 if i == 2 else 0), z + .25))
            for text, wide, up, n in (('Founder', 9.5, 6.9, 2), ('Akash Chohan', 18.0, 3.8, 3)): d = cut(d, both(words(x, y, y0 + up + .8, text, wide, n, at=right - (18 - wide) / 2), z + .35))
            d = cut(d, both(np.abs((y + 1.7 - 4) % 3.4 - 1.7) - .7, np.abs(y - 4) - 8.4, 17 - np.abs(x), end - 3.6 - z, z - end + 1.2))       # the loudspeaker's slots, at both sides near the back
        return d
    def open_(x, y, z): return cut(whole(x, y, z), both(line(x, y) + 1.4, 1.0 - z), end - 1.4 - z)
    lo, hi = (x0 - 1, y0 - 1, -1.5), (x1 + 1, y1 + 1, end + 1)
    ch = part((lambda x, y, z: both(np.hypot(y - 28 - np.maximum(np.abs(x) - 11, 0) ** 1.25 * .95, z - 10.4) * .62 - .62 - .22 * np.cos(x * 2.4), np.abs(x) - 25), (-26, 25, 7.5), (26, 56, 13), .45))
    shell, inside = part((whole, lo, hi, .3 if voice else H)), part((open_, lo, hi, H))
    to = draw(img, [(shell, O, SHELL, .12), (GLASS, O, DARK, .5), (ch, O, SILVER, .6)], turn(0, 0), (cx - 45, 270), S); face(to)
    draw(img, [(shell, O, SHELL, .12), (GLASS, O, DARK, .5)], turn(85, 0), (cx + 145, 270), S)
    parts = [(inside, O, SHELL, .1), (board, O, BOARD, .1), (box(*cell), O, CELL, .2)] + ([(box(*voice), O, VOICE, .1)] if voice else [])
    draw(img, parts, turn(-20, 18, False), (cx, 790), S); caption(cx, 545, name, f'{x1 - x0:.0f} x {y1 - y0:.0f} x {thick} mm' + (', no speaker' if not voice else ''))
caption(900, 1085, 'Opened from behind', 'green: the board, orange: the speaker behind it, blue: the battery')
save(img, 'ideas/below.png')
