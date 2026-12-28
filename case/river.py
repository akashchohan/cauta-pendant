#!/usr/bin/env python3
"""The river stone: one front, one back, for the neck and for the upper arm. A wide band goes through the back's own two edges, so nothing is added and nothing changed over.

    python3 river.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

The battery stands upright behind the board, down between the sockets and the brass posts, as its author laid it there: 17.2 to 17.4 mm from the glass
to its back. No loudspeaker. The back is held by three countersunk screws in the board's own brass posts, no plastic lock: M2 x 10 beside the battery, M2 x 6 between the sockets.
The board's two buttons look to the lower corners, so the keys are plain sliders that go straight to them; they drop in after the board.
Both halves meet in the middle, so nothing stands out of either and both print with their seen side up.
Same axes as in smooth.py: x and y seen from behind, the USB port up, z from the glass to the skin. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
import drop as d
from drop import S, plug, turn, POSTS
from make import both, cut, join, hyp, between, rect
from smooth import edge

LIP, WALL, SEAM = d.LIP, 1.6, 9.4
IN = 17.95                               # the battery's back, measured 17.4, and a little room: it may swell
END = 19.3                               # design: the back
TOP, LOW, HALF, N = 33.4, -28.6, 27.4, 3.3          # design: the outline, an egg between an oval and a square
A = 28.9
EYE_Y, EYE_Z = 27.75, 2.55               # design: the chain's way: before the USB port, above the glass
AXIS, KEY_Z = np.radians(304), (2.9, 9.2)            # where the board's buttons look
TIPS = (23.0, 22.2)                      # design: how near to the middle the keys' fingers begin: no dot, one dot. Both can go 1.8 further
OUT = 1.1                                # design: so far the caps stand out
CELL = ((-1.65, .55), (29.1, 44.0), (9.4, 17.4))     # the author's battery: 29 x 41 x 8 by hand, 30.5 x 44 x 9.4 at most by its maker
HEAD, HEAD_LEFT = 19.15, 14.45           # design: where the screws' heads end; the left one lies below the band
BAND, BAND_Y = 36.4, -3.0                # design: the way for a band of 38 mm: elastic, it lies a little closer
MOUTH, DEPTH, OUTWARD, HIGH = (16.6, 21.0), 14.5, .3, 2.6             # design: between these the band dives from the skin to its floor, beside the battery and above the sockets, then out at the side
SENSOR, SENSOR_AT, LOOK = (18.8, 13.8), (0.0, 23.3), (7.6, 5.4)      # MAX30102, its board 18 x 13, pins cut off
BUMP, CHIP = 2.8, 20.4                             # so far from the glass its board's front lies; the chip on it is 1.55 mm high
DEEP = .65
PINS, PIN = ((21.0, 16.2), (-21.0, 16.2)), (.98, 3.3)      # design: two bits of filament, 1.75 mm, keep the halves in line
LINES = (('Cauta Labs', 28.5, 2.2, 1, .15, 10), ('Founder', 21.0, -13.7, 2, .13, 12), ('Akash Chohan', 28.0, -21.2, 3, .13, 10))
MID_Y, B = (TOP + LOW) / 2, (TOP - LOW) / 2

def line(x, y):                          # distance to the outline, near it nearly exact
    v = (y - MID_Y) / B; a = HALF * (1 - .075 * v); u = np.abs(x) / a; k = (np.maximum(u, 1e-6) ** N + np.maximum(np.abs(v), 1e-6) ** N) ** (1 / N)
    return (k - 1) / np.sqrt(((u / k) ** (N - 1) / a) ** 2 + ((np.abs(v) / k) ** (N - 1) / B) ** 2)
def body(x, y, z, l=None):               # in front and behind it curves away all round
    l = line(x, y) if l is None else l; return np.maximum(edge(l, -LIP - z, 3.0, 8.0, 2.6, 0), edge(l, z - END, 4.2, 4.6, 2.4, 0))
def polar(x, y): X = np.abs(x); return X * np.cos(AXIS) + y * np.sin(AXIS), -X * np.sin(AXIS) + y * np.cos(AXIS)
q = np.linspace(22, 36, 1401); RIM = float(np.interp(0, line(q * np.cos(AXIS), q * np.sin(AXIS)), q))       # the outline where the keys are
def eye(x, y, z): return rect(y - EYE_Y, z - EYE_Z - 1.3 * np.clip((np.abs(x) - 7) / 6, 0, 1), 2.2, 2.1, 1.8)     # at its ends further back, where the front curves away
def cell(x, y, more=0.0): return rect(x - CELL[0][0], y - CELL[0][1], CELL[1][0] / 2 + more, CELL[1][1] / 2 + more, 1.5 + more)
def words(x, y, n):
    text, wide, at, f, bold, apart = LINES[n]; return p.written(x, y, at, text, wide, apart=apart, kept=p.LETTERS.with_name(f'letters_river_{f}.npz')) - bold
def moon(x, y): u, v, r = x, y - 17.2, 5.2; return cut(hyp(u, v) - r, hyp(u + .195 * r, v - .208 * r) - .63 * r)      # Cauta's eclipse
def screw(x, y, z, at, head):            # its hole, and its head
    r = hyp(x - at[0], y - at[1]); return join(both(r - 1.1, 9 - z), both(r - 2.05 + np.maximum(head - z, 0), head - 1.3 - z))

def dowels(x, y, z): return both(np.min([hyp(x - g, y - h) for g, h in PINS], 0) - PIN[0], np.abs(z - SEAM) - PIN[1])

def key(x, y, z, tip=TIPS[0], dots=0):   # cap, a shoulder that stays inside, and a finger to the board's button
    a, e = polar(x, y); l = line(x, y); high = between(z, *KEY_Z)
    cap = m.round_both(m.round_both(a - RIM - OUT, np.abs(e) - 3.5, .9), between(z, 4.5, KEY_Z[1] - .0), .01); cap = both(cap, a - RIM - OUT + .5 * np.maximum(5.4 - z, 0), 25.2 - a)
    foot = both(np.abs(e) - 5.3, l + WALL + .2, 25.0 - a, high); finger = both(np.abs(e) - 1.4, between(a, tip, 26), between(z, 7.95, KEY_Z[1]))
    out = join(cap, foot, finger)
    for k in range(dots): out = cut(out, both(hyp(a - RIM + 2.2 - 2 * k, e) - .6, KEY_Z[1] - .5 - z))
    return out

def front(x, y, z):
    r, l, X = hyp(x, y), line(x, y), np.abs(x); b = body(x, y, z, l); a, e = polar(x, y); f = both(b, z - SEAM)
    inner = both(np.maximum(l, b) + WALL, np.where(y > 13, r - p.ROOM, -9.), 1.2 - z); at_key = both(np.abs(e) - 7.0, 24.9 - a)
    inner = cut(inner, both(at_key, z - KEY_Z[0] + .12), both(at_key, np.abs(np.abs(e) - 6.3) - .65))            # what the keys slide on and between
    f = cut(f, both(cell(x, y, 1.2), 9.0 - z), inner, both(r - p.ROOM, between(z, 0, SEAM + 1)), both(r - p.w.LIP_R - np.maximum(-z, 0), z - .1), both(np.abs(e) - 3.8, 4.2 - z, 25 - a))
    for v in (120, 54):                                                                                                      # the microphones
        q1, w = m.turned(x, y, v); f = cut(f, both(np.abs(w) - 4.2, between(z, 7.0, 10.4), 23 - q1, l + 1.0))
        for s in (-7, 0, 7): q1, w = m.turned(x, y, v + s); f = cut(f, np.maximum(hyp(w, z - 7.6) - .75, 23 - q1))
    return cut(m.round_both(f, -eye(x, y, z), .7), both(plug(x, z), 20 - y), dowels(x, y, z))          # a soft rim: the chain rubs there
def low(x):                              # what the band lies on
    X = np.abs(x); t = np.clip((X - MOUTH[0]) / (MOUTH[1] - MOUTH[0]), 0, 1); return END + .01 - (END - DEPTH) * t * t * (3 - 2 * t) - OUTWARD * np.maximum(X - MOUTH[1], 0)
def over(x, y): return low(np.maximum(np.abs(x) - 1.5, 0)) + HIGH - .9 * np.clip((np.abs(y - BAND_Y) - BAND / 2 + 4.5) / 4, 0, 1)      # and what is above it: the bar, thicker at its ends
def way(x, y, z): return both(np.abs(y - BAND_Y) - BAND / 2, (low(x) - z) / np.where(np.abs(np.abs(x) - 18.8) < 2, 1.7, 1.05), z - over(x, y), MOUTH[0] - np.abs(x))
def shell(x, y, z, l, b):
    r = hyp(x, y); a, e = polar(x, y); inside = l + WALL + .15; f = both(b, SEAM + .02 - z)
    roof = z - np.where(np.abs(y - BAND_Y) < BAND / 2 + 1.2, np.minimum(IN, low(x) - 1.05), IN); room = both(l + WALL, b + 1.35, roof, np.where(y > 13, r - p.ROOM, -9.)); f = cut(f, np.minimum(room, both(cell(x, y, 1.2), z - IN)))
    hold = both(np.abs(e) - 5.2, inside, between(z, SEAM + .02, IN + .2), 25.6 - a, -cell(x, y, 1.3))
    stop = both(np.abs(np.abs(x + 1.5) - 7) - 2, between(y, -26.5, -22.4), inside, between(z, SEAM + .1, IN + .2))                 # the battery cannot slide down
    posts = np.min([hyp(x - g, y - h) for g, h in POSTS], 0); post = both(np.where(x > 0, both(posts - 2.5, 12.9 - x), posts - 2.5), between(z, 11.25, IN + .2))
    return join(f, both(join(hold, stop), b + .1), post)
def holes(x, y, z): return join(*(screw(x, y, z, at, HEAD_LEFT if at[0] < 0 else HEAD) for at in POSTS))
def back(x, y, z):
    l = line(x, y); b = body(x, y, z, l); f = shell(x, y, z, l, b); f = cut(f, both(plug(x, z), 20 - y), dowels(x, y, z), holes(x, y, z)); f = m.round_both(f, -way(x, y, z), .5)      # soft where the band rubs
    return cut(f, both(np.min([words(x, y, n) for n in range(3)] + [moon(x, y)], 0), -DEEP - b, 17 - z))
def sensor(x, y, more=0.0): return rect(x - SENSOR_AT[0], y - SENSOR_AT[1], SENSOR[0] / 2 + more, SENSOR[1] / 2 + more, .6)
def look(x, y, more=0.0): return rect(x - SENSOR_AT[0], y - SENSOR_AT[1], LOOK[0] / 2 + more, LOOK[1] / 2 + more, .8)
def back_pulse(x, y, z):                 # the same with the pulse sensor above the band: a soft bump, as high as the band is thick, or it would not touch the skin
    l = line(x, y); b = body(x, y, z, l); f = shell(x, y, z, l, b); u, v = x - SENSOR_AT[0], y - SENSOR_AT[1] + .1
    f = join(f, both(m.round_both(rect(u, v, 13.0, 8.7, 6), z - END - BUMP, 2.4), IN - z)); f = cut(f, both(plug(x, z), 20 - y), dowels(x, y, z), holes(x, y, z)); f = m.round_both(f, -way(x, y, z), .5)
    return cut(f, both(sensor(x, y), z - CHIP, IN - .3 - z), look(x, y) - .8 * np.maximum(z - END - BUMP + .7, 0) + 99. * (z < CHIP - .1), both(np.min([words(x, y, n) for n in range(3)], 0), -DEEP - b, 17 - z))
def keys(x, y, z):                       # two pairs, side by side, each with one for the left and one for the right
    c = (RIM * np.cos(AXIS), RIM * np.sin(AXIS)); out = np.full(np.broadcast(x, y, z).shape, 99.)
    for n, tip in enumerate(TIPS):
        for i in (-1, 1):
            u, v = x - i * 9, y + 20 * n; a, e = polar(c[0], c[1]); X, Y = (a - 3.0 + v) * np.cos(AXIS) - i * u * np.sin(AXIS), (a - 3.0 + v) * np.sin(AXIS) + i * u * np.cos(AXIS)
            out = np.minimum(out, np.where(both(np.abs(u) - 8, np.abs(v) - 9.5) < 0, key(np.abs(X), Y, z, tip, n), 99.))
    return out

box_ = (-A, LOW - .4, -LIP), (A, TOP + .4, SEAM)
PARTS = {
    'river_front': (front, *box_, .28, m.FLIP), 'river_back': (back, (-A, LOW - .4, SEAM), (A, TOP + .4, END), .24, m.KEEP),
    'river_back_pulse': (back_pulse, (-A, LOW - .4, SEAM), (A, TOP + .4, END + BUMP), .24, m.KEEP),
    'river_keys': (keys, (-18, -31, KEY_Z[0]), (18, 11, KEY_Z[1]), .15, m.FLIP),
}
def fits():
    disc, box, T = m.disc, m.points, turn; print(f'{2 * HALF * 1.0:.1f} x {TOP - LOW:.1f} x {LIP + END:.1f}, with the pulse sensor {LIP + END + BUMP:.1f}. Smallest distance in mm (below 0 = collision):')
    (cx, cy), (w, h), (z0, z1) = CELL; big = 0; bat = np.array(box(cx - w / 2, cx + w / 2, cy - h / 2, cy + h / 2, z0, z1)); bat = bat[:, cell(*bat[:2]) <= .01]
    big = np.array(box(-17.4, 13.0, -21.6, 22.6, 11.3, 17.4)); big = big[:, rect(big[0] + 2.2, big[1] - .5, 15.2, 22.1, 1.5) <= .01]
    board = {k: np.array(v) for k, v in {'glass': disc(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': disc(0, 0, 23, 1.2, d.PCB), 'USB port': T(box(16.27, 23.8, -4.8, 4.8, d.PCB, d.USB)), '8-pin socket': T(box(-10.45, 10.45, -19.9, -17.45, d.PCB, d.SOCKET)),
        'sockets and plugs': np.concatenate([T(box(-10.35, -2.65, 15.9, 20.15, d.PCB, d.SOCKET)), T(box(2.95, 10.65, 15.9, 20.15, d.PCB, d.SOCKET))], 1), 'brass posts': np.concatenate([disc(a, b, 1.8, d.PCB, d.POST) for a, b in POSTS], 1),
        'buttons of the board': np.concatenate([T(box(-19.5, -14.7, 8.8, 13.8, d.PCB, d.SWITCH)), T(box(-19.5, -14.7, -13.8, -8.8, d.PCB, d.SWITCH))], 1), 'USB plug': box(-6.2, 6.2, 24.2, 40, 6.1, 12.45), 'battery': bat, 'battery at its largest': big,
        'wire beside the sockets': box(-23.6, -20.4, 3, 10.4, 8, 12.3), 'sensor': box(-9.0, 9.0, 16.8, 29.8, 18.4, 20.3), 'chain, a ring of 3.8': np.concatenate([np.array([np.full(60, x), EYE_Y + 1.9 * np.cos(np.arange(60) / 9.55), EYE_Z + 1.3 * np.clip((abs(x) - 7) / 6, 0, 1) + 1.9 * np.sin(np.arange(60) / 9.55)]) for x in range(-20, 21, 2)], 1),
        'screws': np.concatenate([disc(a, b, 1.0, 9.2, 13 if a < 0 else 17) for a, b in POSTS], 1)}.items()}
    parts = {'front': front, 'back': back, 'pulse': back_pulse, 'keys': key}
    for n, v in board.items(): print(f'  {n:26s}', '  '.join(f'{k} {f(*v).min():6.2f}' for k, f in parts.items()), f'  battery {np.maximum(cell(*v[:2]), np.maximum(CELL[2][0] - v[2], v[2] - CELL[2][1])).min():.2f}' if n[:7] != 'battery' else '')
    k = o.skin(key, (12, -33, 2.5), (28, -14, 9.6), .2); back_, frm = lambda *v: np.minimum(back(*v), back_pulse(*v)), 0
    for t in (-1.8, -1, -.5, 0, .1):
        X, Y = k[0] + t * np.cos(AXIS), k[1] + t * np.sin(AXIS); print(f'  key moved {t:4.1f}: finger {TIPS[0] + t:.1f}, cap out {OUT + t:.1f}, front {front(X, Y, k[2]).min():.2f}, backs {back_(X, Y, k[2]).min():.2f}, board {both(hyp(X, Y) - 23, k[2] - d.PCB).min():.2f}')
    print('  a key cannot fall out: moved 1 mm out', round(float(front(k[0] + np.cos(AXIS), k[1] + np.sin(AXIS), k[2]).min()), 2))
    for n, f in (('back', back), ('pulse', back_pulse)): v = f(*big); print(f'  {n}: the largest battery touches at {big[:, v.argmin()].round(1).tolist()} by {-v.min():.2f}')
    for n, f, e in (('back', back, END), ('pulse', back_pulse, END + BUMP)): sk = o.skin(f, (-A, LOW, SEAM - .3), (A, TOP, e), .35); v = front(*sk); print(f'  {n} into the front {v.min():.2f} at {sk[:, v.argmin()].round(1).tolist()}')
    for y in (BAND_Y - BAND / 2 + .7, -12, -2.5, 0, 6, BAND_Y + BAND / 2 - .7):
        for i, side in ((-1, 'left'), (1, 'right')):
            X = np.linspace(MOUTH[0], 28.5, 600); Z = np.linspace(9.5, 20, 800); d1, d2 = X[1] - X[0], Z[1] - Z[0]; g = back(i * X[:, None], y, Z[None]) < 0; g &= Z[None] > over(X[:, None], y) - .3; a = g.sum() * d1 * d2
            z = np.broadcast_to(Z, g.shape)[g]; J = ((z - z.mean()) ** 2).sum() * d1 * d2; w = J / max(z.max() - z.mean(), z.mean() - z.min()); fl = back(i * X[:, None], y, Z[None]) < 0; fl &= (Z[None] < low(X[:, None]) + .1) & (Z[None] > low(X[:, None]) - 2.5)
            print(f'  bar {side:5s} at y {y:6.1f}: {g.any(1).sum() * d1:.1f} wide, thickest {g.sum(1).max() * d2:.1f}, {a:.1f} mm2, 50 N in its middle bend it with {50 * BAND / 8 / w:.0f} N/mm2; floor below the band, thinnest {fl.sum(1)[(X > 17.5) & (X < 25)].min() * d2:.2f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    for n in range(3): words(np.zeros(1), np.zeros(1), n)
    m.DETAIL = .015; m.PARTS.update(PARTS); wanted = sys.argv[1:]
    with get_context('fork').Pool(5) as pool:
        after = pool.apply_async(fits) if not wanted or 'fits' in wanted else None
        for line_ in pool.imap(m.build, [n for n in PARTS if not wanted or any(w in n for w in wanted)]): print(line_, flush=True)
        if after: after.get()
