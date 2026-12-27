#!/usr/bin/env python3
"""The pendant as a pebble: board, 1100 mAh battery, loudspeaker in its foot, two flush keys, and round 6 mm magnets instead of
pegs and latches. A cap on your chain completes its round back; without the cap it stands in the dock. Uses the tools in make.py.

    python3 pebble.py        build the parts and check that everything fits (with words: only parts with one of them in their name)

Marks behind the numbers: see make.py. Same axes: seen from the back, x right (USB-C side), y up, z from the glass to the wearer.
"""
import subprocess, sys, tempfile
from pathlib import Path
import numpy as np
import make as m
import necklace as k
import wear_now as w
import wear_battery as q
import dock as o
from make import hyp, cut, both, join, melt, round_both, between, rect

SPEAKER = (30.3, 7.0, 20.3)  # measured by its owner: across, high (its thickness), deep. It lies with its face to the ground
MAGNET = (6.0, 3.2)          # diameter measured by its owner, and it fits; length assumed, MEASURE: up to 3 mm goes in, thinner ones on something flat
MAG_R = MAGNET[0] / 2 + .05  # printed and tried by its owner: three dots hold best
LOUD = True                  # design: with a loudspeaker. lock.py and small.py also make one without
LOOSE = True                 # loose keys, held by strips. Without them the front has room for the springs of blades.py
PRONG, TRAVEL = (1.8, 3.2, 8.65), .65    # design: the strip's prong stands in a notch of the key, so that it can only go in so far. Before, nothing stopped a key: it sank in and held the button down
PINS = True                  # design: with the connector and two magnets on top. small.py has neither, its chain goes through it
HANGS = 30                   # design: the slots of the back's hooks go out to here
HUNG = 1                     # the back's hooks are above; -1: below, as in thin.py
SNUG = (.1, .15)             # design: room for the loudspeaker, on each side and above it. With .2 and .3 it was a little loose
EDGE_F, EDGE_B = 5.5, 4.5    # design: how round it is in front and behind
A, TOP, LOW, N = 27.9, 39.0, 39.4, 2.3   # design: the outline, a soft oval
FOOT = -34.4                 # design: cut flat here, so it stands
SP_Z, SP_Y = 1.8, FOOT + 2.0 # design: where the loudspeaker begins
DEEP = SP_Z + SPEAKER[2] + .3
END = DEEP + 1.4
CONN, CONN_Y, FACE_Z = o.CONN, o.CONN_Y, 11.0
HOLD_Z = FACE_Z + .2
BODY_R, SHOULDER = 26.0, 17.4            # design: behind the connector only this round part goes on; the cap fills the rest
BOSS, UP_AT, UP_H = 3.8, (18.1, 23.4), 1.4    # design: the magnets sit in short fat studs. They hold it sideways and cannot snap
DOWN_AT, DOWN_H, DOWN_R = (17.9, -22.2), 3.2, 3.8
HOOKS, HOOK = (74, 106), 3.4             # design: two wide hooks at the top of the back, stiff, they never bend
KEY = (3.5, 1.9, 7.8)        # design: half width, half height, middle of their holes
KEY_IS, PROUD = (3.4, 1.75), .9          # the keys themselves, a little smaller, so that they slide; they stand out
NUB = (7.15, 9.35)           # their tips pass behind the circuit board: the first ones hit its edge and never reached the button
NUBS = (22.4, 22.1, 21.8, 21.5)          # how far in the tip is. Where the button's own tip is was never measured (the drawing says 23), so there are four to try
KEY_OUT, STOP = 28.4, (25.55, 26.75)     # so far they go out, for the glass to pass; then a small strip from behind keeps them in
WIRE_Z = SP_Z + SPEAKER[2] / 2 - 3.0     # its wire leaves the loudspeaker in the middle of its side: room from here to the back
CLICK = (.27, 1.1, .8)       # a low ring around the lower studs: how high, how far from their end, how wide. It clicks into the front
TUNNEL_Z = HOLD_Z + CONN[2] + .9 + k.TUNNEL[1] / 2
TRAY, ROOM = q.TRAY, w.ROOM

