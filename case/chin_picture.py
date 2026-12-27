#!/usr/bin/env python3
"""Draws chin.png: the pendant with its battery below the screen, beside the river stone, and what goes where inside. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import O, SAND, NIGHT, SILVER, GLASS, chain, face, grab, m, p, stone, page
from draw import DARK, canvas, caption, draw, part, save, turn
old = dict(shell=grab(lambda x, y, z: np.minimum(np.minimum(stone.front(x, y, z), stone.back(x, y, z)), p.cap(x, y, z)), (-34, -41, -1), (34, 38, 24)), chain=chain(p.CONN_Y + .1, p.TUNNEL_Z, 19, 22), keys=grab(p.keys, (-37, -27, 5), (-16, 27, 10.5), .22))
import chin as c
t = c.t; c.use(1); lo, hi = (-c.A - .5, c.LOW - .5, -1), (c.A + .5, c.TOP + .5, p.END + .2)
new = dict(shell=grab(lambda x, y, z: np.minimum(c.front(x, y, z), c.back(x, y, z)), lo, hi, .28), chain=chain(t.EYE_Y + .1, t.EYE_Z, 12, 22), keys=grab(c.blades.worn, (-37, -27, 4), (-14, 27, 19), .22))
body, lid = grab(c.front, lo, hi), grab(c.back, (lo[0], lo[1], 5), hi)
box = lambda x0, x1, y0, y1, z0, z1: part((lambda x, y, z: m.both(m.rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, 1.5), m.between(z, z0, z1)), (x0 - 1, y0 - 1, z0 - 1), (x1 + 1, y1 + 1, z1 + 1), .45))
cell = box(-22, 22, *c.BAT_Y, c.BAT_Z, c.BAT_Z + 9.4); voice = box(-16.1, 14.1, -8.6, 11.6, 9.7, 16.7); hold = grab(lambda *a: c.holder(*a, 1), (-19, -19, 9), (17, 24, 18), .28)
board = part((lambda x, y, z: m.join(m.both(m.hyp(x, y) - 23, m.between(z, 1.2, 7.65)), m.both(np.abs(np.abs(x) - 6.6) - 3.8, np.abs(y - 18) - 2.1, m.between(z, 7, 13.4)), m.both(m.rect(x, y + 18.7, 10.4, 1.2, .2), m.between(z, 7, 13.4)), m.both(np.abs(y) - 4.6, m.between(x, 16.1, 23.8), m.between(z, 7, 10.9))), (-25, -25, 0), (25, 25, 14), .45))
page.H = 1210
def show(d, R, at, scale, with_face=False, colour=SAND):
    to = draw(img, [(d['shell'], O, colour, .12), (d['keys'], O, colour, .12), (d['chain'], O, SILVER, .6), (GLASS, O, DARK, .5)], R, at, scale)
    if with_face: face(to)
img = canvas(((250, 300, 330), (690, 300, 330), (1250, 300, 330), (400, 860, 330), (1200, 860, 330)))
show(old, turn(0, 0), (250, 320), 4.6, True); caption(250, 610, 'The one you wear', '64 x 78 x 24.6 mm')
show(new, turn(0, 0), (680, 320), 4.6, True); caption(680, 610, 'Battery below the screen', '%.0f x %.0f x %.0f mm' % (2 * c.A - .5, c.TOP - c.LOW - .5, p.w.LIP + p.END))
show(old, turn(80, 0), (1010, 320), 4.6); show(new, turn(80, 0), (1240, 320), 4.6); caption(1130, 610, 'From the side', 'the old one, the new one')
show(new, turn(-32, 6), (1550, 320), 4.6, True, NIGHT); caption(1550, 610, 'In matte black', '')
V = turn(-28, 25, False); BOARD, CELL, HOLD, VOICE = (.10, .34, .24), (.25, .45, .70), (.62, .60, .30), (.84, .45, .20)
draw(img, [(body, O, SAND, .12), (board, O, BOARD, .1), (hold, O, HOLD, .12)], V, (260, 840), 4.0); caption(260, 1130, '1. Board, keys, holder', '')
draw(img, [(body, O, SAND, .12), (board, O, BOARD, .1), (hold, O, HOLD, .12), (cell, O, CELL, .2), (voice, O, VOICE, .1)], V, (760, 840), 4.0); caption(760, 1130, '2. Speaker and battery', '')
draw(img, [(body, O, SAND, .12), (lid, O, SAND, .12), (new['chain'], O, SILVER, .6)], V, (1320, 840), 4.0); caption(1320, 1130, '3. The back, then the chain through both', '')
save(img, 'chin.png')
