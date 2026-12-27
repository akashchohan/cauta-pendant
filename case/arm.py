#!/usr/bin/env python3
"""The smooth drop for neck, desk and upper arm in one: a strap of 20 mm goes through a tunnel in its back, so from the front nothing of it is seen.

    python3 arm.py          build the parts and check that everything fits (with words: only parts with one of them in their name)

Instead of smooth.py's front and back; board, keys, holder, loudspeaker and battery stay. The back is 3.9 mm deeper. In it are the tunnel and, above it,
a place for a pulse sensor (MAX30102 on a board of 18 x 13 mm, its pins cut off). On the neck the chain locks the case. On the arm two pins stand in the
chain's holes. Same axes as in smooth.py: x and y seen from behind, z to the skin. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
import drop as d
import smooth as s
from drop import S, SP, SP_AT, BAT, BAT_Z, POSTS, EYE_Y, EYE, eye, plug, click, cell
from smooth import FOOT, LIP, WALL, SEAM, TONGUE, LEDGE
from make import both, cut, join, hyp, between, rect

IN, END = 18.2, 23.4                     # design: where the back begins above the battery, and where it ends
ROWS, STRAP = ((-10.1, 21.2, 19.8), (-44.4, 11.0, 10.0)), (18.9, 21.6)      # design: the tunnels, middle and width; the strap for each, as its owner measured. The small one is for running: the battery makes the lower end heavy. From where to where they go in depth
SENSOR, SENSOR_AT = (18.8, 14.8), (0.0, 9.5)         # its board is 18 x 13 (the shop); others of its kind have up to 18.4 x 14.4
FACE, LOOK = .8, (7.6, 5.4)              # design: the wall before the sensor, the hole it looks through
TAB, EAR = 17.3, (47.5, 7.0)             # design: beside the chain's holes the front reaches further back: the pins press against this
PIN_IN, HEAD = 11.0, .9                  # design: so far in the pins reach; so far they stand out
LINES = (('Cauta Labs', 36.0, -3.6, 1, .15, 10), ('Founder', 21.0, -12.8, 2, .13, 12), ('Akash Chohan', 33.0, -20.9, 3, .13, 10))
FLOOR = 2.1                              # design: what the pins press on in the back

TOE = -55.15                             # the tongue's lower end. While it is printed seven small ties carry it: without them it would begin in the air

def body(x, y, z, l):
    low, foot = S((-y - 22) / 32), S((-y - 40) / 15)
    return np.maximum(s.edge(l, -LIP - z, 3.4 + 3.6 * low, 7.0 + 1.5 * low, 3.5 - 1.2 * low, foot), s.edge(l, z - END, 6.5, 7.9, 2.2, foot))
def words(x, y, n):
    text, wide, at, f, bold, apart = LINES[n]; return p.written(x, y, at, text, wide, apart=apart, kept=p.LETTERS.with_name(f'letters_arm_{f}.npz')) - bold
def tab(x, y, z, l, more=0.0): a, e = m.turned(np.abs(x), y, EAR[0]); return both(np.abs(e) - EAR[1] - more, 9 - a, z - TAB - more, -l - WALL - more)
def front(x, y, z):
    l = s.outline(x, y); ears = both(tab(x, y, z, l), body(x, y, z, l), SEAM - .6 - z)
    return join(s.front(x, y, z), cut(ears, eye(x, y, z)[0]))
def nook(x, y, z, more=0.0):             # beside the pin: here its spring catches
    X = np.abs(x); return both(between(X, 11.2, 13.7), y - EYE_Y + 1.5, EYE_Y - 2.9 - more - y, between(z, 10.4, 12.9))
def pin(x, y, z):                        # its lower side follows the hole's floor, so it can go in no further than it should
    X, l = np.abs(x), s.outline(x, y); way, mid = eye(x, y, z); f = both(way + .15, z - 13.3, PIN_IN - X, l - HEAD)
    f = both(f, (PIN_IN + .6 - X + np.maximum(np.abs(y - EYE_Y) - 1.2, 0)) / 1.42 - .4)
    f = cut(f, both(np.abs(y - EYE_Y + 1.05) - .3, X - 18.4))                                                  # this slit makes a spring of one side
    bump = both(between(X, 11.5, 13.4), y - EYE_Y + 1.6, EYE_Y - 2.68 - y + .55 * np.maximum(np.abs(X - 12.5) - .3, 0), between(z, 11.0, 12.3))
    grip = both(between(l, .15, .55), np.abs(y - EYE_Y) - 9, 9.95 - z, z - 10.4)                               # for a fingernail
    return cut(join(f, bump), grip)
def tunnels(x, y, z, l):
    out = []
    for at, wide, _ in ROWS:
        high = rect(y - at, z - (STRAP[0] + STRAP[1]) / 2, wide / 2, (STRAP[1] - STRAP[0]) / 2, .8)
        out += [high, both(np.abs(y - at) - wide / 2, STRAP[0] + .8 - z, -1.3 - body(x, y, np.full_like(z, STRAP[1]), l))]      # no thin edge where the strap comes out
    return join(*out)
def bay(x, y, z):                        # the sensor comes from inside and looks out; its wires go straight to the header beside it
    X, Y = np.abs(x - SENSOR_AT[0]), y - SENSOR_AT[1]; out = z - END + FACE; look = END - FACE - z
    return join(both(rect(X, Y, SENSOR[0] / 2, SENSOR[1] / 2, .8), out), both(rect(X, Y, LOOK[0] / 2 - .5 * look, LOOK[1] / 2 - .5 * look, .8) / 1.2, look - .1))
def back(x, y, z, sensor=True):
    x, y, z = np.broadcast_arrays(x, y, z); r, l, X = hyp(x, y), s.outline(x, y), np.abs(x); b = body(x, y, z, l); s2 = 2 ** .5
    f = cut(both(b, SEAM + .02 - z), both(l + 1.35, z - IN), tab(x, y, z, l, .2))
    inside = np.maximum(np.maximum(l + WALL + .15, -55.4 + LEDGE + .1 - y), np.where(y > -4, r - p.ROOM + .15, -9.))
    lip = both(inside, -inside - 1.1, between(z, 13.33, IN + .1), b + .8); lip = cut(lip, both(between(y, -34.5, -12), 14 - X), both(cell(x, y, .25), z - 99), both(X - TONGUE - 1.2, y + 50))
    fill = both(s.window(y, .15), between(z, s.CAP_Z[1] + .3, SEAM + .1), b, -l - 2.6, 14 - X)
    way, mid = eye(x, y, z); flat = IN + .1
    block = both(between(y, 15.9 - .84 * np.maximum(z - 11.2, 0) + .84 * np.maximum(11.2 - z, 0), 24.6), r - 24.6, np.maximum(mid - EYE[1] / 2 - FLOOR, np.where(X < 7.2, 11.2, 8.1)) - z, z - flat, b + .6); block = cut(block, both(plug(x, z), 23.6 - y), both(y - 13.3, X - 15.6, z - 17.2), both(hyp(x - 14.7, y - 13.75) - 3.2, y - 15.9, z - 17.3))
    for v in (120, 54): a, e = m.turned(x, y, v); block = cut(block, both(np.abs(e) - 2.3, 18 - a, z - 9.4))    # the microphones hear past it
    peg = both(between(x, -23.0, -19.3), y - 1.9, (-1.9 - y - (z - 13.4)) / s2, z - flat, 13.4 - z); peg = join(peg, both(hyp(x - 14.7, y - 13.75) - 2.0, 17.1 - z, z - flat))
    hold = both(between(X, 20.0, 22.0), y + 16.2, (-18.6 - y - (z - 13.25)) / s2, between(z, 13.25, flat), l + 2.0)
    v = np.abs(y - SP_AT[1]); ribs = both(between(v, 8.9, 9.9), np.abs(np.abs(x - SP_AT[0]) - 11.8) - 1.8, between(z, SP_AT[2] + SP[2] + .1, flat))
    wide = X - TONGUE; tongue = join(both(wide, between(y, -54.1, -52.75), between(z, 11.35, flat)), both(wide, between(y, TOE, -52.75), between(z, 11.35, 13.0)), both(wide, y + 52.75 - .3 * np.maximum(z - 17.75, 0), -54.1 - y, between(z, 14, flat)))
    tongue = both(tongue, l + WALL + .32)
    f = join(f, both(join(lip, fill, block, peg, hold, ribs), b + .05), tongue)
    f = cut(f, both(np.abs((y - SP_AT[1] + 1.7) % 3.4 - 1.7) - .7, v - 7.6, 17 - X, between(z, 15.7, 17.6)))
    f = join(f, np.where(y > 0, click(r, x, z), 9.))
    f = cut(f, tunnels(x, y, z, l), both(np.min([words(x, y, n) for n in range(3)], 0), -s.DEEP - b, 19.5 - z))
    f = cut(f, way, nook(x, y, z), both(X - 4, z - SEAM - .8, y - 40, 24.9 - y))
    return cut(f, bay(x, y, z)) if sensor else f
def crutch(x, y, z):                     # only for the printer, as in smooth.py
    X = np.abs(x); high = (y - FOOT) / 62; edge_ = IN - .4; fin = both(between(X, 14.0, 14.9), between(y, FOOT, FOOT + 62), z - edge_, edge_ - 27 * (1 - high) - 3 - z); fin = np.maximum(fin, .35 - back(x, y, z))
    small = both(between(X, 14.2, 14.7), np.abs((y + 1.0) % 9 - 4.5) - .5, between(z, edge_ - 1, edge_ + .6), y - FOOT - 60, FOOT + 12 - y)
    return join(fin, small, both(X - 14.9, between(y, FOOT, TOE - .3), between(z, -8, 14.6)), both(np.abs((x + 1.8) % 3.6 - 1.8) - .27, X - 11.3, between(y, TOE - .5, TOE + .1), between(z, 11.9, 12.6)))
def back_printed(x, y, z): return join(back(x, y, z), crutch(x, y, z))
def blank(x, y, z):                      # closes the sensor's window as long as there is no sensor
    X, Y = np.abs(x - SENSOR_AT[0]), y - SENSOR_AT[1]; look = END - FACE - z
    return join(both(rect(X, Y, SENSOR[0] / 2 - .12, SENSOR[1] / 2 - .12, .8), between(z, 19.4, END - FACE - .1)), both(rect(X, Y, LOOK[0] / 2 - .2 - .5 * look, LOOK[1] / 2 - .2 - .5 * look, .8) / 1.2, between(z, END - FACE - .2, END - .05)))
def pins(x, y, z):                       # two pairs, side by side
    out = 99.
    for n in (0, 1):
        for i in (-1, 1): X = x + i * 0 - 0; out = np.minimum(out, np.where((X * i > 5) & (np.abs(y - n * 12 - EYE_Y) < 6), pin(X, y - n * 12, z), 99.))
    return out
def slider(x, y, z):                     # for a strap that does not stick to itself: up through one slot, down through the other
    f = m.round_both(rect(x, y, 8.6, 13.9, 2.0), between(z, 0, 3.6), .6); return cut(f, *(both(rect(x - i * 3.3, y, 1.5, 10.6, .8), -z - 9) for i in (-1, 1)))
def sliders(x, y, z): return np.minimum(slider(x, y, z), slider(x - 22, y, z))
DOWN = [[1, 0, 0], [0, -1, 0], [0, 0, -1]]
PARTS = {
    'arm_front': (front, (-d.A, FOOT, -LIP), (d.A, d.TOP, TAB), .3, s.UP),
    'arm_back': (back_printed, (-d.A, FOOT, -16), (d.A, d.TOP, END), .27, s.UP),
    'arm_pins': (pins, (-23, 15.5, 9), (23, 35, 13.3), .12, DOWN),
    'arm_blank': (blank, (-9.5, 2, 19.4), (9.5, 17, END), .16, m.KEEP),
    'lock_front_top': (lambda x, y, z: both(front(x, y, z), 6 - y), (-d.A, 6, -LIP), (d.A, d.TOP, TAB), .3, s.UP),      # the lock alone, to try it first
    'lock_back_top': (lambda x, y, z: both(back(x, y, z), 6 - y), (-d.A, 6, 8), (d.A, d.TOP, END), .27, s.UP),
    'lock_front_low': (lambda x, y, z: both(front(x, y, z), y + 46), (-22, FOOT, -LIP), (22, -46, SEAM), .3, s.UP),
    'lock_back_low': (lambda x, y, z: both(back_printed(x, y, z), y + 46), (-22, FOOT, -16), (22, -46, END), .27, s.UP),
    'arm_sliders': (sliders, (-9, -14.3, 0), (31, 14.3, 3.6), .2, m.KEEP),
}
def fits():
    disc, box, T = m.disc, m.points, d.turn; parts = {'front': front, 'back': back, 'pins': pin, 'holder': d.holder, 'keys': s.key, 'blank': blank}
    print(f'{2 * d.A - .5:.1f} x {d.TOP - .25 - FOOT:.1f} x {LIP + END:.1f}. Smallest distance in mm (below 0 = collision):'); v = np.radians(-d.LEAN); g = box(-BAT[0] / 2, BAT[0] / 2, -BAT[1] / 2, BAT[1] / 2, BAT_Z, BAT_Z + BAT[2]); bat = np.array([g[0] * np.cos(v) - g[1] * np.sin(v) + d.BAT_AT[0], g[0] * np.sin(v) + g[1] * np.cos(v) + d.BAT_AT[1], g[2]])
    sp = box(SP_AT[0] - SP[0] / 2, SP_AT[0] + SP[0] / 2, SP_AT[1] - SP[1] / 2, SP_AT[1] + SP[1] / 2, SP_AT[2] + .05, SP_AT[2] + .05 + SP[2]); a, b = SENSOR_AT; top = END - FACE - 1.2 - .05
    chip = np.concatenate([box(a - 9.2, a + 9.2, b - 7.2, b + 7.2, top - 1.6, top), box(a - 7, a + 7, b - 6, b + 6, top, top + 1.15), box(a - 2.8, a + 2.8, b - 1.7, b + 1.7, top, top + 1.55), box(a - 6, a + 6, b - 7, b + 7, top - 2.6, top - 1.6)], 1)
    for name, pts in {'glass': disc(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': disc(0, 0, 23, 1.2, d.PCB), 'USB port': T(box(16.27, 23.8, -4.8, 4.8, d.PCB, d.USB)), 'USB plug': np.array([(1, 0, 0), (0, 0, 1), (0, 1, 0)]) @ box(-6, 6, 6.075, 12.475, 24, 40), '8-pin socket': T(box(-10.45, 10.45, -19.9, -17.45, d.PCB, d.SOCKET)),
        'sockets and plugs': np.concatenate([T(box(-10.35, -2.65, 15.9, 20.15, d.PCB, d.SOCKET)), T(box(2.95, 10.65, 15.9, 20.15, d.PCB, d.SOCKET))], 1), 'brass posts': np.concatenate([disc(q, w, 1.8, d.PCB, d.POST) for q, w in POSTS], 1), 'microphones': np.concatenate([disc(20.5 * np.cos(np.radians(q)), 20.5 * np.sin(np.radians(q)), 1.8, d.PCB, 8.75) for q in (120, 54)], 1), 'battery': bat, 'loudspeaker': sp, 'sensor': chip,
        'straps': np.concatenate([box(-26, 26, q - w / 2, q + w / 2, STRAP[0] + .05, STRAP[1] - .05) for q, _, w in ROWS], 1)}.items():
        print(f'  {name:18s}', '  '.join(f'{n} {f(*pts).min():6.2f}' for n, f in parts.items() if (n, name) != ('blank', 'sensor')))
    print(f'  the sensor lies {END - top - 1.55:.2f} below the back; behind it {top - 2.6 - sp[2].max():.2f} to the loudspeaker')
    boxes = {'back': ((-d.A, FOOT, 8), (d.A, d.TOP, END), .32), 'front': ((-d.A, FOOT, -LIP), (d.A, d.TOP, TAB), .4), 'pins': ((10.5, 15.5, 9), (23, 24, 13.6), .14), 'blank': ((-9.5, 2, 19.3), (9.5, 17, END + .1), .25)}; sk = {n: o.skin(parts[n], *w) for n, w in boxes.items()}
    print('  part to part:', ', '.join(f'{a}-{b} {parts[b](*sk[a]).min():.2f}' for a, b in (('back', 'front'), ('back', 'keys'), ('back', 'holder'), ('pins', 'front'), ('pins', 'back'), ('pins', 'holder'), ('blank', 'back'))))
    print(f'  hidden: seen from the front the back stands out by {s.outline(sk["back"][0], sk["back"][1]).max():.2f}')
    k = sk['pins']; print('  a pin on its way in:', ' '.join(f'{v} mm out {min(front(k[0] + v, k[1], k[2]).min(), back(k[0] + v, k[1], k[2]).min()):.2f}' for v in (0, .5, 1, 1.5, 2, 2.5, 3, 5, 8)), '(a little below 0: the click)')
    pts = sk['back']; hinge = -54.6
    def at(deg, up=0.0, out=0.0):
        t = np.radians(deg); y, z = pts[1] - hinge, pts[2] - 13.1; X, Y, Z = pts[0], hinge + y * np.cos(t) - z * np.sin(t) + out, 13.1 + y * np.sin(t) + z * np.cos(t) + up; return min(front(X, Y, Z).min(), np.maximum(cell(X, Y), np.maximum(BAT_Z - Z, Z - BAT_Z - BAT[2])).min())
    print('  the back on its way in:', ' '.join('%d deg %.2f' % (v, max(at(v, u, w) for u in (0, .3, .6) for w in (0, .3, .6, 1.0))) for v in (1, 3, 6, 10)))
    print('  with the pins in, back pulled away:', ' '.join(f'{h} mm {pin(pts[0], pts[1], pts[2] + h).min():.2f}' for h in (.2, .4, .8)), '| the front pulled the other way:', ' '.join(f'{h} mm {pin(sk["front"][0], sk["front"][1], sk["front"][2] - h).min():.2f}' for h in (.2, .4, .8)))
    ring = np.arange(60) / 9.55; n = 60; x = np.repeat(np.linspace(-24, 24, n), 60); y = EYE_Y + 1.9 * np.cos(np.tile(ring, n)); mid = 13.95 - 2.6 * S((np.abs(x) - 8.5) / 8); z = mid + 1.9 * np.sin(np.tile(ring, n)); print(f'  chain with a 3.8 mm ring: front {front(x, y, z).min():.2f}, back {back(x, y, z).min():.2f}')
    G, deep, T = .08 * 5 * 9.81, 13.0, 5.0      # guesses: 80 g, shaken with 5 g while running, its middle 13 mm above the skin; the strap pulls with 5 N (half a kilogram)
    press = 2 * T * np.sin(np.radians(45)); print(f'  running, guessed: tips with {G * deep:.0f} Nmm; one strap holds against {press * (ROWS[0][0] + 50):.0f} (downwards) and {press * (20 - ROWS[0][0]):.0f} (upwards)')
    print('  a strap of 650 mm:', ', '.join(f'arm of {q} cm: {65 - q - 1} cm lie over each other' for q in (25, 30, 35, 40)))

if __name__ == '__main__':
    from multiprocessing import get_context
    for n in range(3): words(np.zeros(1), np.zeros(1), n)
    m.PARTS.update(PARTS); wanted = sys.argv[1:]
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits) if not wanted or 'fits' in wanted else None
        for line_ in pool.imap(m.build, [n for n in PARTS if not wanted or any(w in n for w in wanted)]): print(line_, flush=True)
        if after: after.get()
