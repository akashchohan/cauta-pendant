"""Two buttons that spring back. Each is one piece: a cap to press, a thin blade that bends, a nub that reaches the board's own button.
It slides in from behind once the board is in. Its foot sits fast; its tip lies behind the wall, so it cannot come out, and after TRAVEL it
meets the wall inside, so it cannot sink in. The blade is bent a little outwards: with the spring of the board's own button it pushes the cap back, and nothing rubs or tilts.
The loose keys of pebble.py had neither spring nor stop: they slid in and stayed there. The other cases keep the loose keys, now with a stop. Used by small.py and thin.py.

Lengths along u (outwards from the pendant's middle), w (across), v (from the glass to the wearer)."""
import numpy as np
import make as m
import pebble as p
from make import both, cut, join, between, hyp

HALF, SKIN = 3.0, .85               # design: half as wide as the cap; the blade is two lines of the printer thick
AT = (27.1, 28.1)                    # design: its inner face at rest, for each button: the battery's lower corner reaches further out than its upper one
TRAVEL, BEND, AIR = .6, .3, .15      # design: so far it goes in; so far it is bent outwards before it is put in; room to slide
FOOT, TIP, LEAF = 17.6, (4.7, 9.6), 1.5       # design: the foot begins; the tip from, to; the blade reaches from one side to here
LENGTHS = p.NUBS                     # four nubs to try, as before
OPEN = .7                            # design: between the blade and the cover outside it
OUT = lambda U: U + SKIN + AIR       # the wall that keeps it in

def room(x, y, z):                         # what is taken away from the front
    d = np.full(np.broadcast(x, y, z).shape, 99.)
    for a, U in zip(m.BTN_ANGLE, AT):
        u, w = m.turned(x, y, a); wide = np.abs(w) - HALF - AIR
        d = join(d, both(wide, U - TRAVEL - .05 - u, 5.9 - z), both(wide, between(u, U - TRAVEL - .05, OUT(U)), TIP[0] - AIR - z, z - 7),
                 both(between(w, -HALF - .2, 1.8), between(u, 22, U), 6.95 - z), both(between(w, 2, HALF + 1.35), between(u, U - .25, OUT(U)), FOOT - .2 - z))
    return d

def one(n, u, w, v, surface, long, marks, pressed=0.0):
    """surface: the pendant's outside there, below 0 inside. pressed: how far the tip is bent in from where it was printed."""
    U = AT[n]
    u = u + (pressed - BEND) * np.clip((FOOT - v) / (FOOT - 8.3), 0, 1.35)
    d = both(np.abs(w) - HALF, between(u, U, U + SKIN), between(v, *TIP))                                       # the tip: it meets the walls
    d = join(d, both(between(w, -HALF, LEAF), between(u, U, U + SKIN), between(v, TIP[1] - .5, FOOT + .5)))     # the blade
    d = join(d, both(m.round_both(surface - p.PROUD, np.abs(v - 7.8) - 1.75, .8), np.abs(w) - HALF, U - u))     # the cap
    d = join(d, both(between(w, -HALF, 1.5), between(u, long - AIR, U + .3), between(v, *p.NUB)))               # the nub
    end = p.DEEP - .25
    foot = both(np.abs(w) - HALF, U - TRAVEL + .02 - u, surface + .05, between(v, FOOT, end))
    skin = both(np.abs(w) - HALF, U + SKIN + OPEN - u, surface + .05, between(v, 10.15, end))                     # closes the gap that is seen from outside
    d = join(d, foot, skin, both(between(w, 2.5, HALF + 1.2), between(u, U - .15, OUT(U) - .08), between(v, FOOT, end)))
    for i in range(marks): d = cut(d, both(np.abs(w + 2.1 - 1.3 * i) - .35, end - .6 - v))                      # one to four lines: how long its nub is
    if not n: d = join(d, both(hyp(w, v - 7.8) - .8, surface - p.PROUD - .35, U + 1 - u))
    return d
def worn(x, y, z, long=LENGTHS[0], pressed=BEND - AIR):       # both, where they sit
    return join(*(one(n, *m.turned(x, y, a), z, p.outline(x, y), long, 0, pressed) for n, a in enumerate(m.BTN_ANGLE)))
STEP, ROW = 14.0, 20.0
def printed(X, Y, Z):                      # eight of them, lying on their side: so the layers run along the blade
    d = np.full(np.broadcast(X, Y, Z).shape, 99.); w = Z - HALF
    for n, a in enumerate(m.BTN_ANGLE):
        for i, long in enumerate(LENGTHS):
            u, v = X - STEP * i * 1.0 + 26.0, Y - ROW * n; t = np.radians(a); x, y = u * np.cos(t) - w * np.sin(t), u * np.sin(t) + w * np.cos(t)
            d = join(d, np.maximum(one(n, u, w, v, p.outline(x, y), long, i + 1), np.maximum(20.5 - u, u - 35)))
    return d
PART = (printed, (-6, 4, 0), (STEP * 3 + 9.5, ROW + 23, 2 * HALF + 1.4), .15, m.KEEP)

def fits(front, back, battery):
    """Smallest distances in mm, below 0 it collides."""
    import dock as o
    lo, hi = (-34, -24, 4), (-15, 24, p.DEEP); at = lambda pressed: o.skin(lambda x, y, z: worn(x, y, z, LENGTHS[-1], pressed), lo, hi, .2)
    rest, down = at(BEND - AIR + .02), at(BEND - AIR + TRAVEL - .1)
    slide = min(front(rest[0], rest[1], rest[2] + d).min() for d in (.6, 2, 4, 6, 9, 12, 15))
    print(f'  buttons: at rest {front(*rest).min():.2f}, pressed {front(*down).min():.2f}, on their way in {slide:.2f}, against the back {back(*rest).min():.2f}, against the tray {p.tray(*rest).min():.2f}')
    far = at(BEND - AIR + TRAVEL + .35); out = at(BEND - AIR - .5)
    print(f'  they stop: pushed too far {front(*far).min():.2f}, pulled out {front(*out).min():.2f} (both must be below 0); battery against a pressed one {worn(*battery, LENGTHS[-1], BEND - AIR + TRAVEL).min():.2f}')
