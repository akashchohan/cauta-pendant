#!/usr/bin/env python3
"""The pendant with the 1100 mAh battery and an 8-pin magnetic connector: one holder on your chain, one dock on the desk.
On the dock it stands on its head (the picture turns by itself) and charges. A side of the dock covers the pendant's own USB-C
port, so that never two chargers feed it at once. Uses the tools in make.py.

    python3 dock.py        build the parts and check that everything fits

The back is wear_battery_back.stl, unchanged. Marks behind the numbers: see make.py. Same axes as the pendant there; the dock is
made as it stands: x to the right, b to the back, u up.
"""
import numpy as np
import make as m
import necklace as k
import wear_now as w
import wear_battery as q
from make import hyp, cut, both, join, melt, round_both, between, rect

CONN = (30.5, 4.41, 5.5)    # width and height measured; depth assumed, MEASURE: without its solder pins
FIT = .0                    # printed and tried: the slot with two dots holds it. With .1 it was loose
PIN = 2.54                  # published: from one contact to the next
CONN_Y, FACE_Z = 29.9, 12.8 # design: its middle, and where the two halves meet
PEG = (CONN[0] / 2 + 2.8, 1.5, 4.6)      # design: from the middle, radius, length. They carry the weight, not the magnets
WIDE, TOP = PEG[0] + 3.0, CONN_Y + PEG[1] + 2.4
STEEP = 1.4                 # design: the hill's underside grows 1.4 out for 1 up: still without supports
MOTOR = (10.0, 3.0)         # assumed, measure: the round motor alone, taken off its small board: width and thickness
MOTOR_AT = (0.5, 1.0)       # design: over the flat chips
LATER, LATER_Z = (45, 135), 16.0         # design: free corners inside, beside the battery, just below the chain's holder
WALL, DEEP, END = q.WALL, q.DEEP, q.DEEP + w.BACK

def slot(x, y, z, z0, z1): return both(rect(x, y - CONN_Y, CONN[0] / 2 + FIT, CONN[1] / 2 + FIT, .3), between(z, z0, z1))
def pegs(x, y, z, r, z0, z1): return both(hyp(np.abs(x) - PEG[0], y - CONN_Y) - r, between(z, z0, z1))
def hill(x, y, less=0.0): return rect(x, y - TOP + 10, WIDE - less, 10 - less, 5.0)

# ================= on the pendant =================
def front(x, y, z):                        # wear_battery's front, with the connector's hill in place of the chain's
    r = hyp(x, y)
    d = both(q.outside(x, y, z), m.polygon(r, z, [(-99, -w.LIP), (WALL - .8, -w.LIP), (WALL + 60, 60), (-99, 60)]))
    crest = round_both(hill(x, y), between(z, -5, FACE_Z), .6)
    crest = np.maximum(crest, (r - WALL - STEEP * (z + w.LIP)) / (1 + STEEP ** 2) ** .5)
    d = both(np.where(z < FACE_Z, melt(d, crest, 2.0), join(d, crest)), z - DEEP, -w.LIP - z)
    d = cut(d, both(r - w.ROOM, -z), both(r - w.LIP_R - np.maximum(-z, 0), z - .1), both(q.pocket(x, y), q.TRAY[1] - z))
    d = cut(d, both(rect(y, z - m.USB_Z, 6.7, 3.9, 2.0), 20 - x))
    for a in m.BTN_ANGLE:
        o, c = m.turned(x, y, a); d = cut(d, np.maximum(hyp(c, z - m.BTN_Z) - 2.0, -o))
    for a in m.MIC_ANGLE:
        for b in (-8, 0, 8):
            o, c = m.turned(x, y, a + b); d = cut(d, np.maximum(hyp(c, z - 8.8) - 0.8, -o))
    deep = FACE_Z - CONN[2] - FIT
    d = cut(d, slot(x, y, z, deep, 99), pegs(x, y, z, PEG[1] + .2, FACE_Z - PEG[2] - .4, 99))
    d = cut(d, both(np.abs(x) - 10.2, between(y, CONN_Y - 1.6, CONN_Y + 1.2), between(z, deep - 1.5, deep + 1)))    # its solder pins, bent flat
    d = cut(d, both(rect(x, z - deep - .2, 4.0, 1.7, .8), between(y, 20, CONN_Y)))                                 # their wires, to the inside
    d = cut(d, both(q.bead(r, z, q.HOLD_Z) - .1, q.near(x, y, q.HOLD, w.WIDE + 2)), both(q.bead(r, z, q.SHUT_Z) - .1, q.near(x, y, q.SHUT, w.WIDE + 2)))
    for a in LATER:                        # small marks. Drill 2 mm there when a wire to the ear or the jaw comes one day
        o, c = m.turned(x, y, a); d = cut(d, np.maximum(hyp(c, z - LATER_Z) - 1.0, 26.05 - o))
    return cut(d, both(np.abs(x) - 4, DEEP - .9 - z, y))

