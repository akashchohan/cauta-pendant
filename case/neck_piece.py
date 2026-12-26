#!/usr/bin/env python3
"""The Bluetooth piece for the back of the neck: a small ESP32 board and the amplifier for the bone pad, side by side. The chain
lies in the open groove along its upper edge. The wire from the pendant comes in at one end, the wire to the ear leaves at the
other. x along the neck, y up, z from the skin outwards. Both parts print flat, without supports.

    python3 neck_piece.py        build the parts and check that everything fits
"""
import numpy as np
import make as m
import necklace as k
from make import hyp, cut, both, join, between, rect

BOARDS = {'Stamp-Pico': (24.0, 18.0, 4.6), 'TinyPICO Nano': (27.0, 13.0, 4.6)}   # published; the height of the Nano is assumed
AMP = (19.4, 17.8, 4.4)     # published for Adafruit's MAX98357A, 3 mm, and 1.4 for soldered wires. Without its screw block
BAY = (27.4, 18.4, 4.9)     # design: either board fits
MIDDLE = 3.0                # design: wires from one to the other
SIDE, FACE, FLOOR = 1.2, 0.9, 1.0
LONG = BAY[0] + MIDDLE + AMP[0] + .4        # free inside
X, Y = LONG / 2, BAY[1] / 2
TOP = FLOOR + BAY[2] + FACE
CURVE = 150.0               # design: the skin side is a little flatter than the neck (100, assumed), so the ends stay thin
CH = k.CHAIN + .5           # the groove for the chain
RAIL_Y, RAIL_Z = Y + SIDE + CH / 2, TOP - CH / 2 - 1.3
HIGH = RAIL_Y + CH / 2 + 1.1

def skin(x): return CURVE - np.sqrt(np.maximum(CURVE ** 2 - x ** 2, 0))          # how far the ends come down towards the neck
def outline(x, y): return rect(x, y - (HIGH - Y - SIDE) / 2, X + SIDE, (HIGH + Y + SIDE) / 2, 2.6)
def room(x, y): return rect(x, y, X, Y, 0.3)
def click(x, y, z, r): return both(hyp(np.abs(y) - Y - .05, z - .5) - r, np.abs(np.abs(x) - 12) - 6 - r)      # two on each long side

def cover(x, y, z):
    out = outline(x, y)
    d = both(out, z - TOP, -z, (out + z - TOP + .8) / 2 ** .5)
    d = cut(d, both(room(x, y), z - TOP + FACE), click(x, y, z, .5))
    wall = X - AMP[0] - .4 - MIDDLE / 2
    d = join(d, both(np.abs(x - wall) - .5, np.abs(np.abs(y) - Y / 2) - 1.6, TOP - 2.6 - z, z - TOP + .4))     # keep the two apart, wires pass between
    d = cut(d, join(hyp(y - RAIL_Y, z - RAIL_Z) - CH / 2, both(np.abs(y - RAIL_Y) - CH * .42, RAIL_Z - z)))   # the chain
    for s in (-1, 1): d = cut(d, both(hyp(y - s * 5.0, z - 3.4) - k.WIRE / 2 - .15, X - 1 - s * x))           # one wire in, one out
    return cut(d, both(rect(y + 3, z, 3, .9, .3), X - 1 - x))                                                 # a fingernail opens it

def floor(x, y, z):                        # flat inside, curved towards the skin
    r = room(x, y) + .12
    under = -(skin(x) + .4) - z
    d = both(r, z - FLOOR, under, (r + under + .5) / 2 ** .5)
    return join(d, both(click(x, y, z, .38), np.abs(y) - Y - .3))

NAME = {
    'neck_piece_cover': (cover, (-28, -12, 0), (28, 16, TOP), 0.21, m.FLIP),
    'neck_piece_floor': (floor, (-28, -12, -4), (28, 12, FLOOR), 0.21, m.FLIP),
}
m.PARTS.update(NAME)

def fits():
    p = m.points
    all_ = lambda *q: join(cover(*q), floor(*q))
    def put(size, left): return p(left, left + size[0], -size[1] / 2, size[1] / 2, FLOOR + .1, FLOOR + .1 + size[2])
    a = np.arange(60) / 9.55
    chain = np.stack([np.repeat(np.linspace(-X, X, 40), 60), np.tile(RAIL_Y + k.CHAIN / 2 * np.cos(a), 40), np.tile(RAIL_Z + k.CHAIN / 2 * np.sin(a), 40)])
    tests = {n: (all_, put(s, -X + .2)) for n, s in BOARDS.items()}
    tests |= {'amplifier': (all_, put(AMP, X - AMP[0] - .2)), 'chain': (all_, chain),
              'cover against floor': (lambda *q: both(cover(*q), floor(*q)), p(-28, 28, -12, 12, -4, 2, .15))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, q) in tests.items(): print(f'  {name:22s} {f(*q).min():6.2f}')
    print(f'{2 * (X + SIDE):.1f} x {HIGH + Y + SIDE:.1f} mm, {TOP + .4:.1f} thick in the middle, {TOP + .4 + skin(X):.1f} at the ends', flush=True)

if __name__ == '__main__':
    from multiprocessing import get_context
    with get_context('fork').Pool(3) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, NAME): print(line, flush=True)
        after.get()
