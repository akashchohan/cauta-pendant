#!/usr/bin/env python3
"""A box for testing, not for beauty: screen board in front, behind it on a tray the 1100 mAh battery and a small amplifier on the
left. The ESP32 DevKit goes in last, on the right: its pins stick out through two slots in the lid. Printed face down, no supports. The lid clicks in, and its middle rib holds the tray and
the board. Seen from behind: x right, y up, z from the front of the glass.

    python3 test_box.py        build the parts and check that everything fits
"""
import numpy as np
import make as m
import necklace as k
from make import hyp, cut, both, join, round_both, between, rect

KIT = (28.7, 55.2)          # measured by the author: 27.9 x 54.4, and .4 around it
STRIP, BOARD, CHIPS = 2.5, 1.6, 4.4    # assumed: black pin strip, its board, highest part (USB-C, buttons)
ROWS = (10.9, 13.25)        # slots from the middle, for pin rows 22.86 or 25.4 mm apart, too narrow for the black strip
THIN = 0.8                  # design: the lid at the slots, so that enough of the pins comes out
BAT = (30.5, 44.0, 9.4)     # published on its label
AMP = (19.4, 17.8, 4.0)     # published for Adafruit's MAX98357A board (3 mm high), without its screw block
WALL, FACE, LIP, LIP_R = 1.3, 1.4, 0.8, 23.2
ROOM = m.GLASS_R + m.GAP
X, LOW, HIGH = 31.4, -32.3, 34.3                       # free inside
TRAY = (m.HEADER_TOP + .2, m.HEADER_TOP + 1.3)
DEEP = TRAY[1] + .1 + BAT[2] + .8
BACK = 1.2
RIB = (-0.1, 1.1)
KIT_X = (RIB[1] + X) / 2
KIT_Y = LOW + 1.7 + KIT[1] / 2
CHAIN_Y, CHAIN_Z = 30.4, 9.0
TONGUES = ((-20, 1, 5), (17, 1, 5), (-16, -1, 5), (26.0, -1, 2.9))   # x, top or bottom, half width
BEAD_Z = DEEP - 4.2

def square(x, y, grow=0.0): return rect(x, y - (LOW + HIGH) / 2, X + grow, (HIGH - LOW) / 2 + grow, 2.5 + grow)

def box(x, y, z):
    r = hyp(x, y); out = square(x, y, WALL)
    d = both(out, -LIP - z, z - DEEP, (out + (-LIP + .8 - z)) / 2 ** .5)
    inside = both(square(x, y), FACE - LIP - z)
    d = cut(d, inside)
    d = join(d, both(between(r, ROOM, ROOM + 1.2), between(z, 0, 5.0)))                                     # the ring that centres the glass
    block = both(rect(x, y - (HIGH + 26.6) / 2, 9.5, (HIGH - 26.6) / 2 + .3, 1.0), between(z, 0, TRAY[0] - .4))   # the chain goes through here
    d = join(d, block)
    d = cut(d, both(r - ROOM, -z, z - 40), both(r - LIP_R - np.maximum(-z, 0), z - .1))
    wide = np.minimum(.3 * np.maximum(np.abs(x) - 5, 0), .7)
    d = cut(d, both(rect(y - CHAIN_Y, z - CHAIN_Z, 2.4, 2.1, 1.9) - wide, np.abs(x) - 12))
    d = cut(d, both(np.minimum(hyp(y - CHAIN_Y, z - CHAIN_Z) - 2.6, 99), np.abs(x) - 60, 25 - np.abs(x)))    # and out through both sides
    d = cut(d, both(rect(y, z - m.USB_Z, 6.9, 4.0, 2.0), 20 - x))                                            # USB-C of the screen board
    d = cut(d, both(rect(x - KIT_X, z - 40, 6.8, 40 - TRAY[1] + .2, .5), y))                                  # USB-C of the DevKit, open to the lid
    for s in (-1, 1): d = cut(d, both(hyp(y - s * 12.9, z - m.BTN_Z) - 2.2, x + 20))                          # a pen reaches PWR and BOOT
    for at in (13, -15): d = cut(d, both(hyp(y - at, z - 8.8) - 1.2, 20 - x))                                 # sound for its microphones
    d = cut(d, both(np.minimum(hyp(x + 28, z - 18), hyp(x - 28, z - 18)) - 2.2, 20 - y))                       # wires to transducer and microphone
    for cx, side, half in TONGUES:
        edge = (HIGH if side > 0 else -LOW) - side * y
        d = cut(d, both(hyp(edge - .18, z - BEAD_Z) - .62, np.abs(x - cx) - half - .8))
    return cut(d, both(np.abs(y) - 5, DEEP - 1 - z, x))                                                       # notch for a fingernail

def tray(x, y, z):
    d = both(square(x, y, -.35), between(z, *TRAY))
    d = cut(d, both(np.abs(x) - 10, 26 - y), both(rect(x - 7.2, y - 20, 5.6, 6, 1)), both(rect(x - 6.4, y + 18.8, 5.2, 2.6, 1)))   # chain, battery plug, 8-pin socket
    d = cut(d, both(rect(x + 26, y - 26, 3, 4, 1)))                                                          # wires
    for px, py in m.POSTS: d = join(d, both(hyp(x - px, y - py) - 2.1, between(z, m.POST_END + .1, TRAY[0] + .4)))
    return d