def tray(x, y, z):                         # wear_battery's tray, with a hole for the motor
    at = hyp(x - MOTOR_AT[0], y - MOTOR_AT[1])
    way = both(np.abs(y - MOTOR_AT[1]) - 1.2, between(x, MOTOR_AT[0] - MOTOR[0] / 2 - 3, MOTOR_AT[0]))             # its wires
    return cut(q.tray(x, y, z), at - MOTOR[0] / 2 - .2, way)

# ================= on the chain =================
HOLD_Z = FACE_Z + .2
TUNNEL_Z = HOLD_Z + CONN[2] + FIT + 1.2 + k.TUNNEL[1] / 2
HOLD_END = TUNNEL_Z + k.TUNNEL[1] / 2 + 1.0
LOW = WALL + .4
def holder(x, y, z):
    d = round_both(np.maximum(hill(x, y, .1), LOW - y), between(z, HOLD_Z, HOLD_END), .7)
    tip = hyp(hyp(np.abs(x) - PEG[0], y - CONN_Y), np.maximum(HOLD_Z - PEG[2] + PEG[1] - z, 0)) - PEG[1]
    d = join(d, both(tip, z - HOLD_Z - 2))
    back = HOLD_Z + CONN[2] + FIT
    d = cut(d, slot(x, y, z, 0, back), both(between(np.abs(x), 2.7, 10.2), np.abs(y - CONN_Y) - 1.4, between(z, back - 1, back + .7)))  # contacts 1, 2, 3 joined here
    wide = np.minimum(.2 * np.maximum(np.abs(x) - 15, 0), .15)
    return cut(d, rect(y - CONN_Y - .15, z - TUNNEL_Z, k.TUNNEL[0] / 2 - .1, k.TUNNEL[1] / 2, 1.6) - wide)

def trial(x, y, z):                        # a small piece of the pendant, to try your connector in ten minutes
    d = both(round_both(hill(x, y), between(z, FACE_Z - CONN[2] - 1.6, FACE_Z), .6), LOW - .8 - y)
    d = cut(d, slot(x, y, z, FACE_Z - CONN[2] - FIT, 99), pegs(x, y, z, PEG[1] + .2, FACE_Z - PEG[2] - .4, 99))
    return cut(d, both(np.abs(x) - 10.2, np.abs(y - CONN_Y) - 1.4, z - FACE_Z + 1))

