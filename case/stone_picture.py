#!/usr/bin/env python3
"""Draws stone.png from the same shapes as stone.py. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import necklace as k
import stone
import pebble as p
import dock as d
from draw import BOARD, BRASS, DARK, GREY, MINT, WHITE, canvas, caption, draw, note, part, save, svg, text, turn

O, M = (0, 0, 0), np.array
SAND, SILVER = (.36, .38, .39), (.72, .74, .76)
def desk(mesh, off=0.0): pts, tris = mesh; x, b, u = p.stand_up(pts[:, 0], pts[:, 1], pts[:, 2] - off); return np.stack([x, b, u], 1), tris
def view(yaw, pitch):
    a, b = np.radians(yaw), np.radians(pitch); Y = M([[np.cos(a), np.sin(a), 0], [0, 0, 1], [np.sin(a), -np.cos(a), 0]])
    return M([[1, 0, 0], [0, np.cos(b), -np.sin(b)], [0, np.sin(b), np.cos(b)]]) @ Y
def shift(mesh, x=0, y=0, z=0): return mesh[0] + [x, y, z], mesh[1]
GLASS = part((lambda x, y, z: m.round_both(m.hyp(x, y) - 23.1, m.between(z, -.55, 1.1), .3), (-25, -25, -.6), (25, 25, 1.2), .3))
front, tray, back, cap, stand, stops = (part(n) for n in ('stone_front', 'pebble_tray', 'stone_back', 'stone_cap', 'stone_stand', 'pebble_stops')); keys = part((p.keys, (-37, -27, 5), (-16, 27, 10.5), .2)); base = part('dock_base')
def chain(x, y, z):                        # small links on a curve through the cap and up to the neck
    a = np.abs(x); top = p.CONN_Y + .1 + np.maximum(a - 19, 0) ** 1.25 * .95; return hyp3(y - top, z - p.TUNNEL_Z) * .62 - .62 - .22 * np.cos(x * 2.4)
hyp3 = np.hypot
CHAIN = part((lambda x, y, z: m.both(chain(x, y, z), np.abs(x) - 41), (-42, 28, p.TUNNEL_Z - 2.5), (42, 82, p.TUNNEL_Z + 2.5), .4))
box = lambda x0, x1, y0, y1, z0, z1, r=1.0: part((lambda x, y, z: m.round_both(m.rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, r), m.between(z, z0, z1), .4), (x0, y0, z0), (x1, y1, z1), .4))
S = p.SPEAKER; speaker = box(-S[0] / 2, S[0] / 2, p.SP_Y + .1, p.SP_Y + .1 + S[1], p.SP_Z + .1, p.SP_Z + .1 + S[2])
battery = box(-22, 22, p.q.MID - 15.25, p.q.MID + 15.25, p.TRAY[1] + .1, p.TRAY[1] + 9.5, 2.0)
board = part((lambda x, y, z: m.both(m.hyp(x, y) - 23, m.between(z, 5.3, 6.9)), (-23, -23, 5), (23, 23, 7), .3))
def round_(at, z0): return part((lambda x, y, z: m.both(p.pair(x, y, at) - 3, m.between(z, z0, z0 + 3)), (-at[0] - 3.2, at[1] - 3.2, z0), (at[0] + 3.2, at[1] + 3.2, z0 + 3), .2))
UP, IN_CAP = round_(p.UP_AT, p.FACE_Z - p.UP_H - 3), round_(p.UP_AT, p.HOLD_Z - p.UP_H); DOWN, IN_BACK = round_(p.DOWN_AT, p.DEEP - p.DOWN_H - 3.2), round_(p.DOWN_AT, p.DEEP - p.DOWN_H)
half = part((lambda x, y, z: m.both(m.rect(x, y - p.CONN_Y, p.CONN[0] / 2, p.CONN[1] / 2, .3), m.between(z, 0, 5.5)), (-16, 26, -.5), (16, 34, 6), .25))
dots = part((lambda x, y, z: m.join(*(m.both(m.hyp(x - (n - 3.5) * d.PIN, y - p.CONN_Y) - .75, m.between(z, 0, .5)) for n in range(8))), (-11, 28, -.3), (11, 32, .8), .15))
half, dots = shift(half, z=p.FACE_Z - 5.5), shift(dots, z=p.FACE_Z - .3)
def face(to):                              # Cauta on the glass
    o_, r, u = (to(M(v, float)) for v in ([0, 0, -.55], [-1, 0, -.55], [0, 1, -.55])); r, u = r - o_, o_ - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {o_[0]:.1f} {o_[1]:.1f})">' + ''.join(f'<rect x="{x - 2.6}" y="-6" width="5.2" height="8" rx="2.6" fill="#eaf7ee"/>' for x in (-6.4, 6.4)) + '<path d="M-2.2 5.4Q0 7.4 2.2 5.4" fill="none" stroke="#eaf7ee" stroke-width=".8" stroke-linecap="round"/></g>')
worn = [(front, O, SAND, .15), (back, O, SAND, .15), (cap, O, SAND, .15), (keys, O, SAND, .15), (CHAIN, O, SILVER, .6), (GLASS, O, DARK, .5)]
img = canvas(((330, 420, 420), (930, 420, 420), (1490, 420, 380), (420, 980, 330), (1240, 980, 460)))
one = draw(img, worn, turn(-18, 6), (330, 440), 5.9); face(one)
draw(img, worn, turn(24, 10, False), (930, 440), 5.9)
draw(img, [(front, O, SAND, .15), (back, O, SAND, .15), (half, O, DARK, .3), (dots, O, BRASS, .5), (UP, O, SILVER, .6), (shift(cap, y=17, z=6), O, SAND, .15), (shift(IN_CAP, y=17, z=6), O, SILVER, .6)], turn(-30, 26, False), (1490, 460), 5.2)
draw(img, [(desk(front), O, SAND, .15), (desk(back), O, SAND, .15), (desk(keys), O, SAND, .15), (desk(GLASS), O, DARK, .5), (stand, O, WHITE, .15), (base, O, WHITE, .15)], view(-26, 12), (330, 1108), 3.7)
R = turn(-62, 22, False); g = 1
draw(img, [(front, O, SAND, .15), (keys, O, MINT, .2), (shift(DOWN, z=8), O, SILVER, .6), (shift(board, z=26), O, BOARD, .3), (shift(tray, z=36), O, MINT, .2), (shift(battery, z=44), O, GREY, .3), (shift(speaker, z=26), O, DARK, .5), (shift(back, z=66), O, SAND, .15), (shift(IN_BACK, z=62), O, SILVER, .6)], R, (1080, 960), 3.6)
caption(330, 748, 'Worn', '64 x 78 x 24.6 mm'); caption(930, 748, 'From behind', 'the cap on the chain completes it'); caption(1490, 748, 'The cap comes off', 'the same magnets and connector as the pebble')
caption(330, 1165, 'In the dock', 'a stand of its own on the same box'); caption(1200, 1165, 'Inside', 'the loudspeaker stands in the foot, its face to the ground')
save(img, 'stone.png')
