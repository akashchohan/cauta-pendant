#!/usr/bin/env python3
"""The pendant as a river stone: everything inside sits as in pebble.py, only the outside is another one.

    python3 stone.py         build the parts and check that everything fits (with words: only parts with one of them in their name)

The outline was searched by the computer: the smallest one that is round everywhere and leaves .9 mm around every part. Printed and worn; it fell off its chain, see lock.py."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
from make import both, cut, hyp

MID = 1.0                       # the outline as a radius around this height: a mean, then cos and sin of the angle, of twice the angle, ...
WAVES = (35.504, .473, -2.308, -3.778, -.098, .7, .244, -.08, .017, .189, -.009, .356, -.005, -.015, -.011)
SIZE = (33.6, 37.7, -40.7)      # half as wide, up to, down to
def outline(x, y):
    v = y - MID; r = hyp(x, v) + 1e-6; c, s = x / r, v / r; R, slope, ck, sk = WAVES[0], 0.0, 1.0, 0.0
    for n in range(1, len(WAVES) // 2 + 1):
        ck, sk = ck * c - sk * s, sk * c + ck * s; a, b = WAVES[2 * n - 1:2 * n + 1]; R = R + a * ck + b * sk; slope = slope + n * (b * ck - a * sk)
    return (r - R) / np.sqrt(1 + (slope / R) ** 2)
p.outline, p.EDGE_F, p.EDGE_B = outline, 7.0, 5.5
p.A, p.TOP, p.FOOT = SIZE[0], SIZE[1], SIZE[2] - 1.5      # below its foot: a stone has no flat one
p.UP = o.SPLIT + o.PLATE + p.C * p.TOP + p.S * p.FACE_Z + .5

inside = p.front
def front(x, y, z):
    d = inside(x, y, z); out = outline(x, y); mid = p.SP_Z + p.SPEAKER[2] / 2
    d = cut(d, both(np.abs(x) - 11.3, np.abs(z - mid) - 6.3, y - p.SP_Y - 1, out + 1.8))      # a small room before the loudspeaker, so that its slots stay short
    return cut(d, both(np.abs(x - 1) - 5, p.DEEP - .9 - z, -out - 1.2))                         # to open it with a fingernail
p.front = front

UNDER = (('Founded by', 29.0, -9.0), ('Akash Chohan', 40.0, -17.5))      # who made it: words, how wide, how high. Letters well apart, or a 0.4 nozzle makes one hole of them
def under(x, y, n):
    words, wide, mid = UNDER[n]; return p.written(x, y, mid, words, wide, apart=12, kept=p.LETTERS.with_name(f'letters_{n + 1}.npz'))
plain = p.back
def back(x, y, z): return cut(plain(x, y, z), both(np.minimum(under(x, y, 0), under(x, y, 1)), p.END - .45 - z))
p.back = back

A, TOP, LOW = SIZE
PARTS = {
    'stone_front': (front, (-A, LOW, -p.w.LIP), (A, TOP, p.DEEP), .3, m.KEEP),
    'stone_back': (back, (-A, LOW, p.DEEP - 4), (A, 27, p.END), .22, m.FLIP),
    'stone_cap': (p.cap, (-A, 16, p.HOLD_Z - p.UP_H), (A, TOP, p.END), .22, m.FLIP),
    'stone_keys': (p.keys_to_try, (-37, -27, 5), (37, 27, 10.5), .17, m.KEEP),
    'stone_stand': (p.stand, (-o.BOX[0], o.BOX[1], o.SPLIT), (o.BOX[0], o.BOX[2], 68), .32, m.KEEP),
}
m.PARTS.update(PARTS)

if __name__ == '__main__':
    from multiprocessing import get_context
    p.letters(); under(np.zeros(1), np.zeros(1), 0); under(np.zeros(1), np.zeros(1), 1)
    with get_context('fork').Pool(6) as pool:
        after = pool.apply_async(p.fits)
        for line in pool.imap(m.build, [n for n in PARTS if not sys.argv[1:] or any(w in n for w in sys.argv[1:])]): print(line, flush=True)
        after.get()
