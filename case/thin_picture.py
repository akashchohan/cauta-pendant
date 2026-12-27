#!/usr/bin/env python3
"""Draws thin.png: the slimmest pendant beside the river stone, and how the chain keeps it shut. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import *
old = dict(shell=grab(lambda x, y, z: np.minimum(np.minimum(stone.front(x, y, z), stone.back(x, y, z)), p.cap(x, y, z)), (-34, -41, -1), (34, 38, 24)), chain=chain(p.CONN_Y + .1, p.TUNNEL_Z, 19, 22), keys=grab(p.keys, (-37, -27, 5), (-16, 27, 10.5), .22))
import thin as t
lo, hi = (-t.A - .5, t.LOW - .5, -1), (t.A + .5, t.TOP + .5, p.END + .2)
new = dict(shell=grab(lambda x, y, z: np.minimum(t.front(x, y, z), t.back(x, y, z)), lo, hi), chain=chain(t.EYE_Y + .1, t.EYE_Z, 12, 22), keys=grab(t.blades.worn, (-37, -27, 4), (-14, 27, 19), .22))
body, lid = grab(t.front, lo, hi), grab(t.back, (lo[0], lo[1], 5), hi)
page.H = 1010
def show(d, R, at, scale, with_face=False, colour=SAND):
    to = draw(img, [(d['shell'], O, colour, .12), (d['keys'], O, colour, .12), (d['chain'], O, SILVER, .6), (GLASS, O, DARK, .5)], R, at, scale)
    if with_face: face(to)
img = canvas(((250, 300, 330), (620, 300, 330), (1150, 300, 330), (400, 760, 330), (1200, 760, 330)))
show(old, turn(0, 0), (260, 330), 4.9, True); caption(260, 565, 'The one you wear', '64 x 78 x 24.6 mm')
show(new, turn(0, 0), (690, 330), 4.9, True); caption(690, 565, 'The slimmest', '%.0f x %.0f x %.1f mm' % (54.4, 61.0, p.w.LIP + p.END))
show(old, turn(80, 0), (1130, 330), 4.9); show(new, turn(80, 0), (1400, 330), 4.9); caption(1265, 565, 'From the side', 'the old one, the new one')
V = turn(-28, 25, False)
draw(img, [(body, O, SAND, .12), (lid, (0, 0, 18), KEY, .12)], V, (400, 775), 4.4); caption(400, 975, 'The back (orange) has a tab with a hole', '')
draw(img, [(body, O, SAND, .12), (lid, O, KEY, .12), (new['chain'], O, SILVER, .6)], V, (1000, 775), 4.4); caption(1000, 975, 'The chain goes through both: nothing can open', '')
show(new, turn(-38, 8), (1520, 800), 4.6, True, NIGHT); caption(1520, 975, 'In matte black', '')
save(img, 'thin.png')