# ================= the shape =================
def outline(x, y):                         # distance to a soft oval, cut flat below
    b = np.where(y > 0, TOP, LOW); u, v = np.abs(x) / A + 1e-6, np.abs(y) / b + 1e-6
    g = (u ** N + v ** N) ** (1 / N)
    slope = g ** (1 - N) * hyp(u ** (N - 1) / A, v ** (N - 1) / b)
    return round_both((g - 1) / slope, FOOT - y, 3.0)
def pebble(x, y, z):
    d = outline(x, y); front, back = -w.LIP - z, z - END
    s = np.maximum(round_both(d, front, EDGE_F), round_both(d, back, EDGE_B))
    c = 2 - 2 ** .5                        # no steeper than 45 degrees where it lies on the printer
    return np.maximum(s, np.maximum(d + EDGE_F * c + front, d + EDGE_B * c + back) / 2 ** .5)
def capped(x, y, by=0.0): return np.maximum(BODY_R + by - hyp(x, y), SHOULDER + by - y)     # below 0: where the cap is
def pair(x, y, at): return hyp(np.abs(x) - at[0], y - at[1])
def hooks(x, y, half): return np.min([np.abs(m.turned(x, y, a)[1]) for a in HOOKS], 0) - half
def at_keys(x, y, side=0): return [(*m.turned(x, y, a), s)[:2 + side] for a, s in zip(m.BTN_ANGLE, (1, -1))]     # side: to the middle of the pendant, away from cap and magnets

# ================= the pendant =================
def foot_(d, x, y, z):                     # room for the loudspeaker, its wire and its sound
    d = cut(d, both(np.abs(x) - SPEAKER[0] / 2 - SNUG[0], between(y, SP_Y, SP_Y + SPEAKER[1] + SNUG[1]), SP_Z - z), both(np.abs(x) - 8, between(y, SP_Y, -22), SP_Z - z))
    X = np.abs(x)                          # the loudspeaker's wire: from the middle of its side (either one), around the corner, over it, to the inside
    d = cut(d, both(between(X, 15, 17.4), between(y, SP_Y + 2.4, -25.2), WIRE_Z - z), both((X + y + 9.0) / 2 ** .5, between(X, 13, 17.4), -26 - y, WIRE_Z - z), both(between(X, 7, 14.9), between(y, -26, -23.9), WIRE_Z - z))
    mid = SP_Z + SPEAKER[2] / 2            # seven slots, and a flat channel, so that a table does not close them
    d = cut(d, both(rect(np.abs((x + 1.7) % 3.4 - 1.7), z - mid, .75, 6.5, .75), np.abs(x) - 11.5, y - SP_Y - 1), both(rect(x, z - mid, 60, 7.6), y - FOOT - .8))
    return d
def pins_(d, x, y, z):                     # room for connector and magnets on top
    deep = FACE_Z - CONN[2]                # the connector, its solder pins and their wires to the inside
    d = cut(d, both(rect(x, y - CONN_Y, CONN[0] / 2, CONN[1] / 2, .3), deep - z), both(np.abs(x) - 10.2, between(y, CONN_Y - 1.6, CONN_Y + 1.2), between(z, deep - 1.5, deep + 1)))
    d = cut(d, both(rect(x, z - deep - .2, 4.0, 1.7, .8), between(y, 20, CONN_Y)))
    up = pair(x, y, UP_AT)
    d = cut(d, both(up - BOSS - .15, FACE_Z - UP_H - z), both(up - MAG_R, FACE_Z - UP_H - MAGNET[1] - z))
    return d