def lid(x, y, z):
    end = DEEP + BACK
    d = both(square(x, y, WALL), between(z, DEEP + .02, end), (square(x, y, WALL) + z - end + .6) / 2 ** .5)
    d = join(d, both(between(x, *RIB), np.abs(y - 1) - 22, between(z, TRAY[1] + .25, DEEP + .5)))
    long = np.abs(y - KIT_Y)
    d = cut(d, both(np.abs(x - KIT_X) - KIT[0] / 2 - .1, long - KIT[1] / 2, z - end + THIN, DEEP - 1 - z))
    d = cut(d, both(between(np.abs(x - KIT_X), *ROWS), long - 25.6))                                          # the pins come out here
    for cx, side, half in TONGUES:
        edge = (HIGH if side > 0 else -LOW) - side * y
        d = join(d, both(between(edge, .15, 1.35), np.abs(x - cx) - half, between(z, DEEP - 6.4, DEEP + .5)),
                 both(hyp(edge - .18, z - BEAD_Z) - .5, edge - 1.0, np.abs(x - cx) - half))
    return d

NAME = {
    'test_box': (box, (-33, -34, -LIP), (33, 36, DEEP), 0.34, m.KEEP),
    'test_box_tray': (tray, (-32, -33, m.POST_END), (32, 35, TRAY[1]), 0.31, m.FLIP),
    'test_box_lid': (lid, (-33, -34, TRAY[1]), (33, 36, DEEP + BACK), 0.31, m.FLIP),
}
m.PARTS.update(NAME)

def fits():
    d, p = m.disc, m.points
    all_ = lambda *q: join(box(*q), tray(*q), lid(*q))
    KIT_Z = DEEP + BACK - THIN - STRIP - BOARD - CHIPS - .1
    PLUG_Z = KIT_Z + CHIPS - 1.6
    pins = lambda apart: np.concatenate([p(KIT_X + s * apart / 2 - .32, KIT_X + s * apart / 2 + .32, KIT_Y - 24.4, KIT_Y + 24.4, DEEP - 2, DEEP + 6) for s in (-1, 1)], 1)
    left = lambda s, y0, z0=TRAY[1] + .1: p(-X + .4, -X + .4 + s[0], y0, y0 + s[1], z0, z0 + s[2])
    tests = {'glass': (box, d(0, 0, m.GLASS_R, .05, m.GLASS_BACK)), 'circuit board': (all_, d(0, 0, m.PCB_R, 1.2, m.PCB_BACK)),
        'USB-C port': (all_, p(15.4, m.USB_X, -4.5, 4.5, m.PCB_BACK, 9.9)), 'USB-C plug': (all_, p(24, 45, -6, 6, m.USB_Z - 3.2, m.USB_Z + 3.2)),
        'SPK and BAT sockets': (all_, np.concatenate([p(-11, -2.4, 15.6, 19.6, m.PCB_BACK, m.CONN_TOP), p(2.8, 11, 15.6, 21.2, m.PCB_BACK, 14)], 1)),
        '8-pin socket': (all_, p(-10.6, 10.2, -20.1, -17.4, m.PCB_BACK, m.HEADER_TOP)), 'battery': (all_, left(BAT, LOW + 1.6)),
        'amplifier': (all_, left(AMP, LOW + 1.6 + BAT[1] + .4)), 'DevKit': (all_, p(KIT_X - KIT[0] / 2, KIT_X + KIT[0] / 2, KIT_Y - KIT[1] / 2 + .3, KIT_Y + KIT[1] / 2 - .3, KIT_Z, KIT_Z + CHIPS + BOARD)),
        'its pins, 22.86 apart': (all_, pins(22.86)), 'its pins, 25.4 apart': (all_, pins(25.4)), 'its USB-C plug': (all_, p(KIT_X - 6, KIT_X + 6, LOW - 20, LOW - 1, PLUG_Z - 3.2, PLUG_Z + 3.2)),
        'chain with a 3.8 mm ring': (box, np.stack([np.repeat(np.linspace(-9, 9, 19), 60), np.tile(CHAIN_Y + 1.9 * np.cos(np.arange(60) / 9.55), 19), np.tile(CHAIN_Z + 1.9 * np.sin(np.arange(60) / 9.55), 19)])),
        'box against lid': (lambda *q: both(box(*q), lid(*q)), p(-33, 33, -34, 36, DEEP - 7, DEEP + 1, .25)), 'box against tray': (lambda *q: both(box(*q), tray(*q)), p(-33, 33, -34, 36, 10, 14, .25)),
        'tray against lid': (lambda *q: both(tray(*q), lid(*q)), p(-33, 33, -34, 36, 12, 15, .25))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, q) in tests.items(): print(f'  {name:26s} {f(*q).min():6.2f}')
    print(f'{2 * (X + WALL):.1f} x {HIGH - LOW + 2 * WALL:.1f} x {LIP + DEEP + BACK:.1f} mm')

if __name__ == '__main__':
    from multiprocessing import get_context
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, NAME): print(line, flush=True)
        after.get()
