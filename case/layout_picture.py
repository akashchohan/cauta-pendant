#!/usr/bin/env python3
"""Draws ideas/layouts.png: where battery and loudspeaker can go, all at the same scale. Outsides are simple shapes around the real sizes of the parts; only the first one is a finished case (thin.py)."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import draw as page
from draw import DARK, canvas, caption, draw, part, save, svg, turn
from make import both, cut, join, hyp, between, rect, round_both

O, SHELL, SILVER = (0, 0, 0), (.50, .52, .53), (.72, .74, .76)
BOARD, CELL, VOICE = (.10, .34, .24), (.25, .45, .70), (.84, .45, .20)
H = .5
GLASS = part((lambda x, y, z: round_both(hyp(x, y) - 23.1, between(z, -.55, 1.1), .3), (-25, -25, -1), (25, 25, 1.6), .4))
board = part((lambda x, y, z: join(both(hyp(x, y) - 23, between(z, 1.2, 6.9)), both(np.abs(np.abs(x) - 6.7) - 4, np.abs(y - 18) - 2.3, between(z, 6, 11.7)), both(rect(x, y + 18.75, 10.4, 1.4, .2), between(z, 6, 12.4))), (-25, -25, 0), (25, 25, 14), H))
bare = part((lambda x, y, z: join(both(hyp(x, y) - 23, between(z, 1.2, 6.9)), both(np.abs(np.abs(x) - 6.7) - 4, np.abs(y - 18) - 2.3, between(z, 6, 11.7))), (-25, -25, 0), (25, 25, 14), H))
box = lambda x0, x1, y0, y1, z0, z1: part((lambda x, y, z: both(rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, 1.5), between(z, z0, z1)), (x0 - 1, y0 - 1, z0 - 1), (x1 + 1, y1 + 1, z1 + 1), H))
# half as wide, up to, down to, thick, chain's height and depth, battery, loudspeaker
KINDS = (
    ('1  The slimmest', '54 x 61 x 19.5 mm, no speaker', 27.0, 33.8, -27.2, 19.5, 28.0, 10.4, (-21, 21, -15.2, 15.2, 11.6, 16.8), None, board, (26.6, 26.6)),
    ('2  With the speaker to the front', 'below the screen: 54 x 82 x 19.5 mm', 27.0, 33.8, -48.5, 19.5, 28.0, 10.4, (-21, 21, -15.2, 15.2, 11.6, 16.8), (-15.2, 15.2, -46.0, -25.6, 1.0, 8.0), board, (26.6, 16)),
    ('3  Your idea', 'battery above, speaker below: 54 x 107 x 16 mm', 27.0, 58.5, -48.5, 16.2, 48.0, 10.2, (-21, 21, 25.4, 55.9, 1.0, 6.2), (-15.2, 15.2, -46.0, -25.6, 1.0, 8.0), bare, (10, 16)),
)
page.H = 1240
img = canvas(((330, 330, 380), (900, 330, 380), (1470, 330, 380), (330, 900, 380), (900, 900, 380), (1470, 900, 380)))
def face(to):
    a, r, u = (to(np.array(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - a, a - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {a[0]:.1f} {a[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.5, 6.5)) + '</g>')
for (name, say, a, top, low, thick, at, deep, cell, voice, inner, round_), cx in zip(KINDS, (330, 900, 1470)):
    def line(x, y, a=a, top=top, low=low, r=round_):     # its corners above and below may be round in another way
        v = y - (top + low) / 2; c = np.where(v > 0, *r); return hyp(np.maximum(np.abs(x) - a + c, 0), np.maximum(np.abs(v) - (top - low) / 2 + c, 0)) + np.minimum(np.maximum(np.abs(x) - a + c, np.abs(v) - (top - low) / 2 + c), 0) - c
    end = thick - .8
    def whole(x, y, z, line=line, end=end, at=at, deep=deep, voice=voice):
        d = round_both(line(x, y), between(z, -.8, end), 4.0); d = cut(d, both(hyp(x, y) - 23.2, z - 1.4), both(hyp(y - at, z - deep) - 2.3))
        return cut(d, both(np.abs((x + 1.7) % 3.4 - 1.7) - .75, np.abs(x) - 11.5, np.abs(y + 35.8) - 6, z - 2)) if voice else d
    def open_(x, y, z, whole=whole, line=line, end=end): return cut(whole(x, y, z), both(line(x, y) + 1.7, 1.0 - z), end - 1.4 - z)
    lo, hi = (-a - 1, low - 1, -1.5), (a + 1, top + 1, end + 1)
    ch = part((lambda x, y, z, at=at, deep=deep: both(np.hypot(y - at - np.maximum(np.abs(x) - 24, 0) ** 1.25 * .95, z - deep) * .62 - .62 - .22 * np.cos(x * 2.4), np.abs(x) - 34), (-35, at - 3, deep - 2.5), (35, at + 24, deep + 2.5), .45))
    shell, inside = part((whole, lo, hi, H)), part((open_, lo, hi, H)); mid = -(top + low) / 2; S = 4.0
    to = draw(img, [(shell, O, SHELL, .12), (GLASS, O, DARK, .5), (ch, O, SILVER, .6)], turn(0, 0), (cx - 70, 330 - mid * S * 1.0), S); face(to)
    draw(img, [(shell, O, SHELL, .12), (GLASS, O, DARK, .5)], turn(85, 0), (cx + 130, 330 - mid * S), S)
    parts = [(inside, O, SHELL, .1), (inner, O, BOARD, .1), (box(*cell), O, CELL, .2)] + ([(box(*voice), O, VOICE, .1)] if voice else [])
    draw(img, parts, turn(-20, 18, False), (cx, 900 - mid * S * .95), S); caption(cx, 610, name, say)
caption(900, 1170, 'Opened from behind', 'green: the board, blue: the battery, orange: the speaker')
save(img, 'ideas/layouts.png')
