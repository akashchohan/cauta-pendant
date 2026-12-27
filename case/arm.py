#!/usr/bin/env python3
"""The smooth drop on the upper arm: another back for smooth.py's front, with four strong bars for straps of 10 mm.

    python3 arm.py          build the parts and check that everything fits

The holder is the pendant's own back, so there is nothing that could come off or tip forward. Two locks: the stiff tongue below, and above, where the
chain went, a solid bar through front, back, back and front. The straps go in two rows, 55 mm apart, so it cannot nod. Between loudspeaker and skin room is
kept for a sensor. Same axes as in smooth.py: x and y seen from behind, z to the skin. Nobody has printed it yet."""
import sys
import numpy as np
import make as m
import dock as o
import pebble as p
import drop as d
import smooth as s
from drop import S, SP, SP_AT, BAT, BAT_Z, POSTS, EYE_Y, plug, click, cell
from smooth import END, FOOT, PLATE, SEAM, WALL
from make import both, cut, join, hyp, between, rect

STRAP = (10.0, 2.6)                      # measured by its owner: how wide the strips are; design: the slots, for a strip and a bit
ROWS = ((16.2, 27.2), (-38.8, 24.6))     # design: middle of each slot, and where it begins, from the middle
BAR, THICK = 3.6, 4.6                    # design: the bars that carry the straps
BEND = .0056                             # design: how the wings lean to the arm: x squared times this. About half as round as an arm of 100 mm, the arm gives way
BOLT_Z = (11.12, 13.33)                  # it passes above the USB port, which ends at 10.9
GRIP = 22.6                              # design: so far its two ends stand out
BAY = (15.6, 12.2, 4.5)                  # design: kept free for a sensor board, above the loudspeaker: wide, high, deep. Its middle is here:
BAY_AT = (0.0, 15.4)

def skin(x): return END + BEND * x * x
def wings(x, y, z):
    X = np.abs(x); out = []
    for mid, at in ROWS:
        far = at + STRAP[1] + BAR; half = STRAP[0] / 2 + .5 + 2.8
        plan = m.round_both(X - far, np.abs(y - mid) - half, 2.6)
        lean = (mid - half - 13 - y + .8 * np.maximum(X - (far - 16), 0)) if mid > 0 else (FOOT + 1.4 - y + .56 * np.maximum(X - 13, 0))      # below they rise from the case: the printer needs nothing under them
        plan = np.maximum(np.maximum(X - far, y - mid - half), lean) if mid > 0 else np.maximum(np.maximum(X - far, y - mid - half), lean)
        plan = np.maximum(plan, m.round_both(X - far, y - mid - half, 2.6)); plan = np.maximum(plan, (lean + np.maximum(z - END, 0)) / 1.41)
        w = both(m.round_both(plan, between(z - skin(x), -THICK, 0), 1.1), 13 - X, (z - END - .5 * (X - 13)) / 1.12)      # it grows out of the back softly: this side lies on the skin
        slot = rect(X - at - STRAP[1] / 2, y - mid, STRAP[1] / 2, STRAP[0] / 2 + .5, 1.0)
        out.append(cut(w, both(slot, 99 - 99 * np.ones_like(z) - 1)))
    return cut(join(*out), both(join(s.outline(x, y) + WALL + 1.3, cell(x, y, .3)), z - 18.2))       # inside, battery and holder need their room
def bolt_way(x, y, z, more=0.0): return both(rect(y - EYE_Y, z - 11.35, 2.35 + more, 2.1 + more, 1.9), BOLT_Z[0] - more - z)
def bolt(x, y, z):                       # a flat rod with a round back; a small rise behind the first block clicks. Its head is for the fingers
    X = np.abs(x); rod = both(bolt_way(x, y, z, -.14), -GRIP - x, x - 24); rod = both(rod, (-GRIP - x + np.maximum(np.abs(y - EYE_Y) - 1.0, 0)) / 1.2)
    rise = both(between(x, 8.3, 11.3), np.abs(y - EYE_Y) - 1.2, z - BOLT_Z[1] - .42 + .5 * np.maximum(np.abs(x - 10.1) - .35, 0), BOLT_Z[0] + .2 - z)
    head = m.round_both(rect(y - EYE_Y + .4, z - 11.9, 3.4, 2.9, 1.4), between(x, 21.0, 24.2), .8); head = both(head, BOLT_Z[0] + .14 - z, .15 - s.outline(x, y))
    return join(rod, rise, head)
