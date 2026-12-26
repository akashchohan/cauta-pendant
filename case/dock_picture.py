#!/usr/bin/env python3
"""Draws dock.png from the same shapes as dock.py. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import necklace as k
import wear_battery as q
import dock as d
from draw import BOARD, BRASS, DARK, MINT, WHITE, canvas, caption, draw, note, part, save, svg, text, turn

O, M = (0, 0, 0), np.array
def desk(mesh, off=0.0):                   # from the pendant's axes to the desk; off: that far pulled away
    pts, tris = mesh; x, b, u = d.stand_up(pts[:, 0], pts[:, 1], pts[:, 2] - off); return np.stack([x, b, u], 1), tris
def view(yaw, pitch):                      # yaw 0 looks at the glass, 90 from the right, 180 from behind
    a, b = np.radians(yaw), np.radians(pitch)
    Y = M([[np.cos(a), np.sin(a), 0], [0, 0, 1], [np.sin(a), -np.cos(a), 0]])
    return M([[1, 0, 0], [0, np.cos(b), -np.sin(b)], [0, np.sin(b), np.cos(b)]]) @ Y

GLASS = part((lambda x, y, z: m.round_both(m.hyp(x, y) - m.GLASS_R, m.between(z, 0, 1.1), .5), (-25, -25, 0), (25, 25, 1.2), .3))
front, tray, holder, stand, base = (part(n) for n in ('pogo_front', 'pogo_tray', 'pogo_holder', 'dock_stand', 'dock_base')); back = part('wear_battery_back')
half = part((lambda x, y, z: m.both(m.rect(x, y - d.CONN_Y, d.CONN[0] / 2, d.CONN[1] / 2, .3), m.between(z, 0, d.CONN[2])), (-16, 26, -.5), (16, 34, 6), .25))
dots = part((lambda x, y, z: m.join(*(m.both(m.hyp(x - (n - 3.5) * d.PIN, y - d.CONN_Y) - .75, m.between(z, 0, .5)) for n in range(8))), (-11, 28, -.3), (11, 32, .8), .15))
def bent(x, b, u):                         # the cable: through its hole, past the posts
    side = np.interp(b, [d.INNER - 34, d.INNER - 26, d.INNER - 17, d.INNER - 8, d.INNER, 80], [0, 1.0, -1.0, 1.0, 0, 0])
    return m.both(m.hyp(x - side, u - 1.6 - d.CABLE / 2) - d.CABLE / 2, m.between(b, d.INNER - 31, d.BOX[2] + 16))
module = part((bent, (-6, d.INNER - 32, .5), (6, d.BOX[2] + 17, 8), .35))
def pendant(off=0.0): return [(desk(front, off), O, WHITE, .25), (desk(back, off), O, MINT, .2), (desk(GLASS, off), O, DARK, .5)]
def eyes(to, off=0.0):                     # Cauta's eyes on the glass
    o, r, u = (to(desk((M([p], float), None), off)[0][0]) for p in ([0, 0, 0], [1, 0, 0], [0, -1, 0]))
    r, u = r - o, o - u
    svg.append(f'<g transform="matrix({r[0]:.4f} {r[1]:.4f} {u[0]:.4f} {u[1]:.4f} {o[0]:.1f} {o[1]:.1f})"><circle r="21.5" fill="none" stroke="#5fe3a1" stroke-width=".7" opacity=".8"/>'
               + ''.join(f'<rect x="{x - 2.7}" y="-6.5" width="5.4" height="8.4" rx="2.7" fill="#a9f5cf"/>' for x in (-6.6, 6.6)) + '<path d="M-2 6Q0 7.6 2 6" fill="none" stroke="#5fe3a1" stroke-width=".7" stroke-linecap="round"/></g>')

img = canvas(((330, 420, 420), (930, 420, 420), (1480, 420, 380), (450, 980, 330), (1300, 980, 420)))
K = 6.6
one = draw(img, pendant() + [(stand, O, WHITE, .2), (base, O, MINT, .2)], view(-24, 12), (330, 640), K)
pads = [(desk((half[0] + [0, 0, d.HOLD_Z + .02], half[1])), O, DARK, .3), (desk((dots[0] + [0, 0, d.HOLD_Z - .3], dots[1])), O, BRASS, .5)]
two = draw(img, [(stand, O, WHITE, .2), (base, O, MINT, .2)] + pads, view(-24, 24), (930, 620), K)
three = draw(img, pendant() + [(stand, O, WHITE, .2), (base, O, MINT, .2), (module, O, DARK, .3)], view(150, 18), (1490, 600), K)
four = draw(img, [(base, O, MINT, .2), (module, O, DARK, .3)], view(-30, 58), (430, 1040), 5.2)
mine = [(front, O, WHITE, .25), (back, O, MINT, .2), ((half[0] + [0, 0, d.FACE_Z - d.CONN[2]], half[1]), O, DARK, .3), ((dots[0] + [0, 0, d.FACE_Z - .3], dots[1]), O, BRASS, .5)]
five = draw(img, mine, turn(-28, 34, False), (980, 985), 4.6)
six = draw(img, mine + [(holder, O, BRASS, .2)], turn(-28, 34, False), (1400, 985), 4.6)
eyes(one)
text(60, 66, 'On the desk, and on the chain', 34, '#eafff5', 'start', 500)
text(60, 98, 'An 8-pin magnetic connector at the pendant’s top meets its other half on the dock, or a holder on your chain.', 19, '#8fb5a4', 'start')
caption(330, 730, 'On its dock', 'it stands on its head, the picture turns itself'); caption(930, 730, 'The dock alone', 'two pegs carry, magnets hold'); caption(1490, 730, 'From behind', 'your cut USB-A cable')
caption(430, 1165, 'The box below', 'three posts hold the cable; coins make it heavy'); caption(980, 1165, 'The pendant’s back', 'connector and holes for the pegs'); caption(1400, 1165, 'With the chain’s holder', 'the chain runs through it')
save(img, 'dock.png')
