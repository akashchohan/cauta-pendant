#!/usr/bin/env python3
"""The river stone with a lock: it cannot fall off its chain, and it is narrower. Everything inside sits as in pebble.py.

    python3 lock.py          build both versions and check that everything fits (with words: only parts with one of them in their name)

The chain runs through a hook, not only through the cap. The hook reaches into the pendant and behind a lip there; the pendant then
slides down a little, and its own weight keeps it locked. Two magnets pull it in, and low pads around them click into the pendant.
To take it off: hold the cap, pull the pendant lightly away from it, push it up, and it is free.
lock_* is with the loudspeaker, quiet_* without it: shorter and lighter, for a voice in your earphones. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import necklace as k
import dock as o
import pebble as p
import stone as s
from make import both, cut, join, hyp, between, rect, round_both

# The outline: the smallest one that is round everywhere (no curve tighter than 18 mm) and leaves .9 mm around every part. See stone.py
SHAPES = {
    'lock': ((34.049, -.011, -1.322, -5.474, .023, .009, -.009, -.118, .007, .01, .18, .432, -.012, -.006, -.167), (29.1, 39.1, -39.0)),
    'quiet': ((32.841, .033, .972, -3.499, -.017, .017, -1.563, -.782, -.05, -.037, .175, .359, .008, -.001, .093), (29.2, 39.1, -31.7)),
}
SLIDE = 1.6                 # design: so far it slides down into the lock
HOOK_Y, NECK, TOE = 33.6, 2.0, 1.4       # design: where the neck begins, how thick it is, how far the toe reaches behind the lip
HALF = 6.5                  # design: half as wide as the hook
LIP, THICK, LOOSE = 2.6, 2.2, .6         # design: the lip it holds, the toe, and the play it needs to slide over the pads
AIR, ROOT = .15, 1.0
EYE_Y, EYE_Z = 32.3, p.TUNNEL_Z          # design: the chain's way through the hook
BLOCK = (28.7, 36.5, p.END - .8)         # design: the hook's body inside the cap: from, to, and its back

p.UP_AT, p.UP_H, p.BOSS = (18.3, 25.3), .4, 3.5       # low pads instead of studs: they click, and slide out when pulled a little
p.CONN_Y, p.EDGE_F, p.EDGE_B = 29.1, 6.0, 5.5

def use(which):
    global A, TOP, LOW
    s.WAVES, (A, TOP, LOW) = SHAPES[which]
    p.LOUD = which == 'lock'; p.A, p.TOP, p.FOOT = A, TOP, LOW - 1.5
    p.UP = o.SPLIT + o.PLATE + p.C * p.TOP + p.S * p.FACE_Z + .5
    p.front, p.back, p.cap, p.studs, p.stand = front, back, cap, pads, stand

def pads(d, x, y, z):                      # the magnets that look at the pendant, each in a low pad with sloping sides
    up = p.pair(x, y, p.UP_AT); d = join(d, both(up - p.BOSS + np.maximum(p.HOLD_Z - z, 0) * .8, between(z, p.HOLD_Z - p.UP_H, p.HOLD_Z + 1)))
    return cut(d, both(up - p.MAG_R, z - p.HOLD_Z + p.UP_H - p.MAGNET[1]))

inside = p.front
def front(x, y, z):
    d, out = inside(x, y, z), s.outline(x, y)
    if p.LOUD:
        mid = p.SP_Z + p.SPEAKER[2] / 2; d = cut(d, both(np.abs(x) - 11.3, np.abs(z - mid) - 6.3, y - p.SP_Y - 1, out + 1.8))      # a small room before the loudspeaker
    top, end = p.FACE_Z - LIP, HOOK_Y + NECK
    d = cut(d, both(np.abs(x) - HALF - AIR, between(y, HOOK_Y - SLIDE - AIR, end + AIR), top - THICK - LOOSE - z),                  # the hook comes in here ...
            both(np.abs(x) - HALF - AIR, (y - end + p.HOLD_Z + .1 - z - ROOT - .3) / 2 ** .5, HOOK_Y - y, p.FACE_Z - 1.5 - z),                      # the root of its neck
            both(np.abs(x) - HALF - AIR, between(y, HOOK_Y - SLIDE - AIR, end + TOE + AIR), between(z, top - THICK - LOOSE, top)))  # ... and slides behind the lip
    return cut(d, both(np.abs(x - 1) - 5, p.DEEP - .9 - z, -out - 1.2))      # to open it with a fingernail

plain = s.plain
def back(x, y, z): return cut(plain(x, y, z), both(np.minimum(s.under(x, y, 0), s.under(x, y, 1)), p.END - .45 - z))

def eye(x, y, z, more=0.0):                # the chain's way, wider where it comes out
    wide = np.minimum(.25 * np.maximum(np.abs(x) - 12, 0), .8) + more
    return rect(y - EYE_Y, z - EYE_Z, k.TUNNEL[0] / 2 - .1, k.TUNNEL[1] / 2, 1.8) - wide
def body(x, y, z, gap=0.0): return both(np.abs(x) - HALF - gap, between(y, BLOCK[0] - gap, BLOCK[1] + gap), z - BLOCK[2] - gap, p.pebble(x, y, z) + 1.0 - gap)
def hook(x, y, z):                         # printed on its side, so that its layers run along the pull
    d = both(body(x, y, z), p.HOLD_Z + .1 - z)
    neck = both(np.abs(x) - HALF, between(y, HOOK_Y, HOOK_Y + NECK), between(z, p.FACE_Z - LIP - LOOSE - THICK + .1, p.HOLD_Z + 1))
    toe = both(np.abs(x) - HALF, between(y, HOOK_Y, HOOK_Y + NECK + TOE), between(z, p.FACE_Z - LIP - LOOSE - THICK + .1, p.FACE_Z - LIP - LOOSE + .2))
    root = both(np.abs(x) - HALF, (y - HOOK_Y - NECK + p.HOLD_Z + .1 - z - ROOT) / 2 ** .5, HOOK_Y + 1 - y, y - BLOCK[1], z - p.HOLD_Z - 1)      # no sharp corner where the pull would break it
    return cut(join(d, neck, toe, root), eye(x, y, z))
def cap(x, y, z):                          # it only holds hook and magnets in place and completes the stone
    d = both(p.pebble(x, y, z), p.HOLD_Z - z, p.capped(x, y - SLIDE, .2))
    d = cut(pads(d, x, y, z), both(body(x, y, z, .12), z - BLOCK[2] - .12), eye(x, y, z))
    roof = EYE_Z - k.TUNNEL[1] / 2 + .9
    return cut(d, both((np.abs(y - EYE_Y) - 2.93 + roof - z) / 2 ** .5, z - roof - 1, 16.2 - np.abs(x)))

def either(x, y):                          # the stand holds both versions
    mine, d = s.WAVES, []
    for waves, _ in SHAPES.values(): s.WAVES = waves; d.append(s.outline(x, y))
    s.WAVES = mine; return np.minimum(*d)
plain_stand = p.stand
def stand(x, b, u):
    p.outline = either; d = plain_stand(x, b, u); p.outline = s.outline; return d

def trial(x, y, z): return both(front(x, y, z), 15.8 - y, between(z, 4.4, 15))      # the pendant's top alone, to try the lock in half an hour
A, TOP, LOW = SHAPES['lock'][1]
PARTS = lambda n: {
    n + '_front': (front, (-A, LOW, -p.w.LIP), (A, TOP, p.DEEP), .29, m.KEEP),
    n + '_back': (back, (-A, LOW, p.DEEP - 4), (A, 27, p.END), .22, m.FLIP),
    n + '_cap': (cap, (-A, 16, p.HOLD_Z - p.UP_H), (A, TOP, p.END), .22, m.FLIP),
    n + '_keys': (p.keys_to_try, (-37, -27, 5), (21, 27, 10.5), .17, m.KEEP),
    **({'lock_hook': (hook, (-HALF, BLOCK[0], 5), (HALF, HOOK_Y + 4, BLOCK[2]), .13, [[0, 0, 1], [0, 1, 0], [-1, 0, 0]]),
        'lock_trial': (trial, (-A, 15.8, 4.4), (A, TOP, 15), .21, m.KEEP),
        'lock_stand': (stand, (-o.BOX[0], o.BOX[1], o.SPLIT), (o.BOX[0], o.BOX[2], 68), .32, m.KEEP)} if n == 'lock' else {}),
}

NOT = {'lock': ('in cap', 'chain'), 'quiet': ('in cap', 'chain', 'speaker')}      # tests of pebble.py that have no meaning here
def lock_fits():                           # what the lock is for: how it goes in, and that it holds
    whole = lambda *a: join(front(*a), back(*a)); mine = lambda *a: join(cap(*a), hook(*a))
    pts = np.concatenate([o.skin(hook, (-HALF, BLOCK[0], 5), (HALF, HOOK_Y + 4, BLOCK[2]), .11), o.skin(cap, (-A, 16, p.HOLD_Z - p.UP_H), (A, TOP, p.END), .22)], 1)
    at = lambda y, z: whole(pts[0], pts[1] + y, pts[2] + z).min()
    print('The lock, smallest distance in mm (below 0 = it cannot be there):')
    print('  locked', f'{at(0, 0):.2f}', '| put on: ' + ' '.join(f'{at(-SLIDE, z):.2f}' for z in (12, 9, 6, 3, 1, .22)), '| slides: ' + ' '.join(f'{at(-y, .22):.2f}' for y in (1.6, 1.2, .8, .4, 0)))
    print('  held: pulled off', f'{at(0, .8):.2f}', 'dragged down', f'{at(.4, 0):.2f}', 'pushed up without pulling', f'{at(-.8, -.15):.2f}', 'to the sides', f'{at(0, 0):.2f}', f'{whole(pts[0] + .4, pts[1], pts[2]).min():.2f}')
    ring = np.arange(60) / 9.55; n = 47
    print('  chain with a 3.8 mm ring', f'{mine(np.repeat(np.linspace(-23, 23, n), 60), np.tile(EYE_Y + 1.9 * np.cos(ring), n), np.tile(EYE_Z + 1.9 * np.sin(ring), n)).min():.2f}', 'hook in cap', f'{both(hook(*pts), cap(*pts)).min():.2f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    p.letters(); s.under(np.zeros(1), np.zeros(1), 0); s.under(np.zeros(1), np.zeros(1), 1)
    for which in SHAPES:
        if sys.argv[1:] and not any(w in n for w in sys.argv[1:] for n in PARTS(which)): continue
        use(which); parts = PARTS(which); m.PARTS.update(parts); print('=====', which, flush=True)
        with get_context('fork').Pool(8) as pool:
            after = [pool.apply_async(p.fits, (NOT[which],)), pool.apply_async(lock_fits)]
            for line in pool.imap(m.build, [n for n in parts if not sys.argv[1:] or any(w in n for w in sys.argv[1:])]): print(line, flush=True)
            for a in after: a.get()
