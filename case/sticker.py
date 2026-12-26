#!/usr/bin/env python3
"""Sound through a sticker, to try with the bone transducer you have. Two parts, both print without supports.
sticker_cup: the transducer lies in it, its vibrating face and the thin rim go on the skin with double-sided skin tape.
sticker_tip: goes on the vibrating face with the same tape. Its small round end brings the sound to one spot, for trying places
such as the small flap in front of the ear canal. Hold that one with a finger.   z: 0 is the skin.

    python3 sticker.py        build the parts and check that everything fits
"""
import numpy as np
import make as m
from make import hyp, cut, both, join, melt, between, rect, round_both

B = m.BONE                  # 14 x 21.5 x 7.9, published for Adafruit 1674. Yours: measure
RIM, THIN, SIDE, BACK, FIT = 4.5, 0.6, 1.0, 0.8, 0.15
PROUD = 0.3                 # design: the vibrating face touches first
TOP = B[2] - PROUD + BACK + .1

def cup(x, y, z):
    half = B[0] / 2 + FIT, B[1] / 2 + FIT
    d = both(rect(x, y, half[0] + RIM, half[1] + RIM, 6.0), between(z, 0, THIN))
    body = round_both(rect(x, y, half[0] + SIDE, half[1] + SIDE, 2.5), z - TOP, .8)
    d = join(d, both(body, -z))
    d = cut(d, both(rect(x, y, half[0], half[1], 1.0), z - TOP + BACK))
    return cut(d, both(np.abs(x) - 1.6, y, between(z, THIN + .6, 4.2)))         # the two wires leave here

def tip(x, y, z):
    plate = both(rect(x, y, B[0] / 2 - 1, B[0] / 2 - 1, 3.0), between(z, 0, 1.0))
    r = hyp(x, y)
    post = both(r - 4.0 - .6 * np.maximum(1.6 - z, 0), between(z, 0, 3.0))
    dome = both(hyp(r, z - 3.0 + 3.0) - 5.0, 2.9 - z)
    return join(plate, post, dome)

NAME = {
    'sticker_cup': (cup, (-13, -17, 0), (13, 17, TOP), 0.19, m.KEEP),
    'sticker_tip': (tip, (-7, -7, 0), (7, 7, 5.1), 0.13, m.KEEP),
}
m.PARTS.update(NAME)

def fits():
    part = np.stack(m.points(-B[0] / 2, B[0] / 2, -B[1] / 2, B[1] / 2, -PROUD, B[2] - PROUD))
    corner = (np.abs(part[0]) > B[0] / 2 - .6) & (np.abs(part[1]) > B[1] / 2 - .6)       # its corners are round
    print(f'Transducer in the cup: {cup(*part[:, ~corner]).min():.2f} mm free. {B[0] + 2 * (FIT + RIM):.1f} x {B[1] + 2 * (FIT + RIM):.1f} mm, {TOP:.1f} high', flush=True)

if __name__ == '__main__':
    for name in NAME: print(m.build(name), flush=True)
    fits()
