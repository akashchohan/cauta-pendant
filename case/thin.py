#!/usr/bin/env python3
"""The slimmest one: no loudspeaker, a thin battery (503040: 5 x 30 x 40 mm), no magnets. The chain itself keeps it shut.

    python3 thin.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

The back hangs on two hooks below. Above it has a tab with a hole, and the chain goes through front and tab: while it is on the chain,
the back cannot come off. The battery's own plug (MX1.25, two pins) goes straight into BAT: there is no room for a pair of plugs between.
The voice comes from the earphones of the iPhone. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import necklace as k
import dock as o
import blades
import pebble as p
import small as w
import stone as s
from make import both, cut, join, hyp, between, rect

BAT, SWELL = (42.0, 30.5, 5.2), .5       # design: a 503040 with its small circuit; MEASURE yours. Never squeezed
WAVES = (28.618, -.568, .889, -1.191, -.031, -.022, -1.106, .208, -.016, .195, .358, -.485, -.094, -.039, .073)       # searched by the computer, see stone.py
A, TOP, LOW = 27.9, 34.0, -27.4
EYE_Y, EYE_Z = 28.0, 10.4                # design: the chain's way, above the glass and near the middle of the thickness
TAB, GAP = 6.0, .15                      # design: half as wide as the tab; room around it
BAR = EYE_Z - k.TUNNEL[1] / 2 - 1.9      # the tab begins here: this bar lies behind the chain, so the back cannot be pulled off
CLICK = (.27, 14.2)                      # design: two small ridges on the tab, how high and where. They stop rattling; the chain does the holding
NAIL = (TAB + GAP, 9.4, 2.4)             # design: two pockets beside the tab, for fingernails

def use():
    s.WAVES = WAVES; p.q.BAT, p.q.MID, p.q.POCKET = BAT, 0.0, (BAT[0] / 2 + .8, BAT[1] / 2 + .6)
    p.LOUD, p.PINS, p.LOOSE, p.HUNG, p.HOOKS, p.HANGS = False, False, False, -1, (254, 286), 25.9
    p.DOWN_AT = (900.0, 900.0)           # no magnets
    p.EDGE_F, p.EDGE_B, w.EDGE, w.SOFT = 3.0, 4.5, 4.5, 6.0
    p.DEEP = p.TRAY[1] + .1 + BAT[2] + SWELL; p.END = p.DEEP + 1.4
    p.A, p.TOP, p.FOOT = A, TOP, LOW - 1.5
    p.pebble, p.front, p.back, p.tray = w.pebble, front, back, tray
    blades.AT, blades.FOOT, blades.OPEN = (26.6, 26.6), 15.7, .4

def eye(x, y, z): return rect(y - EYE_Y, z - EYE_Z, k.TUNNEL[0] / 2 - .1, k.TUNNEL[1] / 2, 1.8) - np.minimum(.25 * np.maximum(np.abs(x) - 7, 0), .8)
def ridge(x, y, z, more=0.0): return both(np.abs(x) - TAB - CLICK[0] - more + np.abs(z - CLICK[1]) * .7, np.abs(z - CLICK[1]) - .4 - more, np.abs(y - 29.6) - 1.5 - more)
inside, whole_back, plain_tray = s.inside, s.plain, p.tray       # pebble.py's own, without the stone's words and notch
def front(x, y, z):
    keep = p.capped; p.capped = lambda x, y, by=0.0: np.full(np.broadcast(x, y).shape, 99.); d = inside(x, y, z); p.capped = keep
    d = join(d, both(w.pebble(x, y, z), np.where(z > p.DEEP - .05, p.capped(x, y, .25), p.capped(x, y)), p.DEEP - .5 - z))      # above the lid the front goes all the way
    d = cut(d, both(np.abs(x) - TAB - GAP, BAR - GAP - z, 23.8 - y), ridge(x, y, z, .1))                                     # the tab's place
    d = cut(d, both(between(np.abs(x), NAIL[0] - .5, NAIL[1]), 26.0 - y, p.END - NAIL[2] - z))
    return cut(d, eye(x, y, z), blades.room(x, y, z))
def under(x, y, n): return p.written(x, y, *((-7.5, 'Founded by', 25.0), (-14.6, 'Akash Chohan', 35.0))[n], apart=12, kept=p.LETTERS.with_name(f'letters_{n + 3}.npz'))
def back(x, y, z):
    d = whole_back(x, y, z)
    tab = both(np.abs(x) - TAB, BAR - z, 24.85 - y, w.pebble(x, y, z)); tab = cut(tab, both(TAB - 1.1 - np.abs(x), between(z, p.END - NAIL[2] - .2, p.END - 1.2), 26 - y))      # a groove at its sides, to lift it
    d = join(d, tab, both(np.abs(x) - TAB, p.DEEP + .02 - z, 24.5 - y, w.pebble(x, y, z)), ridge(x, y, z))
    return cut(d, eye(x, y, z), both(np.minimum(under(x, y, 0), under(x, y, 1)), p.END - .45 - z))
def tray(x, y, z):                         # as in pebble.py, but its lower walls leave the hooks alone
    r = hyp(x, y); a = np.degrees(np.arctan2(y, np.abs(x))); d = np.maximum(plain_tray(x, y, z), z - p.TRAY[1])
    return join(d, both(between(r, 22.95, p.ROOM - .3), np.minimum(np.abs(a - 52.5) - 7.5, np.abs(a + 54) - 6) * .4, between(z, p.TRAY[0], p.DEEP - .3)))

use()
PARTS = {
    'thin_front': (front, (-A, LOW, -p.w.LIP), (A, TOP, p.END), .27, m.KEEP),
    'thin_back': (back, (-A, LOW, BAR), (A, TOP, p.END), .22, m.FLIP),
    'thin_keys': blades.PART,
    'thin_tray': (tray, (-26, -26, p.TRAY[0]), (26, 26, p.DEEP), .265, m.KEEP),
}
NOT = ('in cap', 'cap against', 'chain', 'dock', 'taken off', 'stand', 'connector', 'magnets', 'battery against speaker', 'battery plug pair', 'keys', 'strips', 'speaker', 'swings')
def fits():
    p.fits(NOT)
    blades.fits(front, back, m.points(-BAT[0] / 2, BAT[0] / 2, -BAT[1] / 2, BAT[1] / 2, p.TRAY[1] + .1, p.TRAY[1] + .1 + BAT[2]))
    pts = o.skin(back, (-A, LOW, BAR), (A, TOP, p.END), .22)
    def at(deg, up=0.0):                 # the back, turned open around its hooks, or lifted
        t = np.radians(deg); y, z = pts[1] + 25.5, pts[2] - p.DEEP; return front(pts[0], -25.5 + y * np.cos(t) - z * np.sin(t), p.DEEP + y * np.sin(t) + z * np.cos(t) + up)
    print('  back shut', f'{at(0).min():.2f}', '| swings open:', ' '.join(f'{g} deg {at(g).min():.2f}' for g in (1, 2, 4, 8, 12)), '| straight up at once', f'{at(0, 1).min():.2f} (below 0: the hooks hold)')
    n = 47; ring = np.arange(60) / 9.55; x, y, z = np.repeat(np.linspace(-23, 23, n), 60), np.tile(EYE_Y + 1.9 * np.cos(ring), n), np.tile(EYE_Z + 1.9 * np.sin(ring), n)
    print(f'  chain with a 3.8 mm ring: front {front(x, y, z).min():.2f}, back {back(x, y, z).min():.2f}; the glass is {EYE_Y - k.TUNNEL[0] / 2 - m.GLASS_R:.2f} below its way')
    up = np.linspace(EYE_Y, TOP + 1, 200); hold = lambda x0, z0: min(((join(front(np.full_like(up, a), up, np.full_like(up, b)), back(np.full_like(up, a), up, np.full_like(up, b))) < 0).sum() for a in x0 if not 5.9 < abs(a) < 6.4 for b in z0)) * (up[1] - up[0])
    print(f'  plastic above the chain {hold(np.arange(-8, 8.1, .5), np.arange(EYE_Z - 2, EYE_Z + 2.1, .5)):.2f}; the bar behind it 1.9 thick; the back can lift {k.TUNNEL[1] - 2.4:.1f} with a 2.4 mm chain')

if __name__ == '__main__':
    from multiprocessing import get_context
    p.letters(); under(np.zeros(1), np.zeros(1), 0); under(np.zeros(1), np.zeros(1), 1); m.PARTS.update(PARTS)
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, [n for n in PARTS if not sys.argv[1:] or any(w_ in n for w_ in sys.argv[1:])]): print(line, flush=True)
        after.get()