def back(x, y, z):                       # smooth.py's, without the chain's way
    r, l, X = hyp(x, y), s.outline(x, y), np.abs(x); b = s.body(x, y, z, l); s2 = 2 ** .5; flat = END - PLATE + .1
    f = cut(both(b, SEAM + .02 - z), both(b + 1.35, z - END + PLATE))
    inside = np.maximum(np.maximum(l + WALL + .15, -55.4 + s.LEDGE + .1 - y), np.where(y > -4, r - p.ROOM + .15, -9.))
    lip = both(inside, -inside - 1.1, between(z, 13.33, SEAM + 3.0), b + .8); lip = cut(lip, both(between(y, -34.5, -12), 14 - X), both(cell(x, y, .25), z - 99), both(X - s.TONGUE - 1.2, y + 50))
    fill = both(s.window(y, .15), between(z, s.CAP_Z[1] + .3, SEAM + .1), b, -l - 2.6, 14 - X)
    block = both(between(y, 15.4 - .84 * np.maximum(z - 10.4, 0), 24.6), r - 24.5, 9.4 - z, z - flat, 11.6 - X, b + .6)      # solid, on both sides; the sensor's room lies between them
    block = cut(block, both(plug(x, z), 23.6 - y), both(y - 13.3, X - 15.6, z - 17.2), both(hyp(x - 14.7, y - 13.75) - 3.2, y - 15.9, z - 17.3), both(y - 15.8, z - 10.4))
    peg = both(between(x, -23.0, -19.3), y - 1.9, (-1.9 - y - (z - 13.4)) / s2, z - flat, 13.4 - z); peg = join(peg, both(hyp(x - 14.7, y - 13.75) - 2.0, 17.1 - z, z - flat))
    hold = both(between(X, 20.0, 22.0), y + 16.2, (-18.6 - y - (z - 13.25)) / s2, between(z, 13.25, flat), l + 2.0)
    v = np.abs(y - SP_AT[1]); ribs = both(between(v, 8.9, 9.9), np.abs(np.abs(x - SP_AT[0]) - 12.4) - 1.2, between(z, SP_AT[2] + SP[2] + .1, flat))
    wide = X - s.TONGUE; tongue = join(both(wide, between(y, -54.1, -52.75), between(z, 11.35, flat)), both(wide, between(y, -55.25, -52.75), between(z, 11.35, 13.0)), both(wide, y + 52.75 - .3 * np.maximum(z - 17.75, 0), -54.1 - y, between(z, 14, flat)))
    tongue = both(tongue, l + WALL + .32)
    f = join(f, both(join(lip, fill, block, peg, hold, ribs), b + .05), tongue)
    f = cut(f, both(np.abs((y - SP_AT[1] + 1.7) % 3.4 - 1.7) - .7, v - 7.6, 17 - X, between(z, 15.7, 17.6)))
    f = join(f, np.where(y > 0, click(r, x, z), 9.), wings(x, y, z))
    f = cut(f, both(bolt_way(x, y, z, .0), X - 30), both(X - 4, z - SEAM - .8, y - 40, 24.9 - y))
    return f
def crutch(x, y, z):                     # only for the printer, as in smooth.py
    X = np.abs(x); high = (y - FOOT) / 62; edge_ = END - PLATE - .4; fin = both(between(X, 14.0, 14.9), between(y, FOOT, FOOT + 62), z - edge_, edge_ - 27 * (1 - high) - 3 - z); fin = np.maximum(fin, .35 - back(x, y, z))
    tab = both(between(X, 14.2, 14.7), np.abs((y + 1.0) % 9 - 4.5) - .5, between(z, edge_ - 1, edge_ + .6), y - FOOT - 60, FOOT + 12 - y)
    return join(fin, tab, both(X - 14.9, between(y, FOOT, -55.25 - .22), between(z, -8, 14.6)))
