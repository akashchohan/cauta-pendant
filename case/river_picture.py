#!/usr/bin/env python3
"""Draws river.png: the river stone from all sides, open, and on the arm. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
from multiprocessing import get_context
import numpy as np
from thin_picture_parts import O, SILVER, GLASS, chain, face, m, page
from draw import DARK, canvas, draw, save, svg, text, turn
import drop as d
import river as r
from make import both, between, hyp

WHITE, BACK, BLUE, GREEN, CREAM, BRASS, BLACK, RED = (.90, .90, .88), (.87, .87, .85), (.25, .45, .70), (.10, .36, .25), (.88, .83, .66), (.85, .68, .32), (.10, .11, .12), (.80, .24, .20)
ARM, Z0 = 47.0, r.END + 1.7
def path():                              # the band seen from below: flat across the back, down through the edges, round the arm
    X = np.linspace(0, 27, 40); Z = np.minimum(r.END + .95, np.where(X > 17.4, (r.low(X) + r.over(X, r.BAND_Y)) / 2, 99.)); X, Z = np.append(X, [29.0, 30.6, 31.6]), np.append(Z, [Z[-1] + .6, 17.6, 21.5])
    a = np.linspace(np.arcsin(33.5 / 48), np.pi, 50); X, Z = np.append(X, 48 * np.sin(a)), np.append(Z, Z0 + ARM - 48 * np.cos(a)); return np.stack([X, Z], 1)
def band(x, y, z):
    q = path(); X = np.abs(x); d2 = np.full(np.broadcast(x, y, z).shape, 1e9)
    for a, b in zip(q[:-1], q[1:]): e = b - a; t = np.clip(((X - a[0]) * e[0] + (z - a[1]) * e[1]) / (e @ e), 0, 1); d2 = np.minimum(d2, (X - a[0] - t * e[0]) ** 2 + (z - a[1] - t * e[1]) ** 2)
    return both(np.sqrt(d2) - .75, np.abs(y - r.BAND_Y) - 18.0)
def arm(x, y, z): return m.round_both(hyp(x, z - Z0 - ARM - .2) - ARM + 1, between(y, -66, 52), 1)
def heads(x, y, z):
    out = np.full(np.broadcast(x, y, z).shape, 99.)
    for g, h in d.POSTS: q = hyp(x - g, y - h); e = r.HEAD_LEFT if g < 0 else r.HEAD; out = np.minimum(out, m.cut(both(q - 1.9, between(z, e - 1.0, e - .1)), both(np.minimum(m.rect(x - g, y - h, .8, .22), m.rect(x - g, y - h, .22, .8)), e - .6 - z)))
    return out
lo, hi = (-28.6, -29.4, -1), (28.6, 34, r.SEAM + .1)
SHAPES = dict(front=(r.front, lo, hi, .24), back=(r.back, (-28.6, -29.4, 9.1), (28.6, 34, r.END + .1), .2), pulse=(r.back_pulse, (-28.6, -29.4, 9.1), (28.6, 34, r.END + r.BUMP + .1), .2), key=(r.key, (-29, -34, 2.6), (29, -13, 9.5), .16), heads=(heads, (-23, -16, 13), (17, 16, 19.3), .13),
    cell=(lambda x, y, z: m.round_both(r.cell(x, y), between(z, *r.CELL[2]), .8), (-17, -22.5, 9), (14, 23.5, 17.8), .3), board=(lambda x, y, z: both(hyp(x, y) - 23, between(z, 1.2, 7.65)), (-24, -24, 1), (24, 24, 8), .35),
    sockets=(lambda x, y, z: both(np.abs(np.abs(y - .1) - 6.7) - 3.8, np.abs(x + 18) - 2.1, between(z, 7, 11.7)), (-21, -11, 6), (-15, 11, 12.5), .25), usb=(lambda x, y, z: both(np.abs(x) - 4.5, between(y, 16.3, 23.8), between(z, 7, 10.9)), (-6, 15, 6), (6, 25, 12), .25),
    header=(lambda x, y, z: both(np.abs(y) - 10.4, np.abs(x - 18.7) - 1.2, between(z, 7, 13.4)), (16, -11.5, 6), (21, 11.5, 14), .25), posts=(lambda x, y, z: both(np.min([hyp(x - g, y - h) for g, h in d.POSTS], 0) - 1.8, between(z, 7, 11.15)), (-24, -17, 6), (18, 17, 12), .25),
    band=(band, (-50, -26, 12), (50, 16, Z0 + 2 * ARM + 3), .45), arm=(arm, (-48, -68, Z0), (48, 54, Z0 + 2 * ARM + 3), .9))
def cut_band(t): v, f = t[:2]; return (v, f[v[f][:, :, 2].max(1) < 34], *t[2:])
def mesh(n): return n, m.mesh(*SHAPES[n])
def head(x, y, t, l=''): text(x, y, t, 30, '#eafff5', 'middle', 500); l and text(x, y + 35, l, 23, '#a9cdbc', 'middle')
def size(x0, x1, y, t): svg.append(f'<path d="M{x0:.0f} {y - 9}V{y + 9}M{x1:.0f} {y - 9}V{y + 9}M{x0:.0f} {y}H{x1:.0f}" stroke="#ffd36b" stroke-width="3"/>'); text((x0 + x1) / 2, y + 36, t, 27, '#ffd36b', 'middle', 500)
if __name__ == '__main__':
    with get_context('fork').Pool(5) as pool: M = dict(pool.imap_unordered(mesh, SHAPES))
    def one(n, c, sh=.1, mv=O): return (M[n], mv, c, sh)
    page.H = 1980; img = canvas(((330, 480, 470), (900, 480, 420), (1450, 480, 420), (330, 1400, 430), (930, 1400, 430), (1480, 1400, 430)))
    glass = (GLASS, O, DARK, .5); case = [one('front', WHITE), one('back', BACK), one('key', WHITE)]; dark = (.13, .14, .16); worn = one('band', dark, .04)
    text(60, 74, 'One river stone, for neck and arm', 42, '#eafff5', 'start', 500); k = 7.6
    to = draw(img, case + [glass, (chain(r.EYE_Y, r.EYE_Z, 14, 24), O, SILVER, .6)], turn(-22, 8), (330, 540), k); face(to); head(330, 890, 'On the neck')
    to = draw(img, case + [glass], turn(-90, 0), (860, 540), k); a, b = to(np.array([0, 0, -.8])), to(np.array([0, 0, r.END])); size(min(a[0], b[0]), max(a[0], b[0]), 810, '20 mm'); head(860, 890, 'From the side', 'The slit is for the band')
    draw(img, case + [one('heads', SILVER, .5)], turn(24, 12, False), (1420, 540), k); head(1420, 890, 'Its back, without the band')
    draw(img, case + [one('heads', SILVER, .5), (cut_band(M['band']), O, dark, .04)], turn(24, 12, False), (330, 1450), 6.3); head(330, 1800, 'The band, through the edges', 'Nothing is added to the case')
    to = draw(img, case + [glass, worn, one('arm', (.42, .45, .44), .02)], turn(-34, 12), (930, 1440), 4.7); face(to); head(930, 1800, 'On the arm', 'With your 38 mm band')
    draw(img, [one('front', WHITE), one('pulse', BACK), one('key', WHITE), one('heads', SILVER, .5)], turn(30, 14, False), (1480, 1450), 6.9); head(1480, 1800, 'Later: with the heart sensor', 'A soft bump, so that it touches the skin')
    text(60, 1935, 'Drawn from the shapes that are printed. Nobody has printed it yet.', 23, '#8fb5a4', 'start'); save(img, 'river.png')
