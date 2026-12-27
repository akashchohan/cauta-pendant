#!/usr/bin/env python3
"""Draws smooth.png: the mended drop from all sides, how it goes together, and how it stands in the printer. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import O, SILVER, GLASS, chain, face, grab, m, page
from draw import DARK, canvas, caption, draw, part, save, turn
import drop as d
import smooth as s
WHITE, RED, BLUE, OCHRE = (.90, .90, .88), (.80, .24, .20), (.25, .45, .70), (.62, .60, .30)
lo, hi = (-d.A - .5, s.FOOT - .5, -1), (d.A + .5, d.TOP + .5, s.END + .2)
front, back, key = grab(s.front, lo, hi, .28), grab(s.back, (lo[0], lo[1], 8), hi, .2), grab(s.key, (-29, -35, 7.5), (29, -11, 13.5), .2)
crutch, hold, line = grab(s.crutch, (-20, -58, -18), (20, 10, 20), .3), grab(d.holder, (-25, -17, 9), (18, 16.7, 18), .25), chain(d.EYE_Y + .1, 12.2, 17, 28)
cell = grab(lambda x, y, z: m.both(d.cell(x, y), m.between(z, d.BAT_Z, d.BAT_Z + 8)), (-19, -55, 9), (18, -8, 18.5), .4)
voice = grab(lambda x, y, z: m.both(m.rect(x + .25, y - 1.65, 15.15, 10.15, 1), m.between(z, 9.7, 16.7)), (-17, -10, 9), (17, 13, 17.5), .4)
board = grab(lambda x, y, z: m.join(m.both(m.hyp(x, y) - 23, m.between(z, 1.2, 7.65)), m.both(np.abs(np.abs(y) - 6.6) - 3.8, np.abs(x + 18) - 2.1, m.between(z, 7, 13.4)), m.both(m.rect(y, x - 18.7, 10.4, 1.2, .2), m.between(z, 7, 13.4)), m.both(np.abs(x) - 4.6, m.between(y, 16.1, 23.8), m.between(z, 7, 10.9))), (-24, -24, 1), (24, 25, 14), .4)
page.H = 1290
img = canvas(((250, 300, 330), (690, 300, 330), (1250, 300, 330), (300, 900, 330), (1200, 900, 330)))
whole = [(front, O, WHITE, .12), (back, O, WHITE, .12), (key, O, WHITE, .12), (line, O, SILVER, .6), (GLASS, O, DARK, .5)]
for R, at, eyes in ((turn(0, 0), (210, 290), 1), (turn(-38, 8), (560, 290), 1), (turn(90, 0), (870, 290), 0), (turn(25, -50), (1190, 290), 0), (turn(0, 0, False), (1560, 290), 0)):
    to = draw(img, whole, R, at, 4.6)
    if eyes: face(to)
caption(210, 620, 'The front', '%.0f x %.0f x %.0f mm' % (2 * d.A - .5, d.TOP - .25 - s.FOOT, s.LIP + s.END)); caption(560, 620, 'Its edges curve back', ''); caption(870, 620, 'Larger buttons', 'they swing on a solid rib'); caption(1190, 620, 'From below', ''); caption(1560, 620, 'A plain back', 'words larger and deeper')
V = turn(-24, 25, False)
draw(img, [(front, O, WHITE, .12), (board, O, (.10, .34, .24), .1), (key, O, RED, .12)], V, (240, 900), 4.4); caption(240, 1220, '1. Board, then buttons', 'both go in from behind')
draw(img, [(front, O, WHITE, .12), (board, O, (.10, .34, .24), .1), (key, O, RED, .12), (hold, O, OCHRE, .12), (cell, O, BLUE, .2), (voice, O, (.84, .45, .20), .1)], V, (650, 900), 4.4); caption(650, 1220, '2. Holder, speaker, battery', 'as before')
def tilted(v, deg=9):
    t = np.radians(deg); y, z = v[:, 1] + 54.6, v[:, 2] - 13.1; return np.stack([v[:, 0], -54.6 + y * np.cos(t) - z * np.sin(t), 13.1 + y * np.sin(t) + z * np.cos(t)], 1)
lid = (tilted(back[0]), *back[1:]) if isinstance(back, tuple) and np.ndim(back[0]) == 2 else back
draw(img, [(front, O, WHITE, .12), (lid, O, WHITE, .12), (key, O, WHITE, .12)], turn(82, 0), (1040, 900), 4.4); caption(1040, 1220, '3. Tongue in, then tilt shut', 'then the chain: it is locked')
draw(img, [(back, O, WHITE, .12), (crutch, O, (.30, .60, .80), .12)], turn(62, -14), (1430, 900), 4.4); caption(1450, 1220, 'How the back is printed', 'the blue part breaks off')
save(img, 'smooth.png')