def front(x, y, z):
    r, out = hyp(x, y), outline(x, y)
    d = np.maximum(pebble(x, y, z), z - DEEP)
    d = cut(d, both(capped(x, y), FACE_Z - z))
    d = cut(d, both(r - ROOM, -z), both(r - w.LIP_R - np.maximum(-z, 0), z - .1), both(q.pocket(x, y), TRAY[1] - z))
    d = cut(d, both(rect(y, z - m.USB_Z, 6.7, 3.9, 2.0), 20 - x))
    for a, c, s_ in at_keys(x, y, 1) if LOOSE else ():      # a key slides here; it goes in from inside, before the board
        tall = np.abs(z - KEY[2]) - KEY[1] - .2
        d = cut(d, both(np.abs(c) - KEY[0] - .2, tall, 23 - a), both(np.abs(c) - KEY[0] - 1.4, tall, between(a, 23, KEY_OUT)))
        d = cut(d, both(between(c * s_, .3, 4.8), between(a, *STOP), KEY[2] - z))
    for g in m.MIC_ANGLE:
        a, c = m.turned(x, y, g); d = cut(d, both(np.abs(c) - 4.6, between(z, 6.9, 10.3), 23 - a, out + 1.6))
        for b in (-8, 0, 8):
            a, c = m.turned(x, y, g + b); d = cut(d, np.maximum(hyp(c, z - 8.6) - .8, 23 - a))
    if PINS: d = pins_(d, x, y, z)
    down = pair(x, y, DOWN_AT)
    d = cut(d, both(down - DOWN_R - .15, DEEP - DOWN_H - .2 - z), both(down - MAG_R, DEEP - DOWN_H - .2 - MAGNET[1] - z))
    if LOUD: d = foot_(d, x, y, z)
    d = cut(d, both(between(np.abs(x), 12, DOWN_AT[0]), np.abs(y - DOWN_AT[1]) - DOWN_R - .15, DEEP - DOWN_H - .2 - z))
    d = cut(d, both(down - DOWN_R - .15 - CLICK[0], np.abs(z - DEEP + DOWN_H - CLICK[1]) - CLICK[2] / 2 - .1))
    d = cut(d, both(hooks(x, y, HOOK + .3), between(r, 24, HANGS), between(z, DEEP - 3.9, DEEP - 1.6), -y * HUNG))
    for g in (225, 315):                   # small marks inside. Drill 2 mm there when a wire to the ear or the jaw comes one day
        a, c = m.turned(x, y, g); d = cut(d, np.maximum(hyp(c, z - 9) - 1.0, both(a - 25.4, 23 - a)))
    return cut(d, both(np.abs(x) - 5, DEEP - .9 - z, y - FOOT - 1.0))              # to open it with a fingernail

