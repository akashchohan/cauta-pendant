#!/usr/bin/env python3
"""A case to wear now, without battery and magnets: a deep ring with a way through for your chain, and a back that clicks in.
The board goes in from behind, glass first, against a small lip, so it cannot fall out. Uses the tools in make.py.

    python3 wear_now.py        build the parts and check that everything fits
"""
import numpy as np
import make as m
import necklace as k
from make import hyp, cut, both, join, melt, round_both, between, rect

LIP, LIP_R = 0.8, 23.2      # design: thickness and inner radius of the lip in front of the glass. The picture ends at 22.1
SPARE = 2.2                 # design: free depth behind the tallest part, the 8-pin socket (12.4)
DEEP = m.HEADER_TOP + SPARE # inside, from the front of the glass to the back
ROOM = m.GLASS_R + m.GAP    # the same fit as the ring that was printed first
WALL = ROOM + 1.5
BACK = 1.2
CHAIN_Y, CHAIN_Z = 28.4, 9.6
FINGERS, WIDE, LONG = (55, 125, 235, 305), 8, 6.2   # design: springy tongues of the back, degrees, half width in degrees, length
BEAD_Z, BEAD = DEEP - 3.6, .5

def front(x, y, z):
    r = hyp(x, y)
    d = m.polygon(r, z, [(-99, -LIP), (WALL - .8, -LIP), (WALL, -LIP + .8), (WALL, DEEP), (-99, DEEP)])
    top = CHAIN_Y + k.TUNNEL[0] / 2 + 1.6
    crest = round_both(rect(x, y - top + 8, 9.0, 8, 4.0), between(z, -5, 13.6), 1.2)
    crest = np.maximum(crest, (y - WALL + 1.2 - z) / 2 ** .5)                      # its underside rises at 45 degrees: no supports
    d = both(melt(d, crest, 3.0), z - DEEP, -LIP - z)
    d = cut(d, both(r - ROOM, -z), both(r - LIP_R - np.maximum(-z, 0), z - .1))
    d = cut(d, both(rect(y, z - m.USB_Z, 6.7, 3.9, 2.0), 20 - x))
    for a in m.BTN_ANGLE:
        o, c = m.turned(x, y, a); d = cut(d, np.maximum(hyp(c, z - m.BTN_Z) - 2.0, -o))
    for a in m.MIC_ANGLE:
        for b in (-8, 0, 8):
            o, c = m.turned(x, y, a + b); d = cut(d, np.maximum(hyp(c, z - 8.8) - 0.8, -o))
    wide = np.minimum(.3 * np.maximum(np.abs(x) - 5, 0), .8)                       # soft mouths, so the chain does not rub
    d = cut(d, rect(y - CHAIN_Y, z - CHAIN_Z, k.TUNNEL[0] / 2, k.TUNNEL[1] / 2, 2.0) - wide)
    d = cut(d, both(hyp(r - 24.55, z - BEAD_Z) - BEAD - .1, near(x, y, WIDE + 2)))
    return cut(d, both(np.abs(x) - 4, DEEP - .9 - z, y))                           # a notch at the bottom to open it with a fingernail

def near(x, y, half):                      # inside one of the four directions
    a = np.degrees(np.arctan2(y, x)) % 360
    return np.min([np.abs(a - f) for f in FINGERS], 0) * .4 - half * .4

def back(x, y, z):
    r = hyp(x, y); end = DEEP + BACK
    d = both(m.polygon(r, z, [(-99, -99), (WALL, -99), (WALL, end - .6), (WALL - .6, end), (-99, end)]), DEEP + .02 - z)
    ring = both(between(r, ROOM - 1.25, ROOM - .15), near(x, y, WIDE), between(z, DEEP - LONG, DEEP + .5))
    d = join(d, ring, both(hyp(r - 24.55, z - BEAD_Z) - BEAD, near(x, y, WIDE), ROOM - 1.2 - r))
    for px, py in m.POSTS:
        q = hyp(x - px, y - py)
        d = join(d, both(q - 2.1, between(z, m.POST_END + .3, DEEP + .5)))         # they keep the glass against the lip
    for px, py in m.POSTS:
        q = hyp(x - px, y - py)
        d = cut(d, q - 1.15, (q - (2.1 - (end - z))) / 2 ** .5)                    # for M2 x 8 screws, if you have them
    return d

def grip_holder(x, y, z):                  # the small holder for the ring that is already printed, with thicker pegs: they grip
    pegs = hyp(hyp(np.abs(x) - k.PEG[0], y - k.PEG[1]), np.maximum(k.HOLDER_Z - k.PEG_LONG + k.PEG[2] - z, 0)) - k.PEG[2] - .17
    return join(k.holder(x, y, z), both(pegs, z - k.HOLDER_Z - 2))

NAME = {
    'wear_now_front': (front, (-27, -27, -LIP), (27, 34, DEEP), 0.265, m.KEEP),
    'wear_now_back': (back, (-27, -27, DEEP - LONG), (27, 27, DEEP + BACK), 0.27, m.FLIP),
    'wear_now_holder': (grip_holder, (-15, 23, 5), (15, 33, 24), 0.22, m.FLIP),
}
m.PARTS.update(NAME)

def fits():
    d = m.disc; p = m.points
    all_ = lambda *q: join(front(*q), back(*q))
    tests = {'glass': (front, d(0, 0, m.GLASS_R, .05, m.GLASS_BACK)), 'circuit board': (all_, d(0, 0, m.PCB_R, 1.2, m.PCB_BACK)),
        'USB-C port': (all_, p(15.4, m.USB_X, -4.5, 4.5, m.PCB_BACK, 9.9)), 'USB-C plug': (all_, p(24, 40, -6, 6, m.USB_Z - 3.2, m.USB_Z + 3.2)),
        'SPK and BAT sockets': (all_, np.concatenate([p(-11, -2.4, 15.6, 19.6, m.PCB_BACK, m.CONN_TOP), p(2.8, 11, 15.6, 19.6, m.PCB_BACK, m.CONN_TOP)], 1)),
        '8-pin socket': (all_, p(-10.6, 10.2, -20.1, -17.4, m.PCB_BACK, m.HEADER_TOP)), 'buttons': (back, np.concatenate([np.stack(m.disc(m.BTN_R * np.cos(np.radians(a)), m.BTN_R * np.sin(np.radians(a)), 2, 6.9, 8.9)) for a in m.BTN_ANGLE], 1)),
        'chain with a 3.8 mm ring': (front, np.stack([np.repeat(np.linspace(-9, 9, 19), 60), np.tile(CHAIN_Y + 1.9 * np.cos(np.arange(60) / 9.55), 19), np.tile(CHAIN_Z + 1.9 * np.sin(np.arange(60) / 9.55), 19)])),
        'front against back': (lambda *q: both(front(*q), back(*q)), p(-27, 27, -27, 27, DEEP - LONG, DEEP + 1, .2))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, q) in tests.items(): print(f'  {name:26s} {f(*q).min():6.2f}')
    print(f'{2 * WALL:.1f} wide, {WALL + CHAIN_Y + k.TUNNEL[0] / 2 + 1.6:.1f} high, {LIP + DEEP + BACK:.1f} thick; room for parts up to {DEEP:.1f} behind the front of the glass')

if __name__ == '__main__':
    for name in NAME: print(m.build(name), flush=True)
    fits()
