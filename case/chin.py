#!/usr/bin/env python3
"""The loudspeaker behind the board, the 1100 mAh battery below the screen, the chain through the top. An idea of its owner.

    python3 chin.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

Waveshare gives two depths for this board: 6.90 mm from the glass to the back of the circuit board on the shop page, 7.65 in the drawing and
3D model of August 2026. This case takes both. Only the holder differs: chin_holder_1 (one line on it) for 6.90, chin_holder_2 for 7.65. The heights of
all parts on the board come from that 3D model. The back is held as in thin.py: two hooks below, and a tab above through which the chain goes.
Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import necklace as k
import dock as o
import blades
import pebble as p
import small as w
import stone as s
import thin as t
from make import both, cut, join, hyp, between, rect

DEPTHS = (6.90, 7.65)                    # published, both: which one is yours? From the glass to the end of the brass posts it is 10.4 or 11.15
SOCKET, USB_H, HIGH = 5.8, 3.25, 1.3     # Waveshare's 3D model: how far the sockets, the USB port, and the highest part below the loudspeaker stand up from the board
BAT, BAT_Y, BAT_Z = (44.0, 30.5, 9.4), (-51.1, -20.6), 7.9          # the 1100 mAh battery, across; its upper edge lies behind the board's lower edge, where there are only flat pads
DEEP = 17.8                              # design: .5 mm for the battery to swell
SP, SP_AT = p.SPEAKER, (-1.0, 1.5, 9.7)  # across, thick, high; its middle and where it begins. It looks to the back, its sound leaves at both sides
R, SOFT, WALL = 6.0, 10.0, 1.2           # design: how round the outline is around the glass, and around the battery's corners
FLOOR = .8                               # design: the front below the glass is 1.6 thick
POCKET = (23.4, -51.5, -20.2)            # design: the battery's room, 1.4 wider at each end for its wires
HOOK_X, HOOK_Y = (4.5, 13.5), -51.6      # design: two hooks below
SKIRT = ((-47, -40), (-32, -26))         # design: low ribs on the back, inside both long sides
LINES = (('Cauta Labs', 27.0, 0.0, 19.0, 1, .0, 12), ('Founder', 15.6, 12.4, 12.4, 2, .0, 14), ('Akash Chohan', 28.0, 6.2, 7.6, 3, .0, 14))      # wide, middle seen from the front, above the lower end, file, how much bolder, how far apart

def wrapped(points, step=.25):           # distance to a tight skin around these points, R further out; worked out once on a grid
    P = sorted(set((round(float(x), 3), round(float(y), 3)) for x, y in points)); turn = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    def half(q):
        h = []
        for c in q:
            while len(h) > 1 and turn(h[-2], h[-1], c) <= 0: h.pop()
            h.append(c)
        return h[:-1]
    A = np.array(half(P) + half(P[::-1])); x0, y0 = -44, -70; gx, gy = np.arange(x0, 44, step), np.arange(y0, 48, step); X, Y = np.meshgrid(gx, gy)
    far, side = np.full(X.shape, 1e9), np.full(X.shape, -1e9)
    for a, b in zip(A, np.roll(A, -1, 0)):
        e = b - a; l = np.hypot(*e); u = np.clip(((X - a[0]) * e[0] + (Y - a[1]) * e[1]) / l ** 2, 0, 1)
        far = np.minimum(far, hyp(X - a[0] - u * e[0], Y - a[1] - u * e[1])); side = np.maximum(side, ((X - a[0]) * e[1] - (Y - a[1]) * e[0]) / l)
    D = np.where(side > 0, far, side) - R
    def f(x, y):
        x, y = np.broadcast_arrays(x, y); u, v = np.clip((x - x0) / step, 0, len(gx) - 1.001), np.clip((y - y0) / step, 0, len(gy) - 1.001); i, j = u.astype(int), v.astype(int); a, b = u - i, v - j
        return (D[j, i] * (1 - a) + D[j, i + 1] * a) * (1 - b) + (D[j + 1, i] * (1 - a) + D[j + 1, i + 1] * a) * b
    on = np.argwhere(D < 0); return f, gx[on[:, 1].max()] + step, gy[on[:, 0].max()] + step, gy[on[:, 0].min()] - step
def corners(x, y):                       # around a battery's corners: WALL away from them, SOFT round
    q = np.linspace(0, 2 * np.pi, 61); c = (SOFT - WALL) / 2 ** .5; return [(i * (x - c) + (SOFT - R) * np.cos(v), y + c + (SOFT - R) * np.sin(v)) for i in (-1, 1) for v in q]
q = np.linspace(0, 2 * np.pi, 181); g = np.radians(m.BTN_ANGLE)
line, A, TOP, LOW = wrapped([(20.84 * np.cos(v), 20.84 * np.sin(v)) for v in q] + [(8.5 * np.cos(v), 19.6 + 8.5 * np.sin(v)) for v in q]
    + [(16.2 * np.cos(v) + 7 * np.cos(u), 16.2 * np.sin(v) + 7 * np.sin(u)) for v in np.concatenate([g, np.pi - g]) for u in q] + corners(BAT[0] / 2, BAT_Y[0] - .3) + corners(BAT[0] / 2, -31))

def use(depth=0):
    s.outline = p.outline = line
    p.DEEP, p.END, p.LOUD, p.PINS, p.LOOSE = DEEP, DEEP + 1.4, False, False, False
    p.EDGE_F, p.EDGE_B, w.EDGE, w.SOFT = 3.0, 3.8, 3.8, 3.8
    p.A, p.TOP, p.FOOT, p.NUB = A, TOP, LOW - 1.5, (7.85, 9.35)      # the keys' tips meet the board's buttons at either depth, and never its edge
    p.front, p.back, p.tray = front, back, lambda *a: holder(*a, depth)
    blades.AT, blades.FOOT, blades.OPEN = (26.6, 26.6), 15.7, .4
    m.USB_Z = 8.9                        # in the middle between both depths

def words(x, y, n):                      # seen from the front
    text, wide, mid, up, f, bold, apart = LINES[n]; return p.written(-x - mid, y, LOW + up, text, wide, apart=apart, kept=p.LETTERS.with_name(f'letters_chin_{f}.npz')) - bold
def pocket(x, y): return both(rect(x, y - (POCKET[1] + POCKET[2]) / 2, POCKET[0], (POCKET[2] - POCKET[1]) / 2, 1.5), line(x, y) + WALL)
def hooks(x, more=0.0): return between(np.abs(x), HOOK_X[0] - more, HOOK_X[1] + more)
def skirts(y, more=0.0): return join(*(between(y, a - more, b + more) for a, b in SKIRT))
def front(x, y, z):
    r, out = hyp(x, y), line(x, y); body = w.pebble(x, y, z)
    d = both(body, np.where(z > DEEP - .05, p.capped(x, y, .25), z - DEEP))                                                    # above, where the chain goes, it is as thick as the pendant
    d = cut(d, both(r - p.ROOM, -z, z - DEEP - .1), both(r - p.w.LIP_R - np.maximum(-z, 0), z - .1), both(pocket(x, y), BAT_Z - .05 - z))
    low = both(pocket(x, y), 25.95 - r, between(z, FLOOR, BAT_Z))                                                              # the empty room before the battery: two ribs carry it
    low = cut(low, np.abs(np.abs(x) - 14) - .6, both(np.abs(np.abs(x) - 7) - .6, -46 - y), both(between(hyp(x, y + 34) - 5.2, 0, 1.0), z - FLOOR - 2))      # and a ring for the vibration motor
    d = cut(d, low, both(np.abs(x) - 3, between(y, -30, -22), between(z, 2.6, BAT_Z)))                                         # the motor's wires
    d = cut(d, both(np.abs(np.abs(x) - 14) - .7, between(y, -50, -28), np.abs(z - 4) - 1.2, np.abs((y + 1.5) % 9 - 4.5) - 2))
    d = cut(d, both(rect(x - 21, y + 16.5, 2.4, 5.0, 1.0), 11.0 - z, z - DEEP - .1))      # the battery's wire: up at the side of the USB port
    d = cut(d, both(rect(y, z - m.USB_Z, 6.7, 4.2, 2.0), 20 - x))
    for v in m.MIC_ANGLE:
        a, c = m.turned(x, y, v); d = cut(d, both(np.abs(c) - 4.6, between(z, 7.0, 10.6), 23 - a, out + 1.6))
        for b in (-8, 0, 8):
            a, c = m.turned(x, y, v + b); d = cut(d, np.maximum(hyp(c, z - 8.8) - .8, 23 - a))
    d = cut(d, both(np.abs((y - SP_AT[1] + 1.7) % 3.4 - 1.7) - .7, np.abs(y - SP_AT[1]) - 8.2, 17 - np.abs(x), between(z, DEEP - 2.9, DEEP - 1.0)))      # the voice
    d = cut(d, both(hooks(x, .3), between(y, HOOK_Y - 1.25, HOOK_Y + .3), DEEP - 3.9 - z), both(hooks(x, .3), between(y, HOOK_Y - 2.05, HOOK_Y), DEEP - 3.9 - z, (HOOK_Y - 1.15 - y + z - DEEP + 1.75) / 2 ** .5))
    d = cut(d, both(np.abs(x) - POCKET[0] - .35, np.abs(z - DEEP + 1.2) - .45, skirts(y, .3), 20 - np.abs(x)))                    # where the back's low ribs click in
    d = cut(d, both(np.abs(x) - t.TAB - t.GAP, t.BAR - t.GAP - z, 23.8 - y), t.ridge(x, y, z, .1))
    d = cut(d, both(between(np.abs(x), t.NAIL[0] - .5, t.NAIL[1]), 26.0 - y, p.END - t.NAIL[2] - z))
    d = cut(d, t.eye(x, y, z), blades.room(x, y, z))
    return cut(d, both(np.min([words(x, y, n) for n in range(3)], 0), z + p.w.LIP - .4))
def back(x, y, z):
    body = w.pebble(x, y, z)
    d = cut(both(body + .05, DEEP + .02 - z), p.capped(x, y, -.05))
    tab = both(np.abs(x) - t.TAB, t.BAR - z, 24.85 - y, body); tab = cut(tab, both(t.TAB - 1.1 - np.abs(x), between(z, p.END - t.NAIL[2] - .2, p.END - 1.2), 26 - y))
    d = join(d, tab, both(np.abs(x) - t.TAB, DEEP + .02 - z, 24.5 - y, body), t.ridge(x, y, z))
    leg = both(between(y, HOOK_Y - 1.1, HOOK_Y), between(z, DEEP - 3.6, DEEP + .5))
    tooth = np.maximum(both(between(y, HOOK_Y - 1.9, HOOK_Y), between(z, DEEP - 3.6, DEEP - 1.9)), (HOOK_Y - 1.0 - y + z - DEEP + 1.9) / 2 ** .5)
    d = join(d, both(join(leg, tooth), hooks(x), line(x, y) + .9))
    X = np.abs(x); d = join(d, both(join(both(between(X, 22.15, POCKET[0] - .12), DEEP - 2.1 - z), X - POCKET[0] - .2 + np.abs(z - DEEP + 1.2) * .7), 22.15 - X, between(z, DEEP - 2.1, DEEP + .5), skirts(y), line(x, y) + 1.0))
    v = np.abs(y - SP_AT[1]); d = join(d, both(between(v, 8.9, 9.9), np.abs(x - SP_AT[0]) - 14.8, between(z, SP_AT[2] + SP[1] + .1, DEEP + .5)))      # two ribs hold the loudspeaker down and lead its sound to the sides
    return cut(d, t.eye(x, y, z))
def holder(x, y, z, n=0):                # carries the loudspeaker, stands on the board's three brass posts, and the back presses on it
    X, Y = np.abs(x - SP_AT[0]), np.abs(y - SP_AT[1]); a, b, end = SP[0] / 2 + .15, SP[2] / 2 + .15, DEEP - .1; begin = SP_AT[2] - .6; post = DEPTHS[n] + 3.5 + .05
    d = both(X - a - 1.2, Y - b - 1.2, between(z, begin, end)); d = cut(d, both(X - a, Y - b, SP_AT[2] - z))
    d = cut(d, both(Y - 6.5, X - 40, SP_AT[2] + .6 - z), both(np.abs(X - 9.5) - 5, Y - b + 1.5, z - 40), both(X - 2.5, Y - b + 1.5))                             # open at the sides: wire and sound; two bars and a rim below
    legs = join(*(both(hyp(x - i * 13.75, y + 14.7) - 3.1, between(z, begin, end)) for i in (-1, 1)), *(both(np.abs(x - i * 12.6) - 1.8, between(y, -14.7, SP_AT[1] - b), between(z, begin, end)) for i in (-1, 1)))
    top = both(np.abs(x) - 2.2, between(y, SP_AT[1] + b, 23.6), between(z, begin, end))
    d = join(d, legs, top)
    for px, py in m.POSTS: d = cut(d, both(np.abs(y - py) - 2.05 if not px else hyp(x - px, y - py) - 2.05, np.abs(x - px) - 3, z - post))
    for i in range(n + 1): d = cut(d, both(np.abs(y + 13.6 - 1.2 * i) - .3, np.abs(x - 12.6) - 1.3, end - .5 - z))
    for v in m.BTN_ANGLE:
        a, c = m.turned(x, y, v); d = cut(d, both(16.8 - a, np.abs(c) - 3.4, z - 9.75))                              # room for the board's buttons and the keys' tips
    return cut(d, p.ROOM - .25 - hyp(x, y))

use()
PARTS = {
    'chin_front': (front, (-A, LOW, -p.w.LIP), (A, TOP, p.END), .3, m.KEEP),
    'chin_back': (back, (-A, LOW, t.BAR), (A, TOP, p.END), .24, m.FLIP),
    'chin_keys': blades.PART,
    'chin_holder_1': (lambda *a: holder(*a, 0), (-19, -19, 9), (17, 24, DEEP), .2, m.KEEP),
    'chin_holder_2': (lambda *a: holder(*a, 1), (-19, -19, 9), (17, 24, DEEP), .2, m.KEEP),
}
def fits():
    d, box = m.disc, m.points; print(f'{2 * A - .5:.1f} x {TOP - LOW - .5:.1f} x {p.w.LIP + p.END:.1f}. Smallest distance in mm (below 0 = collision):')
    bat = box(-BAT[0] / 2, BAT[0] / 2, *BAT_Y, BAT_Z, BAT_Z + BAT[2]); sp = box(SP_AT[0] - SP[0] / 2, SP_AT[0] + SP[0] / 2, SP_AT[1] - SP[2] / 2, SP_AT[1] + SP[2] / 2, SP_AT[2] + .05, SP_AT[2] + .05 + SP[1])
    glass = lambda deep: (lambda x, y, z: join(both(hyp(x, y) - m.GLASS_R, z - 1.1), both(hyp(x, y) - 23, z - deep)))
    for n, deep in enumerate(DEPTHS):
        hold = lambda *a: holder(*a, n); case = lambda *a: join(front(*a), back(*a), hold(*a)); use(n)
        tests = {'glass': d(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': d(0, 0, 23, 1.2, deep), 'parts below the speaker': None, 'USB port': box(16.1, 23.8, -4.8, 4.8, deep, deep + USB_H),
            'USB plug': box(24, 40, -6, 6, deep + USB_H / 2 - 3.2, deep + USB_H / 2 + 3.2), '8-pin socket': box(-10.45, 10.45, -19.9, -17.45, deep, deep + SOCKET), 'sockets SPK and BAT': np.concatenate([box(-10.65, -2.95, 15.9, 20.15, deep, deep + SOCKET), box(2.65, 10.35, 15.9, 20.15, deep, deep + SOCKET)], 1),
            'plugs in them': np.concatenate([box(-10.5, -3.4, 15.8, 21.2, deep + 2, deep + 7.1), box(3.4, 10.5, 15.8, 21.2, deep + 2, deep + 7.1)], 1), 'buttons of the board': None, 'battery': bat, 'loudspeaker': sp, 'motor': d(0, -34, 5, FLOOR + .05, FLOOR + 3.05)}
        tests['parts below the speaker'] = d(0, 0, 14.5, deep, deep + HIGH); tests['buttons of the board'] = np.concatenate([box(-19.6, -14.7, 8.8, 13.8, deep, deep + 1.8), box(-19.6, -14.7, -13.8, -8.8, deep, deep + 1.8)], 1)
        way = np.array([(22.75, -30, 13.5), (22.6, -21, 13.5), (21.3, -15, 13.5), (20.4, -8, 13.5), (20.0, 5, 13.5), (17.5, 12, 14), (14.5, 14.8, 14.5)]); way = np.concatenate([np.linspace(a, b, 9) for a, b in zip(way, way[1:])]); ball = np.random.default_rng(1).normal(size=(40, 3)); ball *= .6 / np.linalg.norm(ball, axis=1, keepdims=True)
        tests['wire of the battery'] = (way[:, None] + ball[None]).reshape(-1, 3).T; tests['a pair of plugs'] = box(15.2, 21.2, -46, -32.5, FLOOR + .1, FLOOR + 6.1)
        print(f'  a board {deep} deep: ' + ', '.join(f'{k_} {case(*v).min():.2f}' for k_, v in tests.items()))
        print(f'     battery to board {glass(deep)(*bat).min():.2f}, to its 8-pin socket {(-19.9 - bat[1]).min():.2f}, speaker to board parts {sp[2].min() - deep - HIGH:.2f}, to USB port {16.1 - sp[0].max():.2f}, to the plugs {15.8 - sp[1].max():.2f}; holder to posts {hold(*np.concatenate([d(a, b, 1.8, deep, deep + 3.5) for a, b in m.POSTS], 1)).min():.2f}')
        pts = o.skin(hold, (-19, -19, 9), (17, 24, DEEP), .3); print(f'     holder: in the front {front(*pts).min():.2f}, in the back {back(*pts).min():.2f}, on the battery {both(rect(pts[0], pts[1] - np.mean(BAT_Y), BAT[0] / 2, BAT[1] / 2)).min():.2f}')
        blades.fits(front, back, bat)
    pts = o.skin(back, (-A, LOW, t.BAR), (A, TOP, p.END), .3); hinge = HOOK_Y - 1.5
    def at(deg, up=0.0):
        v = np.radians(deg); y, z = pts[1] - hinge, pts[2] - DEEP; return front(pts[0], hinge + y * np.cos(v) - z * np.sin(v), DEEP + y * np.sin(v) + z * np.cos(v) + up)
    print('  back shut', f'{at(0).min():.2f}', '| swings open:', ' '.join(f'{v} deg {at(v).min():.3f}' for v in (1, 2, 4, 8, 12)), '| straight up at once', ' '.join(f'{v} mm {at(0, v).min():.2f}' for v in (.3, .6, 1, 1.5, 2)), '(below 0: the hooks hold)')
    ring = np.arange(60) / 9.55; n = 47; x, y, z = np.repeat(np.linspace(-23, 23, n), 60), np.tile(t.EYE_Y + 1.9 * np.cos(ring), n), np.tile(t.EYE_Z + 1.9 * np.sin(ring), n)
    print(f'  chain with a 3.8 mm ring: front {front(x, y, z).min():.2f}, back {back(x, y, z).min():.2f}')
    up = np.linspace(t.EYE_Y, TOP + 1, 200); hold = min(((join(front(np.full_like(up, a), up, np.full_like(up, b)), back(np.full_like(up, a), up, np.full_like(up, b))) < 0).sum() for a in np.arange(-8, 8.1, .5) if not 5.9 < abs(a) < 6.4 for b in np.arange(t.EYE_Z - 2, t.EYE_Z + 2.1, .5))) * (up[1] - up[0]); print(f'  plastic above the chain {hold:.2f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    for n in range(3): words(np.zeros(1), np.zeros(1), n)
    m.PARTS.update(PARTS)
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits)
        for line_ in pool.imap(m.build, [n for n in PARTS if not sys.argv[1:] or any(w_ in n for w_ in sys.argv[1:])]): print(line_, flush=True)
        after.get()
