#!/usr/bin/env python3
"""The drop, mended after its author printed and broke it: printed standing, so that front and back are as smooth as its sides.

    python3 smooth.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

What broke or failed in drop.py, and what is here instead:
  two thin legs held the back      one wide stiff tongue. It is tilted in and never bends; the layers run along it
  thin posts held the keys         a rib that is one with the wall; the key hangs on it like a door
  the keys did not reach           they swing freely over 1.8 mm, so wherever the board's button stands (21.3 to 23.1 from the middle), they rest on it
  rough front, words hard to read  nothing that is seen touches the plate; larger, deeper, bolder letters
Same axes, board, loudspeaker, battery and holder as in drop.py. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
import drop as d
from drop import S, SP, SP_AT, BAT, BAT_Z, POSTS, eye, plug, click, cell, turn, EYE_Y, EYE
from make import both, cut, join, hyp, between, rect

LIP, WALL, SEAM, END, PLATE = d.LIP, 1.45, 15.0, 19.5, 1.3
FOOT = -56.9                             # design: it stands on this end while it is printed
STEEP = np.radians(30)                   # design: nothing near the foot is flatter than this
CORNER, R_CORNER = (9.9, -46.3), 10.0    # as in drop.py: the round lower corners
TONGUE, LEDGE = 12.0, 1.2                # design: half its width; how far it reaches below the front's ledge
PIN, PIN_R = (20.6, -17.7), 1.5          # design: here the keys turn
AXIS = np.radians(304)                   # the board's button looks this way
TIPS = (22.0, 21.3)                      # where the key's finger is when its cap stands out by PROUD: no dot, one dot
PROUD, CAP, CAP_Z = 1.1, (-33.0, -25.6), (8.7, 12.9)
KEY_Z = (7.95, 13.0)
LINES = (('Cauta Labs', 38.0, 6.2, 1, .15, 10), ('Founder', 23.0, -4.2, 2, .15, 12), ('Akash Chohan', 38.0, -13.6, 3, .15, 10))
DEEP = .65                               # design: how deep the words are
LOGO = d.LOGO

def outline(x, y):                       # drop.py's, with a foot to stand on
    X = np.abs(x); l = d.line(x, y); a, b = X - CORNER[0], -y - CORNER[1] * -1
    low = both(FOOT - y, a * np.sin(STEEP) + b * np.cos(STEEP) - R_CORNER)
    return np.where((b > 0) & (a < b * np.tan(STEEP)), low, l)
def edge(a, b, w, h, n, foot):           # where two faces meet: an oval w wide, h high, the larger n the fuller. foot: 1 where it stands on this side
    u, v = np.maximum((a + w) / w, 1e-6), np.maximum((b + h) / h, 1e-6); k = (u ** n + v ** n) ** (1 / n)
    oval = (k - 1) / np.sqrt(((u / k) ** (n - 1) / w) ** 2 + ((v / k) ** (n - 1) / h) ** 2)
    oval = np.where((a > -w) & (b > -h), oval, np.maximum(a, b))
    q = n / (n - 1); A, B = w * np.cos(STEEP), h * np.sin(STEEP); s = (A ** q + B ** q) ** (1 / q); flat = (a + w) * np.cos(STEEP) + (b + h) * np.sin(STEEP) - s
    low = np.where(v * A ** (q - 1) < u * B ** (q - 1), np.maximum(np.maximum(a, b), flat), oval)
    return oval * (1 - foot) + low * foot
def body(x, y, z, l=None):               # in front it curves back all round, a little beside the glass, much below it. Behind it is plain
    l = outline(x, y) if l is None else l; low, foot = S((-y - 22) / 32), S((-y - 40) / 15)
    return np.maximum(edge(l, -LIP - z, 3.4 + 3.6 * low, 7.0 + 1.5 * low, 3.5 - 1.2 * low, foot), edge(l, z - END, 4.0, 4.0, 2.2, foot))
def words(x, y, n):
    text, wide, at, f, bold, apart = LINES[n]; return p.written(x, y, at, text, wide, apart=apart, kept=p.LETTERS.with_name(f'letters_smooth_{f}.npz')) - bold

# ---------- keys: doors on a rib of the wall. X is the distance from the middle ----------
def bar(x, y, a, b, half):               # a straight bar with round ends
    e = np.subtract(b, a); t = np.clip(((x - a[0]) * e[0] + (y - a[1]) * e[1]) / (e @ e), 0, 1); return hyp(x - a[0] - t * e[0], y - a[1] - t * e[1]) - half
def rib(X, y, z, l):                     # its round top carries the key; below it goes over into wall and front, never flatter than 45 degrees
    top = hyp(X - PIN[0], y - PIN[1]) - PIN_R; web = both(20.4 - X, y - PIN[1] + .4, l + .5)
    return both(join(top, web), z - 12.4, (PIN[1] - 1.8 - y - (12.4 - z)) / 2 ** .5)
def key(x, y, z, tip=TIPS[0], dots=0):
    X, l = np.abs(x), d.line(x, y); a = X * np.cos(AXIS) + y * np.sin(AXIS); u, v = X - PIN[0], y - PIN[1]; r = hyp(u, v)
    hang = both(between(r, PIN_R + .15, 3.35), u - .9, join(-v, 1.0 + u)); hang = both(hang, -v - 2.5)
    arm = bar(X, y, (18.0, -18.2), (19.5, -31.8), 1.0)
    cap = both(between(l, -2.4, PROUD), between(y, *CAP), between(z, *CAP_Z)); cap = m.round_both(m.round_both(both(l - PROUD, -2.4 - l), both(between(y, *CAP)), .7), between(z, *CAP_Z), .7)
    lever = both(join(hang, arm), between(z, *KEY_Z)); lever = cut(lever, both(y + 24.4, join(z - CAP_Z[0], CAP_Z[1] - z)))      # its end can swing out into the window
    end = 23.1; finger = both(join(bar(X, y, (end * np.cos(AXIS), end * np.sin(AXIS)), (17.6, -18.6), 1.35), both(bar(X, y, (22 * np.cos(AXIS), 22 * np.sin(AXIS)), (end * np.cos(AXIS), end * np.sin(AXIS)), 1.35))), tip - a, between(z, KEY_Z[0], 9.43))
    out = join(lever, cap, finger)
    for k in range(dots): out = cut(out, both(hyp(X - 18.75, y + 24.5 + 1.8 * k) - .5, 12.3 - z))
    return out
def window(y, more=0.0): return between(y, CAP[0] - .4 + more, CAP[1] + .4 - more)
def swung(x, y, deg):                    # the same place on a key that has been turned; below 0: pressed in
    t = np.radians(deg); u, v = np.abs(x) - PIN[0], y - PIN[1]; return PIN[0] + u * np.cos(t) + v * np.sin(t), PIN[1] - u * np.sin(t) + v * np.cos(t)

def beside(x, y):                        # how far beside the battery's long sides
    v = np.radians(d.LEAN); return np.abs((x - d.BAT_AT[0]) * np.cos(v) - (y - d.BAT_AT[1]) * np.sin(v)) - BAT[0] / 2
def front(x, y, z):
    r, l, X = hyp(x, y), outline(x, y), np.abs(x); b = body(x, y, z, l); f = both(b, z - SEAM)
    inner = np.where(z > 9.5, l, b) + WALL
    f = cut(f, both(r - p.ROOM, -z), both(r - p.w.LIP_R - np.maximum(-z, 0), z - .1))
    low = both(inner, np.where(z > 7.4, y + 2.6, y + 4), np.where(z > 7.4, -9., 25.95 + .8 * (7.4 - z) - r), -55.4 - y)
    keep = join(both(np.abs(X - 8.6) - .6, y + 28, z - BAT_Z + .05),                                           # two ribs carry the battery, two more keep it in the middle
                both(between(beside(x, y), .35, 1.35), y + 36, 13.4 - X, z - 13.0),
                both(between(X, 16.1, 16.9), y + 29.4, (z - 13.0 - (y + 31)) / 2 ** .5, z - 13.0),             # the keys stop here
                rib(X, y, z, l), both(between(hyp(x, y + 36.5) - 5.2, 0, 1.0), z - 2.6),
                both(X - TONGUE - 1.2, y + 55.4 - LEDGE, between(z, 13.2, SEAM)))                               # and below this ledge goes the back's tongue
    f = cut(f, cut(low, keep), both(X - 3, between(y, -31, -24), between(z, 2.6, BAT_Z)))
    f = cut(f, both(np.abs(X - 8.6) - .8, between(y, -52, -30), np.abs(z - 4.4) - 1.4, np.abs((y + 1.5) % 9 - 4.5) - 2))
    f = cut(f, both(window(y), CAP_Z[0] - .45 - z, -l - 3, 14 - X), both(plug(x, z), 20 - y))
    for v in (120, 54):                                                                                        # the microphones
        a, e = m.turned(x, y, v); f = cut(f, both(np.abs(e) - 4.2, between(z, 7.0, 10.4), 23 - a, l + 1.0))
        for w in (-7, 0, 7):
            a, e = m.turned(x, y, v + w); f = cut(f, np.maximum(hyp(e, z - 7.6) - .75, 23 - a))
    way, mid = eye(x, y, z); f = cut(f, way, both(14 - X, np.abs(y - EYE_Y) - EYE[0] / 2, between(z, mid, 13.9)), np.where(y > 0, click(r, x, z, .1), 9.),
            both(11 - X, np.abs(y - EYE_Y) - 2.35, between(z, 11.12, 13.9)))                                       # a little more room beside the chain
    return cut(f, both(d.logo(x, y), z + LIP - .6))
def back(x, y, z):
    r, l, X = hyp(x, y), outline(x, y), np.abs(x); b = body(x, y, z, l); s2 = 2 ** .5
    f = cut(both(b, SEAM + .02 - z), both(b + 1.35, z - END + PLATE))
    inside = np.maximum(np.maximum(l + WALL + .15, -55.4 + LEDGE + .1 - y), np.where(y > -4, r - p.ROOM + .15, -9.))
    lip = both(inside, -inside - 1.1, between(z, 13.33, SEAM + 3.0), b + .8); lip = cut(lip, both(between(y, -34.5, -12), 14 - X), both(cell(x, y, .25), z - 99), both(X - TONGUE - 1.2, y + 50))
    fill = both(window(y, .15), between(z, CAP_Z[1] + .3, SEAM + .1), b, -l - 2.6, 14 - X)                      # closes the keys' windows
    way, mid = eye(x, y, z); flat = END - PLATE + .1
    block = both(between(y, 15.9 - .84 * np.maximum(z - 11.2, 0), 24.6), r - 24.5, mid - EYE[1] / 2 - .65 - z, z - flat, b + .6); block = cut(block, both(plug(x, z), 23.6 - y), both(y - 13.3, np.abs(x) - 15.6, z - 17.2), both(hyp(x - 14.7, y - 13.75) - 3.2, y - 15.9, z - 17.3))
    peg = both(between(x, -23.0, -19.3), y - 1.9, (-1.9 - y - (z - 13.4)) / s2, z - flat, 13.4 - z); peg = join(peg, both(hyp(x - 14.7, y - 13.75) - 2.0, 17.1 - z, z - flat))
    hold = both(between(X, 20.0, 22.0), y + 16.2, (-18.6 - y - (z - 13.25)) / s2, between(z, 13.25, flat), l + 2.0)     # keeps the keys on their ribs
    v = np.abs(y - SP_AT[1]); ribs = both(between(v, 8.9, 9.9), np.abs(x - SP_AT[0]) - 13.5, between(z, SP_AT[2] + SP[2] + .1, flat))
    wide = X - TONGUE; tongue = join(both(wide, between(y, -54.1, -52.75), between(z, 11.35, flat)), both(wide, between(y, -55.25, -52.75), between(z, 11.35, 13.0)))      # stiff: it goes in tilted
    tongue = join(tongue, both(wide, y + 52.75 - .3 * np.maximum(z - 17.75, 0), -54.1 - y, between(z, 14, flat)))
    tongue = both(tongue, l + WALL + .32)
    f = join(f, both(join(lip, fill, block, peg, hold, ribs), b + .05), tongue)
    f = cut(f, both(np.abs((y - SP_AT[1] + 1.7) % 3.4 - 1.7) - .7, v - 7.6, 17 - X, between(z, 15.7, 17.6)))      # the voice
    f = join(f, np.where(y > 0, click(r, x, z), 9.))
    f = cut(f, both(np.min([words(x, y, n) for n in range(3)], 0), END - DEEP - z))
    return cut(f, way, both(X - 4, z - SEAM - .8, y - 40, 24.9 - y))
def crutch(x, y, z):                     # only for the printer: two fins behind the thin back so that it cannot sway, and a step below its tongue. They break off
    X = np.abs(x); high = (y - FOOT) / 62; edge_ = END - PLATE - .4; fin = both(between(X, 14.0, 14.9), between(y, FOOT, FOOT + 62), z - edge_, edge_ - 27 * (1 - high) - 3 - z)
    fin = np.maximum(fin, .35 - back(x, y, z))
    tab = both(between(X, 14.2, 14.7), np.abs((y + 1.0) % 9 - 4.5) - .5, between(z, edge_ - 1, edge_ + .6), y - FOOT - 60, FOOT + 12 - y)
    step = both(X - 14.9, between(y, FOOT, -55.25 - .22), between(z, -8, 14.6)); return join(fin, tab, step)
def back_printed(x, y, z): return join(back(x, y, z), crutch(x, y, z))
def keys(x, y, z):                       # two pairs, side by side; the second reaches further in. In each pair one for the left and one for the right: they are mirrored
    out = np.full(np.broadcast(x, y, z).shape, 99.)
    for n, tip in enumerate(TIPS):
        for i in (-1, 1):
            X, Y = x - 6 - 17 * n, y - (0 if i > 0 else -26); out = np.minimum(out, np.where(np.abs(X) < 8.4, key(18.6 + i * X, Y, z, tip, n), 99.))
    return out
UP = [[1, 0, 0], [0, 0, -1], [0, 1, 0]]  # standing on its foot
PARTS = {
    'smooth_front': (front, (-d.A, FOOT, -LIP), (d.A, d.TOP, SEAM), .3, UP),
    'smooth_back': (back_printed, (-d.A, FOOT, -16), (d.A, d.TOP, END), .25, UP),
    'smooth_keys': (keys, (-3, -61, KEY_Z[0]), (32, -13, KEY_Z[1]), .15, m.KEEP),
}

def ways_in(skin, blocked, start=(0., 0., 0.), far=14.0):   # is there a way out for this part, moving sideways, up and tilting? Then there is one in
    dx, dz, tilt = np.arange(-8, .01, .5), np.arange(0, far + .1, .5), np.radians(np.arange(0, 66, 5)); c = (22.0, 10.5); seen, todo = {(len(dx) - 1, 0, 0)}, [(len(dx) - 1, 0, 0)]; best = {}
    while todo:
        i, j, k = todo.pop()
        if dz[j] >= far: return True, best
        for step in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1), (-1, 1, 0), (0, 1, 1), (-1, 0, 1), (-1, 1, 1)):
            n = (i + step[0], j + step[1], k + step[2])
            if n in seen or not (0 <= n[0] < len(dx) and 0 <= n[1] < len(dz) and 0 <= n[2] < len(tilt)): continue
            seen.add(n); u, w = skin[0] - c[0], skin[2] - c[1]; t = tilt[n[2]]
            free = blocked(c[0] + u * np.cos(t) + w * np.sin(t) + dx[n[0]], skin[1], c[1] - u * np.sin(t) + w * np.cos(t) + dz[n[1]]).min()
            if free > -.02: todo.append(n); best[n] = free
    return False, best
def fits():
    disc, box = m.disc, m.points; print(f'{2 * d.A - .5:.1f} x {d.TOP - .25 - FOOT:.1f} x {LIP + END:.1f}. Smallest distance in mm (below 0 = collision):')
    v = np.radians(-d.LEAN); g = box(-BAT[0] / 2, BAT[0] / 2, -BAT[1] / 2, BAT[1] / 2, BAT_Z, BAT_Z + BAT[2]); bat = np.array([g[0] * np.cos(v) - g[1] * np.sin(v) + d.BAT_AT[0], g[0] * np.sin(v) + g[1] * np.cos(v) + d.BAT_AT[1], g[2]])
    sp = box(SP_AT[0] - SP[0] / 2, SP_AT[0] + SP[0] / 2, SP_AT[1] - SP[1] / 2, SP_AT[1] + SP[1] / 2, SP_AT[2] + .05, SP_AT[2] + .05 + SP[2]); PCB, POST, SOCKET, USB, SWITCH = d.PCB, d.POST, d.SOCKET, d.USB, d.SWITCH
    parts = {'front': front, 'back': back, 'holder': d.holder, 'keys': key, 'short keys': lambda *w: key(*w, TIPS[1])}
    board = {'glass': disc(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': disc(0, 0, 23, 1.2, PCB), 'parts below the speaker': np.concatenate([disc(0, 0, 16, PCB, 8.95), disc(0, 0, 20, PCB, 7.8)], 1), 'USB port': turn(box(16.27, 23.8, -4.8, 4.8, PCB, USB)),
        '8-pin socket': turn(box(-10.45, 10.45, -19.9, -17.45, PCB, SOCKET)), 'sockets and plugs': np.concatenate([turn(box(-10.35, -2.65, 15.9, 20.15, PCB, SOCKET)), turn(box(2.95, 10.65, 15.9, 20.15, PCB, SOCKET))], 1),
        'brass posts': np.concatenate([disc(a, b, 1.8, PCB, POST) for a, b in POSTS], 1), 'microphones': np.concatenate([disc(20.5 * np.cos(np.radians(a)), 20.5 * np.sin(np.radians(a)), 1.8, PCB, 8.75) for a in (120, 54)], 1)}
    things = {**board, 'USB plug': np.array([(1, 0, 0), (0, 0, 1), (0, 1, 0)]) @ box(-6, 6, 9.275 - 3.2, 9.275 + 3.2, 24, 40), 'battery': bat, 'loudspeaker': sp, 'motor': disc(0, -36.5, 5, .7, 3.7)}
    way = np.array([(-6, -51.4, 7.8), (-12, -50.2, 7.8), (-12.6, -44, 7.8), (-12.9, -37, 7.6), (-14, -33.8, 7.4), (-14.2, -27, 7.4), (-14.6, -24, 8.0)]); ball = np.random.default_rng(1).normal(size=(50, 3)); ball *= .8 / np.linalg.norm(ball, axis=1, keepdims=True)
    up = np.array([(-17.9, -35.2, 7.6), (-18.1, -35.0, 14.2), (-18.0, -31, 14.9), (-17.8, -20, 14.9), (-18.0, -12, 14.9), (-17.4, -4, 15), (-17.4, 4, 15), (-17.6, 8, 15)]); up = np.concatenate([np.linspace(a, b, 12) for a, b in zip(up, up[1:])]); things['wire of the battery'] = (up[:, None] + ball[None]).reshape(-1, 3).T
    for name, pts in things.items(): print(f'  {name:26s}', '  '.join(f'{n} {f(*pts).min():6.2f}' for n, f in parts.items()), '' if name in ('battery', 'loudspeaker') else f'  battery {np.maximum(cell(*pts[:2]), np.maximum(BAT_Z - pts[2], pts[2] - BAT_Z - BAT[2])).min():.2f}')
    print(f'  above the speaker {END - PLATE - sp[2].max():.2f}; battery to the back {END - PLATE - BAT_Z - BAT[2]:.2f}, below its words {PLATE - DEEP:.2f} are left')
    boxes = {'back': ((-d.A, FOOT, 8.4), (d.A, d.TOP, END), .3), 'holder': ((-25, -17, 9), (18, 16.7, 18), .25), 'keys': ((14 - 4, -35, 7.9), (d.A, -12, 13.1), .2)}; skin = {n: o.skin(parts[n], *w) for n, w in boxes.items()}
    print('  part to part:', ', '.join(f'{a}-{b} {parts[b](*skin[a]).min():.2f}' for a, b in (('back', 'front'), ('holder', 'front'), ('keys', 'front'), ('holder', 'back'), ('keys', 'back'), ('keys', 'holder'))))
    pts = skin['back']; hinge = -54.6
    def at(deg, up=0.0, out=0.0):
        t = np.radians(deg); y, z = pts[1] - hinge, pts[2] - 13.1; X, Y, Z = pts[0], hinge + y * np.cos(t) - z * np.sin(t) + out, 13.1 + y * np.sin(t) + z * np.cos(t) + up; return min(front(X, Y, Z).min(), np.maximum(cell(X, Y), np.maximum(BAT_Z - Z, Z - BAT_Z - BAT[2])).min())
    def easiest(deg): return max((at(deg, u, w), u, w) for u in (-.3, 0, .3, .6) for w in (0, .3, .6, .9, 1.2))
    print('  the back, shut', f'{at(0).min():.2f}', '| on its way in:', ' '.join('%d deg %.2f' % (v, easiest(v)[0]) for v in (1, 3, 6, 10, 15, 20)), '| pulled straight off', ' '.join(f'{v} mm {at(0, v):.2f}' for v in (.3, .6, 1, 1.5)), '(below 0: it holds)')
    sw = box(20, 22, -2, 2, PCB + .1, SWITCH); free = lambda X, y, z: np.minimum(front(X, y, z), np.minimum(np.maximum(hyp(X, y) - 23, z - PCB), both(X * np.cos(AXIS) + y * np.sin(AXIS) - TIPS[1] + .1, np.abs(-X * np.sin(AXIS) + y * np.cos(AXIS)) - 2.5, z - SWITCH)))
    for name, tip in zip(('no dot', 'one dot'), TIPS):
        k = o.skin(lambda *w: key(*w, tip), *boxes['keys']); left = np.maximum
        for deg in (-9, -6, -4, -2, 0, 3, 6, 9, 11):
            X, Y = swung(k[0], k[1], -deg); a = X * np.cos(AXIS) + Y * np.sin(AXIS); near = (k[2] < 9.4) & (np.abs(-X * np.sin(AXIS) + Y * np.cos(AXIS)) < 1) & (X < 16.5); cap_ = (k[1] < -26) & (k[1] > -32)
            print(f'  key, {name}, {deg:3d} deg: finger {a[near].min():.2f} from the middle, cap stands out {d.line(X, Y)[cap_].max():.2f}, front {front(X, Y, k[2]).min():.2f}, back {back(X, Y, k[2]).min():.2f}, holder {min(d.holder(X, Y, k[2]).min(), d.holder(-X, Y, k[2]).min()):.2f}, battery {min(np.maximum(cell(i * X, Y), BAT_Z - k[2]).min() for i in (-1, 1)):.2f}')
        thin = k[:, ::max(1, k.shape[1] // 5000)]; print('  there is a way in for it:', ways_in(thin, free)[0])
    ring = np.arange(60) / 9.55; n = 60; x = np.repeat(np.linspace(-24, 24, n), 60); y = EYE_Y + 1.9 * np.cos(np.tile(ring, n)); mid = 13.95 - 2.6 * S((np.abs(x) - 8.5) / 8); z = mid + 1.9 * np.sin(np.tile(ring, n))
    print(f'  chain with a 3.8 mm ring: front {front(x, y, z).min():.2f}, back {back(x, y, z).min():.2f}')

if __name__ == '__main__':
    from multiprocessing import get_context
    for n in range(3): words(np.zeros(1), np.zeros(1), n)
    m.PARTS.update(PARTS); wanted = sys.argv[1:]
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits) if not wanted or 'fits' in wanted else None
        for line_ in pool.imap(m.build, [n for n in PARTS if not wanted or any(w in n for w in wanted)]): print(line_, flush=True)
        if after: after.get()
