#!/usr/bin/env python3
"""Draws arm.png: the pendant on the upper arm, its two locks and the way of the straps. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import O, GLASS, face, grab, m, page
from draw import DARK, canvas, caption, draw, save, turn
import drop as d
import smooth as s
import arm as a
WHITE, RED, BLACK, SKIN = (.90, .90, .88), (.85, .25, .20), (.16, .17, .19), (.72, .55, .45)
front = grab(s.front, (-d.A - .5, s.FOOT - .5, -1), (d.A + .5, d.TOP + .5, s.SEAM + .2), .28)
back, key = grab(a.back, (-34.5, s.FOOT - .5, 8), (34.5, d.TOP + .5, 27), .28), grab(s.key, (-29, -35, 7.5), (29, -11, 13.5), .2)
bar, one = grab(a.bolt, (-23.5, 14, 10.5), (25, 24, 15.5), .15), grab(a.slider, (-8.5, -9, -.5), (8.5, 9, 4), .2)
R, C = 49.0, 67.5
def strap(x, y, z):
    X = np.abs(x); w = z - C; g = np.arctan2(X, -w); arc = np.where(g > .98, np.abs(m.hyp(x, w) - R - .4), 99.)
    p, q = np.array([28.6, 21.0]), np.array([(R + .4) * np.sin(.98), C - (R + .4) * np.cos(.98)]); e = q - p; t = np.clip(((X - p[0]) * e[0] + (z - p[1]) * e[1]) / (e @ e), 0, 1)
    band = np.minimum(arc, m.hyp(X - p[0] - t * e[0], z - p[1] - t * e[1])) - .9
    return np.maximum(band, np.minimum(np.abs(y - a.ROWS[0][0]), np.abs(y - a.ROWS[1][0])) - 5)
def limb(x, y, z): return m.both(m.hyp(x, z - C) - 47.6 + .0006 * (y + 10) ** 2, np.abs(y + 16) - 62)
straps, body = grab(strap, (-52, -45, 18), (52, 23, 120), .6), grab(limb, (-50, -80, 18), (50, 48, 117), 1.2)
page.H = 1330
img = canvas(((300, 330, 380), (850, 330, 380), (1420, 330, 330), (400, 980, 330), (1200, 980, 330)))
case = [(front, O, WHITE, .12), (back, O, WHITE, .12), (key, O, WHITE, .12), (GLASS, O, DARK, .5)]
worn = case + [(bar, O, WHITE, .12), (straps, O, BLACK, .05), (body, O, SKIN, .05)]
face(draw(img, worn, turn(-28, 6), (330, 330), 3.9)); caption(330, 640, 'On the upper arm', 'two rows of straps, so it cannot nod')
face(draw(img, case + [(bar, O, RED, .12)], turn(0, 0), (870, 330), 4.6)); caption(870, 640, 'From the front', '%.0f mm wide with its wings' % (2 * (a.ROWS[0][1] + a.STRAP[1] + a.BAR)))
draw(img, case + [(bar, O, RED, .12)], turn(0, 0, False), (1420, 330), 4.6); caption(1420, 640, 'To the skin', 'four slots for 10 mm strips')
out = np.array([17.0, 0, 0]); V = turn(-32, 24, False)
draw(img, [(front, O, WHITE, .12), (back, O, WHITE, .12), (key, O, WHITE, .12), (bar, out, RED, .12)], V, (330, 960), 4.3); caption(330, 1270, 'The lock', 'push the red bar through until it clicks')
draw(img, [(back, O, WHITE, .12)], turn(-14, 12), (870, 980), 4.6); caption(870, 1270, 'Its inner side', 'the wide tongue below, solid blocks above')
draw(img, [(one, np.array([i * 19 - 19, -14. , 0]), WHITE, .12) for i in range(3)], turn(-20, 38), (1420, 960), 7.0); caption(1420, 1270, 'Sliders', 'only if your strips do not stick to themselves')
save(img, 'arm.png')
