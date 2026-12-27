#!/usr/bin/env python3
"""Draws drop.png: the round one with the USB port above, beside the river stone and the one with the battery across, and what goes where. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import O, SAND, NIGHT, SILVER, GLASS, chain, face, grab, m, p, stone, page
from draw import DARK, canvas, caption, draw, part, save, turn
old = dict(shell=grab(lambda x, y, z: np.minimum(np.minimum(stone.front(x, y, z), stone.back(x, y, z)), p.cap(x, y, z)), (-34, -41, -1), (34, 38, 24)), chain=chain(p.CONN_Y + .1, p.TUNNEL_Z, 19, 22), keys=grab(p.keys, (-37, -27, 5), (-16, 27, 10.5), .22))
import drop as d
lo, hi = (-d.A - .5, d.LOW - .5, -1), (d.A + .5, d.TOP + .5, d.END + .2)
key = grab(d.key, (-29, -33, 7.5), (29, -1, 13.5), .22)
new = dict(shell=grab(lambda x, y, z: np.minimum(d.front(x, y, z), d.back(x, y, z)), lo, hi, .28), chain=chain(d.EYE_Y + .1, 12.2, 17, 28), keys=key)
body, lid = grab(d.front, lo, hi, .28), grab(d.back, (lo[0], lo[1], 8), hi, .28)
box = lambda x0, x1, y0, y1, z0, z1: part((lambda x, y, z: m.both(m.rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, 1.5), m.between(z, z0, z1)), (x0 - 1, y0 - 1, z0 - 1), (x1 + 1, y1 + 1, z1 + 1), .45))
cell = grab(lambda x, y, z: m.both(d.cell(x, y), m.between(z, d.BAT_Z, d.BAT_Z + 8)), (-19, -55, 9), (18, -8, 18.5), .4); voice = box(-15.4, 14.9, -8.5, 11.8, 9.7, 16.7); hold = grab(d.holder, (-25, -17, 9), (18, 16.7, 18), .25)
board = part((lambda x, y, z: m.join(m.both(m.hyp(x, y) - 23, m.between(z, 1.2, 7.65)), m.both(np.abs(np.abs(y) - 6.6) - 3.8, np.abs(x + 18) - 2.1, m.between(z, 7, 13.4)), m.both(m.rect(y, x - 18.7, 10.4, 1.2, .2), m.between(z, 7, 13.4)), m.both(np.abs(x) - 4.6, m.between(y, 16.1, 23.8), m.between(z, 7, 10.9))), (-25, -25, 0), (25, 25, 14), .45))
page.H = 1210
def show(o, R, at, scale, with_face=False, colour=SAND, glass=True):
    to = draw(img, [(o['shell'], O, colour, .12), (o['keys'], O, colour, .12), (o['chain'], O, SILVER, .6)] + ([(GLASS, O, DARK, .5)] if glass else []), R, at, scale)
    if with_face: face(to)
img = canvas(((250, 300, 330), (690, 300, 330), (1250, 300, 330), (400, 860, 330), (1200, 860, 330)))
show(old, turn(0, 0), (240, 330), 4.5, True); caption(240, 610, 'The one you wear', '64 x 78 x 24.6 mm')
show(new, turn(0, 0), (640, 290), 4.5, True); caption(640, 610, 'The new one', '%.0f x %.0f x %.0f mm' % (2 * d.A - .5, d.TOP - d.LOW - .5, d.LIP + d.END))
show(old, turn(80, 0), (940, 330), 4.5); show(new, turn(80, 0), (1150, 290), 4.5); caption(1050, 610, 'From the side', 'the old one, the new one')
show(new, turn(-32, 6), (1490, 290), 4.5, True, NIGHT); caption(1490, 610, 'In matte black', '')
V = turn(-24, 25, False); BOARD, CELL, HOLD, VOICE, KEY = (.10, .34, .24), (.25, .45, .70), (.62, .60, .30), (.84, .45, .20), (.75, .20, .20)
draw(img, [(body, O, SAND, .12), (board, O, BOARD, .1), (hold, O, HOLD, .12), (key, O, KEY, .12)], V, (250, 830), 3.9); caption(250, 1130, '1. Board, keys, holder', '')
draw(img, [(body, O, SAND, .12), (board, O, BOARD, .1), (hold, O, HOLD, .12), (key, O, KEY, .12), (cell, O, CELL, .2), (voice, O, VOICE, .1)], V, (680, 830), 3.9); caption(680, 1130, '2. Speaker and battery, as in your photo', '')
draw(img, [(body, O, SAND, .12), (lid, O, SAND, .12), (key, O, SAND, .12), (new['chain'], O, SILVER, .6)], V, (1110, 830), 3.9); caption(1110, 1130, '3. The back, then the chain', '')
show(new, turn(28, -52), (1500, 830), 3.9); caption(1500, 1130, 'Seen from below', '')
save(img, 'drop.png')
