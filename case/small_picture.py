#!/usr/bin/env python3
"""Draws small.png: the stone before and the two small ones at the same scale, and three ways to colour them. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import pebble as p
import necklace as k
import stone
from draw import DARK, canvas, caption, draw, part, save, svg, turn

O, SAND, NIGHT, SILVER = (0, 0, 0), (.50, .52, .53), (.055, .062, .062), (.72, .74, .76)
GLASS = part((lambda x, y, z: m.round_both(m.hyp(x, y) - 23.1, m.between(z, -.55, 1.1), .3), (-25, -25, -.6), (25, 25, 1.2), .3))
def chain(at, h, out, long=41):
    f = lambda x, y, z: np.hypot(y - at - np.maximum(np.abs(x) - out, 0) ** 1.25 * .95, z - h) * .62 - .62 - .22 * np.cos(x * 2.4)
    return part((lambda x, y, z: m.both(f(x, y, z), np.abs(x) - 33, y - at - long), (-34, at - 3, h - 2.5), (34, at + 42, h + 2.5), .4))
def face(to):
    a, r, u = (to(np.array(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - a, a - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {a[0]:.1f} {a[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.5, 6.5)) + '</g>')
CUT = 8.2
grab = lambda f, lo, hi: part((f, lo, hi, .3))
kinds = {'before': dict(low=[grab(lambda x, y, z: np.minimum(np.minimum(stone.front(x, y, z), stone.back(x, y, z)), p.cap(x, y, z)), (-34, -41, -1), (34, 38, 24))], chain=chain(p.CONN_Y + .1, p.TUNNEL_Z, 19), keys=part((p.keys, (-37, -27, 5), (-16, 27, 10.5), .2)))}
import small as w
for n in w.SHAPES:
    w.use(n); lo, hi = (-w.A - .5, w.LOW - .5, -1), (w.A + .5, w.TOP + .5, p.END + .2); f = lambda x, y, z: np.minimum(w.front(x, y, z), w.back(x, y, z)); kk = p.keys
    whole = part((f, lo, hi, .3))
    kinds[n] = dict(low=[part((lambda x, y, z: m.both(f(x, y, z), z - CUT), lo, hi, .3)), part((lambda x, y, z: m.both(f(x, y, z), CUT - z), lo, hi, .3))], whole=whole, chain=chain(w.EYE_Y + .1, w.EYE_Z, 12), short=chain(w.EYE_Y + .1, w.EYE_Z, 12, 14), keys=part((lambda x, y, z: kk(x, y, z), (-37, -27, 5), (-16, 27, 10.5), .2)))
def show(img, n, R, at, scale, one=SAND, two=None, with_face=True):
    d = kinds[n]; shell = [(d.get('whole') or d['low'][0], one)] if two in (None, one) else list(zip(d['low'], (one, two)))
    items = [(q, O, c, .12) for q, c in shell] + [(d['keys'], O, two or one, .12), (d['short' if two else 'chain'], O, SILVER, .6), (GLASS, O, DARK, .5)]
    to = draw(img, items, R, at, scale)
    if with_face: face(to)
img = canvas(((250, 330, 330), (620, 330, 330), (980, 330, 330), (1500, 330, 330), (400, 880, 330), (900, 880, 330), (1400, 880, 330)))
FRONT, SIDE = turn(0, 0), turn(78, 0)
for n, cx, a, b in (('before', 250, 'The one you wear', '64 x 78 mm, 32 g of plastic'), ('small', 640, 'New, with the speaker', '56 x 73 mm, 23 g'), ('tiny', 1010, 'New, without it', '57 x 66 mm, 20 g')):
    show(img, n, FRONT, (cx, 370), 4.6); caption(cx, 620, a, b)
for n, cx in (('before', 1310), ('small', 1480), ('tiny', 1650)): show(img, n, SIDE, (cx, 370), 4.6, with_face=False)
caption(1480, 620, 'From the side, in the same order', 'the last one runs in towards your chest above and below')
for cx, one, two, a, b in ((400, NIGHT, NIGHT, 'A  All black, matte', 'glass and case become one dark stone'), (900, SAND, NIGHT, 'B  Light front, black back', 'you see a thin disc, the back is lost in the shadow'), (1400, NIGHT, SAND, 'C  Black front, light back', 'the screen seems to float')):
    show(img, 'tiny', turn(-38, 8), (cx, 910), 4.9, one, two); caption(cx, 1130, a, b)
save(img, 'small.png')
