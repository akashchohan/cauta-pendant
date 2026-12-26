#!/usr/bin/env python3
"""The case of wear_now.py for the 1100 mAh battery. The battery lies sideways between the board's tall sockets, on a tray that
clicks in and also holds the board; its four corners stand out a little. No screws, no magnets.

    python3 wear_battery.py        build the parts and check that everything fits
"""
import numpy as np
import make as m
import necklace as k
import wear_now as w
from make import hyp, cut, both, join, melt, round_both, between, rect

BAT = (44.0, 30.5, 9.4)     # published on its label
TRAY = (m.POST_END + .1, m.POST_END + 1.1)
SWELL = 0.8                 # design: never squeezed
DEEP = TRAY[1] + .1 + BAT[2] + SWELL
POCKET = (BAT[0] / 2 + 1.3, BAT[1] / 2 + .5)   # half sizes, with room for its wires at the ends
MID = -1.0                  # design: middle of the battery, between the 8-pin socket and SPK, BAT
SKIN = 1.4
CHAIN_Z = 12.0              # design: over the middle of the weight, so it hangs straight
HOLD, HOLD_Z = (52, 128, 240, 300), TRAY[1] + 5.1     # the tray's tongues
SHUT, SHUT_Z = (0, 90, 180, 270), DEEP - 3.6          # the back's tongues
WALL, ROOM = w.WALL, w.ROOM

def near(x, y, at, half):
    a = np.degrees(np.arctan2(y, x)) % 360
    return np.min([np.minimum(np.abs(a - f), 360 - np.abs(a - f)) for f in at], 0) * .4 - half * .4
def outside(x, y, z):                      # round like the glass, four soft corners behind it, rising at 45 degrees
    corners = np.maximum(rect(x, y - MID, POCKET[0] + SKIN, POCKET[1] + SKIN, 4.5), (hyp(x, y) - WALL - (z - 8.7)) / 2 ** .5)
    return melt(hyp(x, y) - WALL, corners, 5.0)
def bead(r, z, at): return hyp(r - 24.55, z - at) - w.BEAD
def pocket(x, y): return rect(x, y - MID, POCKET[0], POCKET[1], 2.0)

def front(x, y, z):
    r = hyp(x, y)
    d = both(outside(x, y, z), m.polygon(r, z, [(-99, -w.LIP), (WALL - .8, -w.LIP), (WALL + 60, 60), (-99, 60)]))
    top = w.CHAIN_Y + k.TUNNEL[0] / 2 + 1.6
    crest = round_both(rect(x, y - top + 8, 9.0, 8, 4.0), between(z, -5, CHAIN_Z + 4), 1.2)
    crest = np.maximum(crest, (y - WALL + 1.2 - (z - 2.0)) / 2 ** .5)
    d = both(melt(d, crest, 3.0), z - DEEP, -w.LIP - z)
    d = cut(d, both(r - ROOM, -z), both(r - w.LIP_R - np.maximum(-z, 0), z - .1), both(pocket(x, y), TRAY[1] - z))
    d = cut(d, both(rect(y, z - m.USB_Z, 6.7, 3.9, 2.0), 20 - x))
    for a in m.BTN_ANGLE:
        o, c = m.turned(x, y, a); d = cut(d, np.maximum(hyp(c, z - m.BTN_Z) - 2.0, -o))
    for a in m.MIC_ANGLE:
        for b in (-8, 0, 8):
            o, c = m.turned(x, y, a + b); d = cut(d, np.maximum(hyp(c, z - 8.8) - 0.8, -o))
    wide = np.minimum(.3 * np.maximum(np.abs(x) - 5, 0), .8)
    d = cut(d, rect(y - w.CHAIN_Y, z - CHAIN_Z, k.TUNNEL[0] / 2, k.TUNNEL[1] / 2, 2.0) - wide)
    d = cut(d, both(bead(r, z, HOLD_Z) - .1, near(x, y, HOLD, w.WIDE + 2)), both(bead(r, z, SHUT_Z) - .1, near(x, y, SHUT, w.WIDE + 2)))
    return cut(d, both(np.abs(x) - 4, DEEP - .9 - z, y))

def tongue(x, y, z, at, lo, hi, z_bead):
    r = hyp(x, y)
    ring = both(between(r, ROOM - 1.25, ROOM - .15), near(x, y, at, w.WIDE), between(z, lo, hi))
    return join(ring, both(bead(r, z, z_bead), near(x, y, at, w.WIDE), ROOM - 1.2 - r))