TRY = (.05, .0, -.05, -.10)                # free space around the connector in the four slots, marked with 1 to 4 dots. FIT = .1 was loose
def sizes(x, y, z):                        # four slots, each a little tighter: which one grips?
    step, deep = CONN[1] + 1.9, CONN[2] + .1
    high = len(TRY) * step + 1.7
    d = round_both(rect(x + 2.6, y, CONN[0] / 2 + 4.4, high / 2, 2.0), between(z, 0, deep + 1.0), .4)
    for n, fit in enumerate(TRY):
        at = y - (len(TRY) / 2 - .5 - n) * step
        d = cut(d, both(rect(x, at, CONN[0] / 2 + fit, CONN[1] / 2 + fit, .3), 1.0 - z), both(np.abs(x) - 10.2, np.abs(at) - 1.4))
        for k_ in range(n + 1): d = cut(d, both(hyp(x + CONN[0] / 2 + 2.3 + 1.7 * (k_ // 2), at - (.9 if k_ % 2 == 0 else -.9)) - .55, deep - z))
    return d

# ================= on the desk =================
CABLE = 4.0                 # assumed, MEASURE: how thick your cut USB-A cable is, with its skin. The hole is .5 wider
LEAN = np.radians(20)
S, C = np.sin(LEAN), np.cos(LEAN)
SPLIT, PLATE = 8.0, 3.0     # design: the box ends here, the stand's foot is so thick
UP = SPLIT + PLATE + C * TOP + S * FACE_Z + .5      # middle of the glass above the desk
BOX = (31.0, -17.0, 41.0)   # design: half width, front, back
MID_B, HALF_B = (BOX[1] + BOX[2]) / 2, (BOX[2] - BOX[1]) / 2
POSTS = [(sx * 24.5, b) for sx in (-1, 1) for b in (BOX[1] + 6.5, BOX[2] - 6.5)]
REST = END + .25            # the pendant's back leans on this
CHEEK = (WALL + .5, WALL + 3.0)

def lean(x, b, u): return x, -S * b - C * (u - UP), C * b - S * (u - UP)          # from the desk to the pendant's own axes
def stand_up(x, y, z): return x, -S * y + C * z, UP - C * y - S * z               # and back
def foot(x, b, less=0.0): return rect(x, b - MID_B, BOX[0] - less, HALF_B - less, 12 - less)

def stand(x, b, u):
    x, y, z = lean(x, b, u)
    column = np.maximum(round_both(np.abs(x) - WIDE - .5, -10 - y, 6.0), HOLD_Z - z)
    column = np.maximum(column, b - 34 + (u - SPLIT) * .1)                         # its back: nearly upright
    column = cut(column, both(q.outside(x, y, 99 * np.ones_like(z)) - .4, z - REST))            # the pendant itself
    column = cut(column, both(z - REST, y - 12))
    wall = np.maximum(between(x, *CHEEK), round_both(between(z, 2.5, REST + 3), -9.5 - y, 5.0))
    rib = both(between(x, 15, CHEEK[1]), between(z, REST, REST + 3), -9.5 - y)
    wall = cut(wall, both(between(y, 9.0, 18.0), between(z, 5.2, 12.6)))            # one microphone hears through here
    step = both(np.abs(x) - 12, TOP + .3 - y, 5 - z, z - 20)                       # carries the hill, if a peg should break
    d = round_both(foot(x, b), u - SPLIT - PLATE, 1.4)
    d = both(join(melt(d, column, 3.0), rib, wall, step), SPLIT - u, foot(x, b))
    d = cut(d, both(q.outside(x, y, 99 * np.ones_like(z)) - .4, between(z, -3, REST)), both(hill(x, y, -.3), between(z, -3, HOLD_Z)))
    back = HOLD_Z + CONN[2] + FIT
    d = cut(d, slot(x, y, z, 0, back), pegs(x, y, z, PEG[1] + .1, 0, HOLD_Z + 6.0))
    d = cut(d, both(np.abs(x) - 10.2, np.abs(y - CONN_Y) - 1.7, between(z, back - 1, back + 2.6)))                   # solder pins
    _, b0, u0 = stand_up(0, CONN_Y, back + 1.0)
    d = cut(d, both(rect(x, b - b0, 5.0, 2.0, 1.0), u - u0))                                                         # their two wires go down
    for px, pb in POSTS: d = cut(d, both(hyp(x - px, b - pb) - 2.1, u - SPLIT - 2.4))
    return d

INNER = BOX[2] - 1.8
def base(x, b, u):                         # the box under it: the cable comes in, and coins make it heavy
    d = both(foot(x, b), between(u, 0, SPLIT))
    d = np.maximum(d, (foot(x, b) + .8 - u) / 2 ** .5)
    d = cut(d, both(foot(x, b, 1.8), 1.4 - u))
    for n, side in enumerate((-1, 1, -1)):                                       # the cable winds past three posts, so that a pull never reaches the solder
        d = join(d, round_both(hyp(x - side * (CABLE / 2 + 1.0), b - (INNER - 8 - 9 * n)) - 1.9, between(u, 1, SPLIT - .4), .4))
    for px, pb in POSTS: d = join(d, round_both(hyp(x - px, b - pb) - 2.0, between(u, 1, SPLIT + 2.1), .4))
    hole = hyp(x, u - 1.6 - CABLE / 2) - CABLE / 2 - .25
    d = cut(d, both(hole, INNER - 1 - b))
    return d

def pins(x, y, z):                         # four round pegs for the dock, two to spare; printed lying, with a flat side
    n = np.abs(np.abs(x) - 5) - 2.5
    return both(round_both(hyp(n, z - 1.2) - PEG[1], np.abs(y) - (PEG[2] + 5.6) / 2, .5), -z)

NAME = {
    'pogo_front': (front, (-29, -27, -w.LIP), (29, 35, DEEP), 0.29, m.KEEP),
    'pogo_tray': (tray, (-26, -26, q.TRAY[0]), (26, 26, q.HOLD_Z + 1.2), 0.265, m.KEEP),
    'pogo_holder': (holder, (-22, 26, 7), (22, 35, HOLD_END), 0.22, m.FLIP),
    'pogo_trial': (trial, (-22, 25, FACE_Z - CONN[2] - 1.6), (22, 35, FACE_Z), 0.22, m.KEEP),
    'pogo_sizes': (sizes, (-23, -15, 0), (18, 15, CONN[2] + 1.1), 0.2, m.KEEP),
    'dock_stand': (stand, (-BOX[0], BOX[1], SPLIT), (BOX[0], BOX[2], 62), 0.32, m.KEEP),
    'dock_base': (base, (-BOX[0], BOX[1], 0), (BOX[0], BOX[2], SPLIT + 2.2), 0.3, m.KEEP),
    'dock_pegs': (pins, (-9, -6, 0), (9, 6, 3), 0.16, m.KEEP),
}
m.PARTS.update(NAME)

def skin(f, lo, hi, h=.45):                # the points inside a part
    p = np.stack(m.points(lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], h)); return p[:, f(*p) < -.02]

def fits():
    d, p = m.disc, m.points
    all_ = lambda *a: join(front(*a), tray(*a), q.back(*a))
    half = lambda z0, z1: p(-CONN[0] / 2 + .2, CONN[0] / 2 - .2, CONN_Y - CONN[1] / 2, CONN_Y + CONN[1] / 2, z0, z1)
    bat = p(-q.BAT[0] / 2, q.BAT[0] / 2, q.MID - q.BAT[1] / 2, q.MID + q.BAT[1] / 2, q.TRAY[1] + .1, q.TRAY[1] + .1 + q.BAT[2])
    pendant = np.concatenate([skin(front, (-29, -27, -w.LIP), (29, 35, DEEP)), skin(q.back, (-29, -27, DEEP), (29, 27, END))], 1)
    a_ = np.arange(40) / 6.3; cable = np.stack([np.tile(np.cos(a_) * CABLE / 2, 5), np.repeat(np.linspace(INNER - .5, BOX[2] + 5, 5), 40), np.tile(1.6 + CABLE / 2 + np.sin(a_) * CABLE / 2, 5)])
    plug = p(24, 40, -6, 6, m.USB_Z - 3.2, m.USB_Z + 3.2)
    tests = {'glass': (front, d(0, 0, m.GLASS_R, .05, m.GLASS_BACK)), 'circuit board': (all_, d(0, 0, m.PCB_R, 1.2, m.PCB_BACK)),
        'USB-C port': (all_, p(15.4, m.USB_X, -4.5, 4.5, m.PCB_BACK, 9.9)), 'USB-C plug': (all_, plug), 'battery': (all_, bat),
        '8-pin socket': (all_, p(-10.6, 10.2, -20.1, -17.4, m.PCB_BACK, m.HEADER_TOP)),
        'plugs in SPK and BAT': (all_, np.concatenate([p(-10.5, -3.4, 15.8, 21.2, 9, 14), p(3.4, 10.5, 15.8, 21.2, 9, 14)], 1)),
        'motor': (all_, d(*MOTOR_AT, MOTOR[0] / 2, q.TRAY[1] - MOTOR[1], q.TRAY[1])), 'motor above the chips': (lambda x, y, z: z - m.CHIPS, d(*MOTOR_AT, 1, q.TRAY[1] - MOTOR[1], q.TRAY[1])),
        'connector in pendant': (front, half(FACE_Z - CONN[2], FACE_Z)), 'connector in holder': (holder, half(HOLD_Z, HOLD_Z + CONN[2])),
        'connector in dock': (lambda *a: stand(*stand_up(*a)), half(HOLD_Z, HOLD_Z + CONN[2])),
        'front against tray': (lambda *a: both(front(*a), tray(*a)), p(-27, 27, -27, 27, 10, 18, .25)), 'front against back': (lambda *a: both(front(*a), q.back(*a)), p(-29, 29, -29, 29, DEEP - 6, DEEP + 1, .25)),
        'holder against pendant': (all_, skin(holder, (-22, 26, 7), (22, 35, HOLD_END), .3)),
        'chain with a 3.8 mm ring': (holder, np.stack([np.repeat(np.linspace(-19, 19, 39), 60), np.tile(CONN_Y + .15 + 1.9 * np.cos(np.arange(60) / 9.55), 39), np.tile(TUNNEL_Z + 1.9 * np.sin(np.arange(60) / 9.55), 39)])),
        'pendant in the dock': (lambda *a: join(stand(*stand_up(*a)), base(*stand_up(*a))), pendant),
        'pendant, half taken off': (lambda x, y, z: stand(*stand_up(x, y, z - 4)), pendant),
        'cable in its hole': (base, cable),
        'a later wire to the battery': (lambda x, y, z: both(np.abs(x) - q.BAT[0] / 2, np.abs(y - q.MID) - q.BAT[1] / 2), np.stack([np.cos(np.radians(LATER)) * 24.7, np.sin(np.radians(LATER)) * 24.7, [LATER_Z] * 2])),
        'later marks: wall left': (lambda x, y, z: -front(x, y, z), np.stack([np.cos(np.radians(LATER)) * 25.35, np.sin(np.radians(LATER)) * 25.35, [LATER_Z] * 2])),
        'stand against box': (lambda *a: both(stand(*a), base(*a)), p(-31, 31, -17, 41, 6, 11, .4))}
    print('Smallest distance in mm (below 0 = collision):')
    for name, (f, pts) in tests.items(): print(f'  {name:26s} {f(*pts).min():6.2f}')
    print(f'  {"a cable while docked":26s} {stand(*stand_up(*plug)).min():6.2f}   (must be below 0: the dock is in its way)')
    print(f'Pendant {2 * (q.POCKET[0] + q.SKIN):.1f} x {WALL + TOP:.1f} x {w.LIP + END:.1f}; holder {2 * WIDE:.1f} wide, ends {HOLD_END - END:.1f} behind the back; dock {2 * BOX[0]:.0f} x {BOX[2] - BOX[1]:.0f}, with the pendant {stand_up(0, -WALL, 0)[2]:.0f} high')

if __name__ == '__main__':
    from multiprocessing import get_context
    with get_context('fork').Pool(6) as pool:
        after = pool.apply_async(fits)
        for line in pool.imap(m.build, NAME): print(line, flush=True)
        after.get()