def tray(x, y, z):                         # keeps board and battery apart; its low walls reach the back, which presses all of it together
    r = hyp(x, y); d = both(r - ROOM + .3, between(z, *TRAY))
    for x0, x1, y0, y1 in ((-12.0, -2.4, 15.0, 30.0), (2.4, 12.0, 15.0, 30.0), (-11.1, 10.7, -20.6, -16.9)):
        d = cut(d, rect(x - (x0 + x1) / 2, y - (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, .6))
    d = cut(d, both(np.abs(y) - 7.2, 22.8 - x), hyp(x - o.MOTOR_AT[0], y - o.MOTOR_AT[1]) - o.MOTOR[0] / 2 - .2)
    d = cut(d, both(np.abs(y - o.MOTOR_AT[1]) - 1.2, between(x, o.MOTOR_AT[0] - o.MOTOR[0] / 2 - 3, o.MOTOR_AT[0])))
    a = np.degrees(np.arctan2(y, np.abs(x)))
    return join(d, both(between(r, 22.95, ROOM - .3), np.minimum(np.abs(a - 52.5) - 7.5, np.abs(a + 65) - 12) * .4, between(z, TRAY[0], DEEP - .3)))

LETTERS = Path(__file__).parent / 'letters.npz'
def letters(words='Cauta Labs', wide=35.0, step=.1, apart=0, kept=LETTERS):      # distance to the letters, in mm; drawn once by macOS, then kept
    if not kept.exists():
        W, H = 1200, 200
        page = f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}"><rect width="{W}" height="{H}" fill="white"/><text x="{W // 2}" y="130" font-size="120" font-weight="500" letter-spacing="{apart}" font-family="Avenir Next" text-anchor="middle" fill="black">{words}</text></svg>'
        with tempfile.TemporaryDirectory() as t:
            (Path(t) / 'a.svg').write_text(page); subprocess.run(['sips', '-s', 'format', 'bmp', t + '/a.svg', '--out', t + '/a.bmp'], check=True, capture_output=True); b = (Path(t) / 'a.bmp').read_bytes()
        at, bw, bh, bits = (int.from_bytes(b[i:i + n], 'little', signed=True) for i, n in ((10, 4), (18, 4), (22, 4), (28, 2)))
        row = (bw * bits // 8 + 3) // 4 * 4; px = np.frombuffer(b, np.uint8, row * abs(bh), at).reshape(abs(bh), row)[:, :bw * bits // 8].reshape(abs(bh), bw, bits // 8)[..., :3].mean(-1)
        ink = (px if bh < 0 else px[::-1]) < 128; ys, xs = np.nonzero(ink); ink = ink[ys.min():ys.max() + 1, xs.min():xs.max() + 1]; mm = wide / ink.shape[1]
        ink = np.pad(ink, 1); edge = np.argwhere((ink[1:-1, 1:-1] != ink[:-2, 1:-1]) | (ink[1:-1, 1:-1] != ink[1:-1, :-2]) | (ink[1:-1, 1:-1] != ink[2:, 1:-1]) | (ink[1:-1, 1:-1] != ink[1:-1, 2:])) * mm
        size = np.array(ink.shape) * mm; gy, gx = np.arange(-1, size[0] + 1, step), np.arange(-1, size[1] + 1, step); d = np.empty((len(gy), len(gx)), np.float32)
        for i, v in enumerate(gy):
            near = edge[np.abs(edge[:, 0] - v) < 2.5]; d[i] = np.sqrt(((near[None] - np.stack([np.full(len(gx), v), gx], 1)[:, None]) ** 2).sum(-1).min(1)) if len(near) else 2.5
        inside = ink[np.clip((gy / mm).round().astype(int) + 1, 0, ink.shape[0] - 1)][:, np.clip((gx / mm).round().astype(int) + 1, 0, ink.shape[1] - 1)]
        np.savez_compressed(kept, d=np.where(inside, -d, d)[::-1].astype(np.float32), step=step)      # the first row is the lowest
    z = np.load(kept); return z['d'], float(z['step'])
def written(x, y, mid, *what, **how):
    d, step = letters(*what, **how); h, l = d.shape; u, v = np.clip(x / step + l / 2, 0, l - 1.001), np.clip((y - mid) / step + h / 2, 0, h - 1.001); i, j = u.astype(int), v.astype(int); a, b = u - i, v - j
    return (d[j, i] * (1 - a) + d[j, i + 1] * a) * (1 - b) + (d[j + 1, i] * (1 - a) + d[j + 1, i + 1] * a) * b + both(np.abs(x) - l * step / 2, np.abs(y - mid) - h * step / 2).clip(0)

def back(x, y, z):
    r = hyp(x, y)
    d = cut(both(pebble(x, y, z) + .05, DEEP + .02 - z), capped(x, y, -.05))
    down = pair(x, y, DOWN_AT); d = join(d, both(down - DOWN_R, between(z, DEEP - DOWN_H, DEEP + .5)))
    d = join(d, both(down - DOWN_R - CLICK[0] + np.abs(z - DEEP + DOWN_H - CLICK[1]) * .7, np.abs(z - DEEP + DOWN_H - CLICK[1]) - CLICK[2] / 2, 3.2 - down))      # round, so that it goes in and out again
    tooth = np.maximum(both(r - 25.6, between(z, DEEP - 3.6, DEEP - 1.9)), (r - 24.4 + z - DEEP + 1.9) / 2 ** .5)      # flat where it holds would need support: 45 degrees
    d = join(d, both(join(both(r - 24.5, between(z, DEEP - 3.6, DEEP + .5)), tooth), 22.9 - r, hooks(x, y, HOOK), -y * HUNG))
    d = cut(d, both(pair(x, y, DOWN_AT) - MAG_R, z - DEEP + DOWN_H - MAGNET[1]))
    return cut(d, both(written(x, y, 2.0), END - .45 - z))

def keys(x, y, z, tip=NUBS[0], marks=1):   # both of them where they sit; the upper one carries a small dot to feel, and lines say how long the tip is
    out, tall = outline(x, y) - PROUD, np.abs(z - KEY[2]) - KEY_IS[1]; d = np.full(np.broadcast(x, y, z).shape, 99.)
    for n, (a, c, s) in enumerate(at_keys(x, y, 1)):
        one = join(both(np.abs(c) - KEY_IS[0], 24.7 - a, round_both(out, tall, .8)), both(np.abs(c) - KEY_IS[0] - 1.1, tall, between(a, 24.55, 25.3)), both(np.abs(c) - 1.5, between(z, *NUB), between(a, tip, 25)))
        one = cut(one, both(between(c * s, PRONG[0] - .2, 9), between(a, STOP[0] + .05, STOP[1] - .1 + TRAVEL), PRONG[2] - .15 - z))
        for k in range(marks): one = cut(one, both(np.abs(a - 26.1 - .95 * k) - .3, between(c * s, -2.9, 1.0), KEY[2] + KEY_IS[1] - .4 - z))
        if not n: one = join(one, both(hyp(c, z - KEY[2]) - .8, out - .35, 27 - a))
        d = join(d, one)
    return d
def keys_to_try(x, y, z): return join(*(keys(x - 16 * n, y, z, tip, n + 1) for n, tip in enumerate(NUBS)))
def stops(x, y, z):                        # two small L that go in behind the keys' shoulders, from behind, before the back goes on
    r = lambda a: between(a, STOP[0] + .15, STOP[1] - .1)
    return np.min([join(both(between(c * s, .5, 4.6), r(a), between(z, KEY[2] + 2.5, DEEP - .2)), both(between(c * s, 3.7, 4.6), r(a), between(z, KEY[2] + .1, KEY[2] + 3.5)), both(between(c * s, *PRONG[:2]), r(a), between(z, PRONG[2], KEY[2] + 3.5))) for a, c, s in at_keys(x, y, 1)], 0)

# ================= the cap on the chain =================
def studs(d, x, y, z):                     # two magnets that look at the pendant
    up = pair(x, y, UP_AT); d = join(d, both(up - BOSS, between(z, HOLD_Z - UP_H, HOLD_Z + 1)))
    return cut(d, both(up - MAG_R, z - HOLD_Z + UP_H - MAGNET[1]))
def slots(d, x, y, z, more=0.0):           # the connector's other half and its solder pins
    end = HOLD_Z + CONN[2]
    return cut(d, both(rect(x, y - CONN_Y, CONN[0] / 2, CONN[1] / 2, .3), z - end), both(np.abs(x) - 10.2, np.abs(y - CONN_Y) - 1.7, between(z, end - 1, end + more)))
def cap(x, y, z):
    d = both(pebble(x, y, z), HOLD_Z - z, capped(x, y, .2))
    d = slots(studs(d, x, y, z), x, y, z, .4)
    wide = np.minimum(.25 * np.maximum(np.abs(x) - 17, 0), .5)
    d = cut(d, rect(y - CONN_Y - .1, z - TUNNEL_Z, k.TUNNEL[0] / 2 - .1, k.TUNNEL[1] / 2, 1.8) - wide)
    roof = TUNNEL_Z - k.TUNNEL[1] / 2 + .9     # where the chain comes out nothing carries a flat roof on the printer: there it is a gable
    return cut(d, both((np.abs(y - CONN_Y - .1) - 2.93 + roof - z) / 2 ** .5, z - roof - 1, CONN[0] / 2 + 1.0 - np.abs(x)))

# ================= the dock: its box is dock_base, as before =================
LEAN = np.radians(20); S, C = np.sin(LEAN), np.cos(LEAN)
UP = o.SPLIT + o.PLATE + C * TOP + S * FACE_Z + .5
REST = END + .25
def lean(x, b, u): return x, -S * b - C * (u - UP), C * b - S * (u - UP)
def stand_up(x, y, z): return x, -S * y + C * z, UP - C * y - S * z
def stand(x, b, u):
    x, y, z = lean(x, b, u); out = outline(x, y)
    column = np.maximum(round_both(np.abs(x) - 24.5, -10 - y, 6.0), HOLD_Z - z)
    column = np.maximum(column, b - 34 + (u - o.SPLIT) * .1)
    column = cut(column, both(np.maximum(out, -capped(x, y)) - .4, z - REST), both(z - REST, y - 12))
    step = both(np.abs(x) - 12, TOP + .3 - y, 5 - z, z - 20)
    d = round_both(o.foot(x, b), u - o.SPLIT - o.PLATE, 1.4)
    d = both(join(melt(d, column, 3.0), step), o.SPLIT - u, o.foot(x, b))
    d = cut(d, both(np.maximum(out, -capped(x, y)) - .4, between(z, -3, REST)), both(out - .4, between(z, -3, HOLD_Z)))
    d = slots(studs(d, x, y, z), x, y, z, 2.6)
    _, b0, u0 = stand_up(0, CONN_Y, HOLD_Z + CONN[2] + 1.0)
    d = cut(d, both(rect(x, b - b0, 5.0, 2.0, 1.0), u - u0))
    for px, pb in o.POSTS: d = cut(d, both(hyp(x - px, b - pb) - 2.1, u - o.SPLIT - 2.4))
    return d

# ================= first: a small piece to try magnets and loudspeaker =================
SIZES = (-.05, .0, .05, .10)               # added to the magnet's radius of 3.0 (1 to 4 dots); .05 is what the case has
def trial(x, y, z):
    d = round_both(rect(x, y, 19.5, 11.5, 3.0), between(z, 0, 4.2), .4)
    d = cut(d, both(np.abs(x) - SPEAKER[0] / 2 - SNUG[0], between(y, -9.6, -9.6 + SPEAKER[1] + SNUG[1])))
    for n, more in enumerate(SIZES):
        cx = (n - 1.5) * 9.4; d = cut(d, both(hyp(x - cx, y - 4.6) - 3.0 - more, 1.0 - z))
        for i in range(n + 1): d = cut(d, both(hyp(x - cx - (i - n / 2) * 1.7, y - 9.6) - .55, 3.4 - z))
    return d

BOX = o.BOX
NAME = {
    'pebble_front': (front, (-A, FOOT, -w.LIP), (A, TOP, DEEP), .29, m.KEEP),
    'pebble_tray': (tray, (-26, -26, TRAY[0]), (26, 26, DEEP), .265, m.KEEP),
    'pebble_back': (back, (-A, FOOT, DEEP - 4), (A, 27, END), .2, m.FLIP),
    'pebble_cap': (cap, (-A, 16, HOLD_Z - UP_H), (A, TOP, END), .22, m.FLIP),
    'pebble_keys': (keys_to_try, (-33, -24, 5), (32, 24, 10.5), .16, m.KEEP),
    'pebble_stops': (stops, (-29, -20, 7), (-17, 20, DEEP), .16, [[0, 0, 1], [0, 1, 0], [-1, 0, 0]]),
    'pebble_low_front': (lambda x, y, z: both(front(x, y, z), y + 14, 8.5 - z), (-A, FOOT, 8.5), (A, -14, DEEP), .21, m.KEEP),      # its lower end alone: does the back click, has the wire its room
    'pebble_low_back': (lambda x, y, z: both(back(x, y, z), y + 14), (-A, FOOT, DEEP - 4), (A, -14, END), .2, m.FLIP),
    'pebble_trial': (trial, (-20, -12, 0), (20, 12, 4.2), .2, m.KEEP),
    'pebble_stand': (stand, (-BOX[0], BOX[1], o.SPLIT), (BOX[0], BOX[2], 68), .32, m.KEEP),
}
m.PARTS.update(NAME)

def fits(skip=()):
    d, p = m.disc, m.points
    case = lambda *a: join(front(*a), tray(*a), back(*a)); with_cap = lambda *a: join(case(*a), cap(*a))
    half = lambda z0, z1: p(-CONN[0] / 2 + .2, CONN[0] / 2 - .2, CONN_Y - CONN[1] / 2, CONN_Y + CONN[1] / 2, z0, z1)
    bat = p(-q.BAT[0] / 2, q.BAT[0] / 2, q.MID - q.BAT[1] / 2, q.MID + q.BAT[1] / 2, TRAY[1] + .1, TRAY[1] + .1 + q.BAT[2])
    speaker = p(-SPEAKER[0] / 2, SPEAKER[0] / 2, SP_Y + SNUG[1] / 2, SP_Y + SNUG[1] / 2 + SPEAKER[1], SP_Z + .1, SP_Z + .1 + SPEAKER[2])
    mag = lambda at, z0: np.concatenate([d(s * at[0], at[1], MAGNET[0] / 2, z0, z0 + 3.0) for s in (-1, 1)], 1)
    pressed = lambda by: (lambda x, y, z: keys(x, y, z), None)
    last = lambda *a: keys(*a, NUBS[-1]); key = o.skin(last, (-33, -24, 5), (-16, 24, 10.5), .25); ang = np.where(key[1] > 0, m.BTN_ANGLE[0], m.BTN_ANGLE[1])
    moved = lambda by: np.stack([key[0] + by * np.cos(np.radians(ang)), key[1] + by * np.sin(np.radians(ang)), key[2]])
    strips = o.skin(stops, (-29, -20, 7), (-17, 20, DEEP), .25)
    turns = np.array([(15.3, -28.9), (16.3, -28), (16.2, -26.4), (14.2, -24.75), (8, -24.75), (6, -23)]); line = np.concatenate([np.linspace(p, q, 12) for p, q in zip(turns, turns[1:])]); ring_ = np.arange(12) / 1.91
    wire = np.stack([np.concatenate([np.repeat(side * line[:, 0], 24), ]) for side in (1,)] + [np.repeat(line[:, 1], 24), np.tile(np.concatenate([WIRE_Z + 1 + .6 * np.cos(ring_), WIRE_Z + 2.3 + .6 * np.cos(ring_)]), len(line))]); wire[1] += .6 * np.tile(np.sin(ring_), 2 * len(line))
    against = lambda f, g: (lambda *a: both(f(*a), g(*a)))
    body = np.concatenate([o.skin(front, (-A, FOOT, -w.LIP), (A, TOP, DEEP)), o.skin(back, (-A, FOOT, DEEP), (A, 27, END))], 1)
    ring = np.arange(60) / 9.55
    swing = lambda deg: (lambda x, y, z: front(x, 26 + (y - 26) * np.cos(deg) - (z - DEEP) * np.sin(deg), DEEP + (y - 26) * np.sin(deg) + (z - DEEP) * np.cos(deg)))
    tests = {'glass': (front, d(0, 0, m.GLASS_R, .05, m.GLASS_BACK)), 'circuit board': (case, d(0, 0, m.PCB_R, 1.2, m.PCB_BACK)),
        'USB-C port': (case, p(15.4, m.USB_X, -4.5, 4.5, m.PCB_BACK, 9.9)), 'USB-C plug': (case, p(24, 40, -6, 6, m.USB_Z - 3.2, m.USB_Z + 3.2)),
        '8-pin socket': (case, p(-10.6, 10.2, -20.1, -17.4, m.PCB_BACK, m.HEADER_TOP)), 'battery': (case, bat), 'battery against speaker': (lambda x, y, z: y - SP_Y - SPEAKER[1], bat),
        'plugs in SPK and BAT': (case, np.concatenate([p(-10.5, -3.4, 15.8, 21.2, 9, 14), p(3.4, 10.5, 15.8, 21.2, 9, 14)], 1)), 'battery plug pair': (case, p(-6.7, 6.7, 15.6, 21.4, 14.6, 20.6)),
        'loudspeaker': (case, speaker), 'loudspeaker against board': (lambda x, y, z: hyp(x, y) - m.GLASS_R, speaker), 'motor': (case, d(*o.MOTOR_AT, o.MOTOR[0] / 2, TRAY[1] - o.MOTOR[1], TRAY[1])),
        'magnets, pendant top': (front, mag(UP_AT, FACE_Z - UP_H - 3.1)), 'magnets, cap': (cap, mag(UP_AT, HOLD_Z - UP_H + .1)), 'magnets, pendant below': (front, mag(DOWN_AT, DEEP - DOWN_H - 3.3)), 'magnets, back': (back, mag(DOWN_AT, DEEP - DOWN_H + .1)),
        'connector in pendant': (front, half(FACE_Z - CONN[2], FACE_Z)), 'connector in cap': (cap, half(HOLD_Z, HOLD_Z + CONN[2])), 'connector in dock': (lambda *a: stand(*stand_up(*a)), half(HOLD_Z, HOLD_Z + CONN[2])),
        'keys, resting': (front, key), 'keys, pressed .9': (front, moved(-.9)), 'keys, out for the board': (front, moved(3.0)), 'glass past the open keys': (lambda x, y, z: hyp(x, y) - m.GLASS_R, moved(3.0)), 'keys against the board': (lambda x, y, z: both(hyp(x, y) - m.PCB_R, z - m.PCB_BACK), moved(-.9)),
        'strips in the front': (front, strips), 'strips against the keys': (last, strips), 'strips, keys pressed .6': (stops, moved(-.6)), 'strips against tray': (tray, strips), 'strips against back': (back, strips), 'wire of the loudspeaker': (front, wire),
        'front against back': (against(front, back), p(-29, 29, -35, 29, DEEP - 6, DEEP + 1, .2)), 'front against tray': (against(front, tray), p(-27, 27, -27, 27, 10, DEEP, .25)), 'tray against back': (against(tray, back), p(-27, 27, -27, 27, DEEP - 6, DEEP + 1, .2)),
        'cap against pendant': (against(case, cap), p(-29, 29, 15, 37, FACE_Z - 3, END + 1, .2)), 'back swings open, 6 deg': (swing(np.radians(-6)), o.skin(back, (-A, FOOT, DEEP - 4), (A, 27, END), .25)), 'back swings open, 12 deg': (swing(np.radians(-12)), o.skin(back, (-A, FOOT, DEEP - 4), (A, 27, END), .25)),
        'chain with a 3.8 mm ring': (cap, np.stack([np.repeat(np.linspace(-23, 23, 47), 60), np.tile(CONN_Y + .1 + 1.9 * np.cos(ring), 47), np.tile(TUNNEL_Z + 1.9 * np.sin(ring), 47)])),
        'pendant in the dock': (lambda *a: join(stand(*stand_up(*a)), o.base(*stand_up(*a))), body), 'pendant, half taken off': (lambda x, y, z: stand(*stand_up(x, y, z - 4)), body),
        'USB-C cable while docked': (lambda *a: join(stand(*stand_up(*a)), o.base(*stand_up(*a))), p(27, 75, -6.7, 6.7, m.USB_Z - 3.9, m.USB_Z + 3.9)),
        'stand against box': (lambda *a: both(stand(*a), o.base(*a)), p(-31, 31, -17, 41, 6, 11, .4))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, pts) in tests.items():
        if not any(w in name for w in skip): print(f'  {name:26s} {f(*pts).min():6.2f}')
    print(f'{2 * A:.1f} x {TOP - FOOT:.1f} x {w.LIP + END:.1f}; in the dock {stand_up(0, FOOT, 0)[2]:.0f} high')

if __name__ == '__main__':
    from multiprocessing import get_context
    letters()
    with get_context('fork').Pool(8) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, [n for n in NAME if not sys.argv[1:] or any(w in n for w in sys.argv[1:])]): print(line, flush=True)
        after.get()