def back_printed(x, y, z): return join(back(x, y, z), crutch(x, y, z))
def slider(x, y, z):                     # holds a strip that does not stick to itself, or joins two: up through one slot, down through the other
    f = m.round_both(rect(x, y, 7.9, 8.3, 2.0), between(z, 0, 3.2), .6)
    return cut(f, *(both(rect(x - i * 3.1, y, 1.3, STRAP[0] / 2 + .5, .8), -z - 9) for i in (-1, 1)))
def sliders(x, y, z): return slider((x + 9) % 18 - 9, (y + 9.5) % 19 - 9.5, z) + np.where((np.abs(x - 27) < 36) & (np.abs(y - 9.5) < 19), 0, 99)
PARTS = {
    'arm_back': (back_printed, (-34, FOOT, -16), (34, d.TOP, END + 7), .28, s.UP),
    'arm_bolt': (bolt, (-GRIP - .5, 14, 10.8), (24.7, 24, 15.2), .13, m.KEEP),
    'arm_sliders': (sliders, (-9, -9.5, 0), (63, 28.5, 3.2), .2, m.KEEP),
}
def fits():
    disc, box, parts = m.disc, m.points, {'front': s.front, 'back': back, 'bolt': bolt, 'holder': d.holder, 'keys': s.key}
    print('Smallest distance in mm (below 0 = collision):'); v = np.radians(-d.LEAN); g = box(-BAT[0] / 2, BAT[0] / 2, -BAT[1] / 2, BAT[1] / 2, BAT_Z, BAT_Z + BAT[2]); bat = np.array([g[0] * np.cos(v) - g[1] * np.sin(v) + d.BAT_AT[0], g[0] * np.sin(v) + g[1] * np.cos(v) + d.BAT_AT[1], g[2]])
    sp = box(SP_AT[0] - SP[0] / 2, SP_AT[0] + SP[0] / 2, SP_AT[1] - SP[1] / 2, SP_AT[1] + SP[1] / 2, SP_AT[2] + .05, SP_AT[2] + .05 + SP[2]); T = d.turn
    bay = box(-BAY[0] / 2, BAY[0] / 2, BAY_AT[1] - BAY[1] / 2, BAY_AT[1] + BAY[1] / 2, END - PLATE - .05 - BAY[2], END - PLATE - .05)
    for name, pts in {'glass': disc(0, 0, m.GLASS_R, .05, 1.1), 'circuit board': disc(0, 0, 23, 1.2, d.PCB), 'USB port': T(box(16.27, 23.8, -4.8, 4.8, d.PCB, d.USB)), 'USB plug': np.array([(1, 0, 0), (0, 0, 1), (0, 1, 0)]) @ box(-6, 6, 6.075, 12.475, 24, 40), '8-pin socket': T(box(-10.45, 10.45, -19.9, -17.45, d.PCB, d.SOCKET)),
        'sockets and plugs': np.concatenate([T(box(-10.35, -2.65, 15.9, 20.15, d.PCB, d.SOCKET)), T(box(2.95, 10.65, 15.9, 20.15, d.PCB, d.SOCKET))], 1), 'brass posts': np.concatenate([disc(a, b, 1.8, d.PCB, d.POST) for a, b in POSTS], 1), 'battery': bat, 'loudspeaker': sp, "the sensor's room": bay}.items():
        print(f'  {name:20s}', '  '.join(f'{n} {f(*pts).min():6.2f}' for n, f in parts.items()))
    boxes = {'back': ((-34, FOOT, 8.4), (34, d.TOP, END + 7), .32), 'bolt': ((-GRIP - .5, 14, 10.8), (24.7, 24, 15.2), .16)}; sk = {n: o.skin(parts[n], *w) for n, w in boxes.items()}
    print('  part to part:', ', '.join(f'{a}-{b} {parts[b](*sk[a]).min():.2f}' for a, b in (('back', 'front'), ('back', 'keys'), ('back', 'holder'), ('bolt', 'front'), ('bolt', 'back'), ('bolt', 'holder'))))
    k = sk['bolt']; print('  the bar on its way in:', ' '.join(f'{v} mm out {min(s.front(k[0] + v, k[1], k[2]).min(), back(k[0] + v, k[1], k[2]).min()):.2f}' for v in (0, .6, 1.2, 1.8, 2.4, 4, 10, 25)), '(once a little below 0: the click)')
    pts = sk['back']; hinge = -54.6
    def at(deg, up=0.0, out=0.0):
        t = np.radians(deg); y, z = pts[1] - hinge, pts[2] - 13.1; X, Y, Z = pts[0], hinge + y * np.cos(t) - z * np.sin(t) + out, 13.1 + y * np.sin(t) + z * np.cos(t) + up; return min(s.front(X, Y, Z).min(), np.maximum(cell(X, Y), np.maximum(BAT_Z - Z, Z - BAT_Z - BAT[2])).min())
    print('  the back on its way in:', ' '.join('%d deg %.2f' % (v, max(at(v, u, w) for u in (-.3, 0, .3, .6) for w in (0, .3, .6, .9, 1.2))) for v in (1, 3, 6, 10)))
    for v in ('away from the arm', 1), ('sideways off', 2): 
        print(f'  with the bar in, back pulled {v[0]}:', ' '.join('%.1f mm %.2f' % (h, min(bolt(sk['back'][0], sk['back'][1] - (h if v[1] == 2 else 0), sk['back'][2] + (h if v[1] == 1 else 0)).min(), s.front(sk['back'][0], sk['back'][1], sk['back'][2] + (h if v[1] == 1 else 0)).min() if v[1] == 1 else 9)) for h in (.2, .4, .8)))
    h = .1; Y, Z = np.meshgrid(np.arange(14, 25, h), np.arange(9, 16, h)); area = lambda X: (bolt(np.full_like(Y, X), Y, Z) < 0).sum() * h * h
    bars = min((back(np.full_like(Y, 0) + X, np.full_like(Y, mid), np.add.outer(np.arange(0, 70) * h, np.zeros(Y.shape[1])) + skin(X) - 6) < 0)[:, 0].sum() * h for mid, at_ in ROWS for X in (at_ + STRAP[1] + BAR / 2,))
    MPA = 25.; M = MPA * BAR * bars / 6 * min(BAR, bars); cut_ = area(-18.) * MPA * .58
    print(f'  strength, worked out with {MPA:.0f} MPa (matte PLA between its layers): the bar through the lock {area(-18.):.1f} mm2, holds {cut_ / 9.81:.0f} kg at each end; one strap bar {BAR} x {bars:.1f} mm holds {M * 8 / STRAP[0] / 9.81:.0f} kg; the tongue {MPA * 24 * 1.35 ** 2 / 6 / 1.2 / 9.81:.0f} kg')
    for name, n in (('two strips in each row', 2), ('three strips in each row', 3)): print(f'  {name}: up to an arm of', ' / '.join(f'{(2 * (a + STRAP[1]) + n * 150 - 2 * 30 - (n - 1) * 40) / 10:.0f} cm' for _, a in ROWS), '(30 mm folded back at each end, 40 mm over each other)')

if __name__ == '__main__':
    from multiprocessing import get_context
    m.PARTS.update(PARTS); wanted = sys.argv[1:]
    with get_context('fork').Pool(4) as pool:
        after = pool.apply_async(fits) if not wanted or 'fits' in wanted else None
        for line_ in pool.imap(m.build, [n for n in PARTS if not wanted or any(w in n for w in wanted)]): print(line_, flush=True)
        if after: after.get()
