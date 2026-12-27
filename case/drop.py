#!/usr/bin/env python3
"""Round like a drop: the USB port above, the loudspeaker flat behind the screen, the 8 x 29 x 41 mm battery upright below it. Laid out by its owner.

    python3 drop.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

The whole board is turned a quarter, so the picture turns, too: the program feels which way it hangs. Here x and y are the ones of the case, seen
from behind: y to the chain, the board's own x points up. The board is the one its owner measured: 7.65 to the back of the circuit board, 11.15 to
the end of the brass posts, 13.5 to the end of the 8-pin socket and of a plug in its socket. The chain goes behind the board, through front and
back: while it is on the chain, the back cannot come off. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
import chin as c
from make import both, cut, join, hyp, between, rect

PCB, POST, SOCKET, USB, SWITCH = 7.65, 11.15, 13.5, 10.9, 9.45     # measured by its owner, and Waveshare's 3D model: where each of them ends, from the glass
POSTS = [(-20.5, 0), (14.7, 13.75), (14.7, -13.75)]
LIP = p.w.LIP
BAT, BAT_Z, LEAN = (29.0, 41.0, 8.0), 9.65, -3.4          # measured; where it begins; it leans a little, so that its corner passes the brass post
BAT_AT = (-1.0, -31.2)
SP, SP_AT = (30.3, 20.3, 7.0), (-.25, 1.65, 9.7)          # measured; its middle, where it begins. Its cone looks to the back
SEAM, END, WALL, PLATE = 15.0, 19.2, 1.35, 1.0            # design: where front and back meet; the end; walls; the back's plate
R = 6.0
TIP, TIPS = 22.8, (23.15, 22.95, 22.75, 22.55)            # Waveshare's 3D model: where the buttons of the board end. How far the keys' fingers reach: four to try
KEY_Z, CAP = (7.95, 13.0), (-28.2, -21.8)
EYE_Y, EYE = 19.4, (4.7, 4.2)                             # design: the chain's way behind the board
HOOK_X = (3.0, 11.0)
LINES = (('Cauta Labs', 35.0, 4.0, 1, -.04, 12), ('Founder', 20.0, -4.4, 2, -.04, 14), ('Akash Chohan', 34.0, -11.4, 3, -.04, 14))      # on the back, in its middle
LOGO = (0, -34.2, 8.2, .63, .285)                         # design: Cauta's eclipse on the front: where, how large, and in shares of that the moon and how far it stands aside. A little less than in the logo: its thin side has to be as wide as a line of the printer

def S(t): t = np.clip(t, 0, 1); return t * t * (3 - 2 * t)
def cell(x, y, more=0.0):                # the battery seen from behind, and so much around it
    v = np.radians(LEAN); a, b = x - BAT_AT[0], y - BAT_AT[1]; return rect(a * np.cos(v) - b * np.sin(v), a * np.sin(v) + b * np.cos(v), BAT[0] / 2 + more, BAT[1] / 2 + more, more)
q = np.linspace(0, 2 * np.pi, 181); u = np.linspace(0, 2 * np.pi, 61)
c.R = R; m.DETAIL = .015                                   # finer than the others: it is all curves
CORNER, OUT = (9.9, -46.3, 4.0), (1.3, .7)               # design: round the battery's lower corners; how far the long sides and the lower end bow outwards
def bow(a, b, by, n=40):                 # from one point to the other, bent
    a, b, t = np.array(a), np.array(b), np.linspace(0, 1, n)[:, None]; e = (b - a) / hyp(*(b - a)); return a + (b - a) * t + np.array([e[1], -e[0]]) * 4 * by * t * (1 - t)
sides = np.concatenate([bow((-20.7, -2), (-CORNER[0] - CORNER[2], CORNER[1]), -OUT[0]), bow((-CORNER[0], CORNER[1] - CORNER[2]), (CORNER[0], CORNER[1] - CORNER[2]), OUT[1])])
line, A, TOP, LOW = c.wrapped([(20.7 * np.cos(v), 20.7 * np.sin(v)) for v in q] + [(i * CORNER[0] + CORNER[2] * np.cos(v), CORNER[1] + CORNER[2] * np.sin(v)) for i in (-1, 1) for v in u] + [(i * a, b) for a, b in sides for i in (-1, 1)])
def body(x, y, z, d=None):               # soft all round: a little at the glass, much below it, where nothing lies behind
    d = line(x, y) if d is None else d; fore, aft = -LIP - z, z - END; k = 2 - 2 ** .5
    f, b = 2.2 + 7.8 * S((-y - 27) / 31), 6.5 - 2.2 * S((4 - y) / 40); s = np.radians(35)
    return np.maximum(np.maximum(m.round_both(d, fore, f), m.round_both(d, aft, b)), np.maximum((d + f) * np.sin(s) + (fore + f) * np.cos(s) - f, (d + b * k + aft) / 2 ** .5))      # never flatter than 35 and 45 degrees: both print without support
def words(x, y, n):
    text, wide, at, f, bold, apart = LINES[n]; return p.written(x, y, at, text, wide, apart=apart, kept=p.LETTERS.with_name(f'letters_drop_{f}.npz')) - bold
def logo(x, y):                          # seen from the front the moon stands up and to the right
    u, v = -(x - LOGO[0]), y - LOGO[1]; R_ = LOGO[2]; k = LOGO[4] * R_; return cut(hyp(u, v) - R_, hyp(u - k * np.cos(.82), v - k * np.sin(.82)) - LOGO[3] * R_)
def eye(x, y, z):
    X = np.abs(x); mid = 13.95 - 2.6 * S((X - 8.5) / 8); return rect(y - EYE_Y, z - mid, EYE[0] / 2, EYE[1] / 2, 1.9) - np.minimum(.25 * np.maximum(X - 15.5, 0), .5), mid
def plug(x, z): return rect(x, z - 9.275, 6.7, 3.6, 1.6)

def finger(x, y, tip):                   # its middle line: straight out from the board's button, then to the key's arm
    v = np.radians(304); X = np.abs(x); a, b = X * np.cos(v) + y * np.sin(v), -X * np.sin(v) + y * np.cos(v)
    return join(both(np.abs(b) - 1.1, between(a, tip, 28.6)), both(between(X, 14.6, 20.8), between(y, -24.6, -22.3)))
def key(x, y, z, tip=TIPS[1]):
    X, l = np.abs(x), line(x, y)
    leaf = both(between(l, -2.75, -1.65), between(y, -17, -7.5)); root = both(between(l, -3.45, -1.5), between(y, -8.0, -2.9)); root = cut(root, both(-2.55 - l, between(y, -6.3, -4.4)))
    arm = both(between(l, -4.1, -1.65), between(y, -31.2, -15)); cap = both(between(l, -2, .75), between(y, *CAP), between(z, 8.5, 12.9))
    return join(both(join(leaf, root, arm), between(z, *KEY_Z)), cap, both(finger(x, y, tip), between(z, KEY_Z[0], SWITCH - .02)))
def click(r, x, z, more=0.0): return both(r - 24.9 - more + np.abs(z - 14.1) * .8, np.abs(z - 14.1) - .5 - more, np.abs(x) - 5 - more, 24 - r)       # a low ridge above; the thin bar over the USB port gives way
def window(y, more=0.0): return between(y, CAP[0] - .35 + more, CAP[1] + .35 - more)

def front(x, y, z):
    r, l, X = hyp(x, y), line(x, y), np.abs(x); b = body(x, y, z, l); d = both(b, z - SEAM)
    inner = np.where(z > 9, l, b) + WALL
    d = cut(d, both(r - p.ROOM, -z), both(r - p.w.LIP_R - np.maximum(-z, 0), z - .1))
    low = both(inner, np.where(z > 7.4, y + 2.6, y + 4), np.where(z > 7.4, -9., 25.95 - r)); low = cut(low, both(np.abs(X - 8.6) - .6, between(y, -48.6, -28), z - BAT_Z + .05), both(np.abs(y + 48) - .6, X - 8, z - BAT_Z + .05))      # two ribs carry the battery
    low = cut(low, both(between(-cell(x, y), -1.35, -.35), between(y, -47, -36), X - 20, z - 13.0), both(between(l, -5.9, -4.95), between(y, -31.0, -29.4), z - 13.0))              # it stays in the middle; and the keys stop here
    low = cut(low, both(between(hyp(x, y + 36.5) - 5.2, 0, 1.0), z - 2.6))
    d = cut(d, low, both(X - 3, between(y, -31, -24), between(z, 2.6, BAT_Z)))
    d = cut(d, both(np.abs(X - 8.6) - .8, between(y, -48, -30), np.abs(z - 4.4) - 1.4, np.abs((y + 1.5) % 9 - 4.5) - 2))
    d = join(d, both(between(l, -2.4, -1.2), between(y, -6.15, -4.55), between(z, 6.9, 13.0)), both(between(l, -3.2, -1.2), between(y, -2.7, -1.7), between(z, 6.9, 13.0)))        # hold the keys' roots
    d = cut(d, both(window(y), 7.95 - z, -l - 3, 14 - X))                                                      # the keys' windows, open to the back
    d = cut(d, both(plug(x, z), 20 - y))
    for v in (120, 54):                                                                                        # the microphones
        a, e = m.turned(x, y, v); d = cut(d, both(np.abs(e) - 4.2, between(z, 7.0, 10.4), 23 - a, l + 1.0))
        for w in (-7, 0, 7):
            a, e = m.turned(x, y, v + w); d = cut(d, np.maximum(hyp(e, z - 7.6) - .75, 23 - a))
    d = join(d, both(X - HOOK_X[1] - .8, y + 45, z - SEAM, -l - 2.35, b, (-l - 2.35 + 13.35 - z) / 2 ** .5))             # the back's hooks go below this ledge
    way, mid = eye(x, y, z); d = cut(d, way, both(14 - X, np.abs(y - EYE_Y) - EYE[0] / 2, between(z, mid, 13.9)), np.where(y > 0, click(r, x, z, .1), 9.))      # its roof is flat at both ends: a sloping one would begin in the air
    return cut(d, both(logo(x, y), z + LIP - .58))
def back(x, y, z):                       # no flat edge lies where the slicer cuts (.26 mm from the bed and every .12 on): it would find loose crumbs there
    r, l, X = hyp(x, y), line(x, y), np.abs(x); b = body(x, y, z, l)
    shell = both(b, SEAM + .02 - z); d = cut(shell, both(b + 1.25, z - END + np.where(cell(x, y, .6) < 0, PLATE, 1.25)))
    inside = np.maximum(l + WALL + .15, np.where(y > -4, r - p.ROOM + .15, -9.))
    lip = both(inside, -inside - 1.0, between(z, 13.33, SEAM + 2.4), b + .8); lip = cut(lip, both(X - HOOK_X[1] - 1.0, y + 45), both(between(y, -32, -16), 14 - X), both(cell(x, y, .25), z - 99))      # around the inside: it finds its place by itself
    lip = join(lip, both(l + 1.2, -inside - 1.0, X - 30, between(z, 15.64, SEAM + 2.4), y + 4, 14 - X), both(l + 1.2, -inside - 1.0, between(z, 15.64, SEAM + 2.4), y + 36))
    fill = both(window(y, .15), between(z, 13.15, SEAM + .1), b, -l - 2.6, 14 - X)                              # closes the keys' windows
    way, mid = eye(x, y, z)
    block = both(between(y, 15.9, 24.6), r - 24.5, mid - EYE[1] / 2 - .65 - z, z - 18.4, b + .6); block = cut(block, both(plug(x, z), 23.6 - y))
    press = both(between(l, -4.4, -3.6), between(y, -7.4, -3.0), z - 18.4, 9.9 - z, 14 - X)                     # keeps the keys' roots in their place
    peg = both(between(x, -23.0, -19.3), np.abs(y) - 1.9, z - 18.4, 13.4 - z); peg = join(peg, both(hyp(x - 14.7, y - 13.75) - 2.0, 17.1 - z, z - 18.4))
    v = np.abs(y - SP_AT[1]); ribs = both(between(v, 8.9, 9.9), np.abs(x - SP_AT[0]) - 13.5, between(z, SP_AT[2] + SP[2] + .1, 18.4))
    low = both(between(X, *HOOK_X), y + 45); leg = both(low, between(z, 11.6, 18.4), between(l, -3.25, -2.5)); tooth = both(low, between(z, 11.6, 13.33), between(l, -3.25, -1.55), (l + 2.5 - (13.33 - z)) / 2 ** .5)
    d = join(d, both(join(lip, fill, block, press, peg, ribs), b + .05), leg, tooth)
    d = cut(d, both(np.abs((y - SP_AT[1] + 1.7) % 3.4 - 1.7) - .7, v - 7, 17 - X, between(z, 15.7, 17.6)))       # the voice
    d = join(d, np.where(y > 0, click(r, x, z), 9.))
    d = cut(d, both(np.min([words(x, y, n) for n in range(3)], 0), END - .4 - z))
    return cut(d, way, both(X - 4, z - SEAM - .8, y - 40, 24.9 - y))                                                 # and a slot for a fingernail
def holder(x, y, z):                     # carries the loudspeaker and the battery's upper edge, stands on the three brass posts, and the back presses on it
    a, b = x - SP_AT[0], y - SP_AT[1]; X, Y = np.abs(a), np.abs(b); lo = SP_AT[2] - .65
    plate = both(X - 14.4, Y - 11.4, between(z, lo, SP_AT[2])); plate = cut(plate, both(np.abs(X - 7.2) - 5.2, Y - 8.2))
    rim = both(X - 14.4, between(Y, 10.3, 11.4), between(z, lo, 13.0))
    left = both(between(x, -24.2, -14), between(y, np.where(x < -22, -1.4, -2.4), 2.6), between(z, lo, 13.3))
    up = both(hyp(x - 14.7, y - 13.75) - 2.9, y - 15.6, between(z, lo, 17.0)); down = both(between(x, 13.2, 17.1), between(y, -16.4, -7), between(z, lo, 17.85))
    shelf = both(between(x, -13, 12.5), between(y, -12.6, -9.5), between(z, lo, BAT_Z - .05))
    d = join(plate, rim, left, up, down, shelf)
    d = cut(d, both(X - SP[0] / 2 - .12, Y - SP[1] / 2 - .12, SP_AT[2] - z), both(cell(x, y, .3), BAT_Z - .05 - z), both(y + 14.3, x - 14.3, z - 9.6), both(np.abs(b) - 5, X - 13.2, 9.9 - z))
    for px, py in POSTS: d = cut(d, both(np.abs(x - px) - 2.05 if not py else hyp(x - px, y - py) - 2.05, z - POST - .05))
    d = cut(d, both(between(x, -19.2, -15.5), 12.4 - z))                                                       # wires pass here
    return cut(d, p.ROOM - .25 - hyp(x, y))

def turn(v): return np.array([-v[1], v[0], v[2]])      # from the board's own axes, as in make.py, to the ones of the case
PAIR = lambda tip: (lambda x, y, z: key(x, y, z, tip))
def keys(x, y, z):                       # four pairs, side by side; dots tell how far they reach
    out = np.full(np.broadcast(x, y, z).shape, 99.)
    for n, tip in enumerate(TIPS):
        for i in (-1, 1):
            X, Y = x - 5 - 15 * n, y - (0 if i > 0 else -36); d = key(X + 20, Y, z, tip)
            for k in range(n + 1): d = cut(d, both(hyp(X + 20 - 21.2 + 0 * k, Y + 16.6 + 1.5 * k) - .45, 12.5 - z))
            out = np.minimum(out, np.where(np.abs(X - .6) < 7.45, d, 99.))
    return out
PARTS = {
    'drop_front': (front, (-A, LOW, -LIP), (A, TOP, SEAM), .3, m.KEEP),
    'drop_back': (back, (-A, LOW, 8.4), (A, TOP, END), .235, m.FLIP),
    'drop_keys': (keys, (-3, -70, KEY_Z[0]), (57, 0, KEY_Z[1]), .15, m.KEEP),
    'drop_holder': (holder, (-25, -17, 9), (18, 16.7, 18), .2, m.KEEP),
}
def fits():
    d, box = m.disc, m.points; print(f'{2 * A - .5:.1f} x {TOP - LOW - .5:.1f} x {LIP + END:.1f}. Smallest distance in mm (below 0 = collision):')
    v = np.radians(-LEAN); g = box(-BAT[0] / 2, BAT[0] / 2, -BAT[1] / 2, BAT[1] / 2, BAT_Z, BAT_Z + BAT[2]); bat = np.array([g[0] * np.cos(v) - g[1] * np.sin(v) + BAT_AT[0], g[0] * np.sin(v) + g[1] * np.cos(v) + BAT_AT[1], g[2]])
    sp = box(SP_AT[0] - SP[0] / 2, SP_AT[0] + SP[0] / 2, SP_AT[1] - SP[1] / 2, SP_AT[1] + SP[1] / 2, SP_AT[2] + .05, SP_AT[2] + .05 + SP[2])
    pair = lambda *w: key(*w); parts = {'front': front, 'back': back, 'holder': holder, 'keys': pair}
    board = {'glass': d(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': d(0, 0, 23, 1.2, PCB), 'parts below the speaker': np.concatenate([d(0, 0, 16, PCB, 8.95), d(0, 0, 20, PCB, 7.8)], 1), 'USB port': turn(box(16.27, 23.8, -4.8, 4.8, PCB, USB)),
        '8-pin socket': turn(box(-10.45, 10.45, -19.9, -17.45, PCB, SOCKET)), 'sockets and plugs': np.concatenate([turn(box(-10.35, -2.65, 15.9, 20.15, PCB, SOCKET)), turn(box(2.95, 10.65, 15.9, 20.15, PCB, SOCKET))], 1),
        'brass posts': np.concatenate([d(a, b, 1.8, PCB, POST) for a, b in POSTS], 1), 'buttons of the board': np.concatenate([turn(box(-19.5, -14.7, 8.8, 13.8, PCB, SWITCH)), turn(box(-19.5, -14.7, -13.8, -8.8, PCB, SWITCH))], 1), 'microphones': np.concatenate([d(20.5 * np.cos(np.radians(a)), 20.5 * np.sin(np.radians(a)), 1.8, PCB, 8.75) for a in (120, 54)], 1)}
    things = {**board, 'USB plug': np.array([(1, 0, 0), (0, 0, 1), (0, 1, 0)]) @ box(-6, 6, 9.275 - 3.2, 9.275 + 3.2, 24, 40), 'battery': bat, 'loudspeaker': sp, 'motor': d(0, -36.5, 5, .7, 3.7)}
    way = np.array([(-6, -52.4, 7.8), (-12, -50.6, 7.8), (-13.4, -44, 7.8), (-13.6, -37, 7.6), (-16.8, -33.8, 7.6), (-17.2, -33.4, 12), (-18.0, -31, 14.8), (-17.8, -20, 14.9), (-18.6, -12, 14.9), (-17.4, -4, 15), (-17.4, 4, 15), (-17.6, 8, 15)]); way = np.concatenate([np.linspace(a, b, 12) for a, b in zip(way, way[1:])]); ball = np.random.default_rng(1).normal(size=(50, 3)); ball *= .8 / np.linalg.norm(ball, axis=1, keepdims=True)
    things['wire of the battery'] = (way[:, None] + ball[None]).reshape(-1, 3).T
    for name, pts in things.items(): print(f'  {name:26s}', '  '.join(f'{n} {f(*pts).min():6.2f}' for n, f in parts.items()), '' if name in ('battery', 'loudspeaker') else f'  battery {np.maximum(cell(*pts[:2]), np.maximum(BAT_Z - pts[2], pts[2] - BAT_Z - BAT[2])).min():.2f}')
    print(f'  speaker to battery {cell(*sp[:2]).min():.2f}, to USB port {16.27 - sp[1].max():.2f}, above it {END - 1.25 - sp[2].max():.2f}; battery to the back {END - PLATE - BAT_Z - BAT[2]:.2f}')
    boxes = {'back': ((-A, LOW, 8.4), (A, TOP, END), .3), 'holder': ((-25, -17, 9), (18, 16.7, 18), .25), 'keys': ((-A, -36, 7.9), (A, 0, 13.1), .2)}; skin = {n: o.skin(parts[n], *w) for n, w in boxes.items()}
    print('  part to part:', ', '.join(f'{a}-{b} {parts[b](*skin[a]).min():.2f}' for a, b in (('back', 'front'), ('holder', 'front'), ('keys', 'front'), ('holder', 'back'), ('keys', 'back'), ('keys', 'holder'))))
    pts = skin['back']; hinge = LOW + .8
    def at(deg, up=0.0):
        t = np.radians(deg); y, z = pts[1] - hinge, pts[2] - 14.4; return front(pts[0], hinge + y * np.cos(t) - z * np.sin(t), 14.4 + y * np.sin(t) + z * np.cos(t) + up)
    print('  back shut', f'{at(0).min():.2f}', '| swings open:', ' '.join(f'{v} deg {at(v).min():.2f}' for v in (1, 2, 4, 8, 12)), '| straight up at once', ' '.join(f'{v} mm {at(0, v).min():.2f}' for v in (.3, .6, 1, 1.5, 2)), '(below 0: the hooks hold)')
    pts = skin['keys']; pts = pts[:, pts[0] > 0]; pivot = (23.7, -11.5)
    def press(deg):
        t = np.radians(deg); X, Y = pts[0] - pivot[0], pts[1] - pivot[1]; k = pts[1] < -13; return (pivot[0] + X * np.cos(t) - Y * np.sin(t))[k], (pivot[1] + X * np.sin(t) + Y * np.cos(t))[k], pts[2][k]
    sw = turn(box(-19.5, -14.7, -13.8, -8.8, PCB, SWITCH, .3)); 
    for deg in (-4, -3, -2, -1, 0, 1): w = press(deg); print(f'  key pressed by {deg} deg: finger from the middle {hyp(w[0], w[1])[(w[2] < 9.4) & (np.abs(-w[0] * np.sin(np.radians(304)) + w[1] * np.cos(np.radians(304))) < .8)].min():.2f} (button {TIP}), front {front(*w).min():.2f}, holder {holder(*w).min():.2f}, battery {np.maximum(cell(w[0], w[1]), BAT_Z - w[2]).min():.2f}')
    ring = np.arange(60) / 9.55; n = 60; x = np.repeat(np.linspace(-24, 24, n), 60); y = EYE_Y + 1.9 * np.cos(np.tile(ring, n)); mid = 13.95 - 2.6 * S((np.abs(x) - 8.5) / 8); z = mid + 1.9 * np.sin(np.tile(ring, n))
    print(f'  chain with a 3.8 mm ring: front {front(x, y, z).min():.2f}, back {back(x, y, z).min():.2f}, to the board', ', '.join(f'{k} {min(eye(*w)[0].min(), 9):.2f}' for k, w in board.items() if eye(*w)[0].min() < 2))

if __name__ == '__main__':
    from multiprocessing import get_context
    for n in range(3): words(np.zeros(1), np.zeros(1), n)
    m.PARTS.update(PARTS)
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits)
        for line_ in pool.imap(m.build, [n for n in PARTS if not sys.argv[1:] or any(w_ in n for w_ in sys.argv[1:])]): print(line_, flush=True)
        after.get()
