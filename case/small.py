#!/usr/bin/env python3
"""The smallest one: no cap, no connector, no magnets above. Your chain goes straight through the pendant, so nothing can come off.

    python3 small.py         build both versions and check that everything fits (with words: only parts with one of them in their name)

small_* is with the loudspeaker, tiny_* without it. Everything inside sits as in pebble.py. It is taken off by the chain's own clasp,
and charged through its USB-C port. What makes it look thinner than it is: its back runs in towards you, so from the side only the
middle is thick; and printed with a dark back (change the filament at BAND), the eye takes the lighter front for all of it.
Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import necklace as k
import blades
import pebble as p
import stone as s
from make import both, cut, join, hyp, between, rect

SHAPES = {                  # the outline, see stone.py; half as wide, up to, down to; where the battery's room ends; how far the back runs in above and below
    'small': ((32.294, -.204, -3.962, -4.301, -.325, .061, .57, .059, -.183, .106, .567, .158, .041, .039, -.183), (28.4, 33.8, -39.4), 22.4, 5.5),
    'tiny': ((31.124, -.234, -1.856, -2.201, -.161, -.094, -.989, -.437, -.149, .009, .763, -.002, -.039, .02, .023), (28.9, 33.9, -32.1), 21.6, 8.0),
}
EYE_Y, EYE_Z = 28.0, 13.6   # design: the chain's way, above the battery's room and in the middle of the thickness, so that it hangs straight
EDGE = 5.5                  # design: how round the back is at its sides, where the battery's corners need the room
BAND = 9.0                  # design: so high above the printer's bed a second colour looks best
A, TOP, LOW = SHAPES['small'][1]

def use(which):
    global A, TOP, LOW, SOFT
    s.WAVES, (A, TOP, LOW), deep, SOFT = SHAPES[which]
    p.LOUD, p.PINS, p.HANGS = which == 'small', False, 27.4
    p.EDGE_F, p.EDGE_B, p.DEEP, p.END = 5.0, EDGE, deep, deep + 1.4
    p.A, p.TOP, p.FOOT = A, TOP, LOW - 1.5
    p.pebble, p.front, p.back, p.LOOSE = pebble, front, back, False

def pebble(x, y, z):                       # as in pebble.py, but its back runs in further above and below
    d = s.outline(x, y); fore, aft = -p.w.LIP - z, z - p.END
    up = np.abs(y) / (hyp(x, y) + 1e-6); t = np.clip((up - .72) / .28, 0, 1); e = EDGE + (SOFT - EDGE) * t * t * (3 - 2 * t); c = 2 - 2 ** .5
    a = np.maximum(m.round_both(d, fore, p.EDGE_F), m.round_both(d, aft, e))
    return np.maximum(a, np.maximum(d + p.EDGE_F * c + fore, d + e * c + aft) / 2 ** .5)

inside = p.front
def eye(x, y, z): return rect(y - EYE_Y, z - EYE_Z, k.TUNNEL[0] / 2 - .1, k.TUNNEL[1] / 2, 1.8) - np.minimum(.25 * np.maximum(np.abs(x) - 9, 0), .8)
def crown(x, y, z): return both(pebble(x, y, z), np.where(z > p.DEEP - .05, p.capped(x, y, .25), p.capped(x, y)), p.DEEP - .5 - z)      # above the back's lid the front goes all the way
def front(x, y, z):
    whole = p.capped; p.capped = lambda x, y, by=0.0: np.full(np.broadcast(x, y).shape, 99.); d = inside(x, y, z); p.capped = whole; out = s.outline(x, y)
    if p.LOUD:
        mid = p.SP_Z + p.SPEAKER[2] / 2; d = cut(d, both(np.abs(x) - 11.3, np.abs(z - mid) - 6.3, y - p.SP_Y - 1, out + 1.8))
    d = cut(join(d, crown(x, y, z)), eye(x, y, z), blades.room(x, y, z))
    return cut(d, both(np.abs(x - 1) - 5, p.DEEP - .9 - z, -out - 1.2))
plain = s.plain
def back(x, y, z): return cut(plain(x, y, z), both(np.minimum(s.under(x, y, 0), s.under(x, y, 1)), p.END - .45 - z))

PARTS = lambda n: {
    n + '_front': (front, (-A, LOW, -p.w.LIP), (A, TOP, p.END), .29, m.KEEP),
    n + '_back': (back, (-A, LOW, p.DEEP - 4), (A, 27, p.END), .22, m.FLIP),
    n + '_keys': blades.PART,
    n + '_tray': (p.tray, (-26, -26, p.TRAY[0]), (26, 26, p.DEEP), .265, m.KEEP),
}
NOT = ('in cap', 'cap against', 'chain', 'dock', 'taken off', 'stand', 'connector', 'magnets, cap', 'magnets, pendant top', 'battery against speaker', 'keys', 'strips')
def fits():
    p.fits(NOT + (() if p.LOUD else ('speaker',)))
    blades.fits(front, back, p.m.points(-p.q.BAT[0] / 2, p.q.BAT[0] / 2, p.q.MID - p.q.BAT[1] / 2, p.q.MID + p.q.BAT[1] / 2, p.TRAY[1] + .1, p.TRAY[1] + .1 + p.q.BAT[2]))
    ring = np.arange(60) / 9.55; n = 47
    print(f'  chain with a 3.8 mm ring   {front(np.repeat(np.linspace(-23, 23, n), 60), np.tile(EYE_Y + 1.9 * np.cos(ring), n), np.tile(EYE_Z + 1.9 * np.sin(ring), n)).min():.2f}')
    x, z = np.meshgrid(np.arange(-7, 7.1, .5), np.arange(EYE_Z - 2, EYE_Z + 2.1, .5)); y = np.linspace(EYE_Y, TOP + 1, 200)
    print(f'  plastic above the chain    {min((front(np.full_like(y, a), y, np.full_like(y, b)) < 0).sum() for a, b in zip(x.ravel(), z.ravel())) * (y[1] - y[0]):.2f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    p.letters(); s.under(np.zeros(1), np.zeros(1), 0); s.under(np.zeros(1), np.zeros(1), 1)
    for which in SHAPES:
        use(which); parts = PARTS(which)
        if sys.argv[1:] and not any(w in n for w in sys.argv[1:] for n in parts): continue
        m.PARTS.update(parts); print('=====', which, flush=True)
        with get_context('fork').Pool(6) as pool:
            after = pool.apply_async(fits)
            for line in pool.imap(m.build, [n for n in parts if not sys.argv[1:] or any(w in n for w in sys.argv[1:])]): print(line, flush=True)
            after.get()