def tray(x, y, z):                         # holds the board against the lip and keeps its parts off the battery
    d = both(hyp(x, y) - ROOM + .3, between(z, *TRAY))
    for x0, x1, y0, y1 in ((-12.0, -2.4, 15.0, 30.0), (2.4, 12.0, 15.0, 30.0), (-11.1, 10.7, -20.6, -16.9)):
        d = cut(d, rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, .6))
    d = cut(d, both(np.abs(y) - 7.2, 22.8 - x))                                    # the USB-C plug
    return join(d, tongue(x, y, z, HOLD, TRAY[0] + .3, HOLD_Z + 1.1, HOLD_Z))

def back(x, y, z):
    end = DEEP + w.BACK
    d = both(outside(x, y, 99 * np.ones_like(z)) + .05 + np.maximum(z - end + .6, 0), between(z, DEEP + .02, end))
    return join(d, tongue(x, y, z, SHUT, DEEP - 5.4, DEEP + .5, SHUT_Z))

NAME = {
    'wear_battery_front': (front, (-29, -27, -w.LIP), (29, 34, DEEP), 0.29, m.KEEP),
    'wear_battery_tray': (tray, (-26, -26, TRAY[0]), (26, 26, HOLD_Z + 1.2), 0.265, m.KEEP),
    'wear_battery_back': (back, (-29, -27, DEEP - 5.4), (29, 27, DEEP + w.BACK), 0.27, m.FLIP),
}
m.PARTS.update(NAME)

def fits():
    d, p = m.disc, m.points
    all_ = lambda *q: join(front(*q), tray(*q), back(*q))
    bat = p(-BAT[0] / 2, BAT[0] / 2, MID - BAT[1] / 2, MID + BAT[1] / 2, TRAY[1] + .1, TRAY[1] + .1 + BAT[2])
    plugs = np.concatenate([p(-10.5, -3.4, 15.8, 21.2, 9, 14), p(3.4, 10.5, 15.8, 21.2, 9, 14)], 1)
    box = lambda x0, x1, y0, y1, z1: lambda x, y, z: np.sqrt(sum(np.maximum(np.maximum(a - v, v - b), 0) ** 2 for v, a, b in ((x, x0, x1), (y, y0, y1), (z, 6.9, z1))))
    tests = {'glass': (front, d(0, 0, m.GLASS_R, .05, m.GLASS_BACK)), 'circuit board': (all_, d(0, 0, m.PCB_R, 1.2, m.PCB_BACK)),
        'USB-C port': (all_, p(15.4, m.USB_X, -4.5, 4.5, m.PCB_BACK, 9.9)), 'USB-C plug': (all_, p(24, 40, -6, 6, m.USB_Z - 3.2, m.USB_Z + 3.2)),
        'plugs in SPK and BAT': (all_, plugs), '8-pin socket': (all_, p(-10.6, 10.2, -20.1, -17.4, m.PCB_BACK, m.HEADER_TOP)),
        'battery': (all_, bat), 'battery to 8-pin socket': (box(-10.6, 10.2, -20.1, -17.4, m.HEADER_TOP), bat), 'battery to plugs': (box(-11, 11, 15.6, 21.2, 14), bat),
        'battery plug pair': (all_, p(-6.7, 6.7, 15.6, 21.4, 14.6, 20.6)),
        'chain with a 3.8 mm ring': (front, np.stack([np.repeat(np.linspace(-9, 9, 19), 60), np.tile(w.CHAIN_Y + 1.9 * np.cos(np.arange(60) / 9.55), 19), np.tile(CHAIN_Z + 1.9 * np.sin(np.arange(60) / 9.55), 19)])),
        'front against back': (lambda *q: both(front(*q), back(*q)), p(-29, 29, -29, 29, DEEP - 6, DEEP + 1, .2)), 'front against tray': (lambda *q: both(front(*q), tray(*q)), p(-27, 27, -27, 27, 10, 18, .2)),
        'tray against back': (lambda *q: both(tray(*q), back(*q)), p(-27, 27, -27, 27, 14, 18, .2))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, q) in tests.items(): print(f'  {name:26s} {f(*q).min():6.2f}')
    print(f'{2 * (POCKET[0] + SKIN):.1f} x {WALL + w.CHAIN_Y + k.TUNNEL[0] / 2 + 1.6:.1f} x {w.LIP + DEEP + w.BACK:.1f} thick; corners stand out {hyp(POCKET[0] + SKIN - 1.32, POCKET[1] + SKIN - MID - 1.32) - WALL:.1f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, NAME): print(line, flush=True)
        after.get()
