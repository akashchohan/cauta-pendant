#!/usr/bin/env python3
"""Draws assembly.png: how the parts of print 32 (arm.py) go together, step by step, from the same shapes that are printed. Needs macOS for the text, see draw.py.

The sockets as on Waveshare's picture of the board: seen from behind with the USB port above, BAT is the upper one on the left and SPK the lower one."""
import sys
sys.dont_write_bytecode = True
from multiprocessing import get_context
import numpy as np
from thin_picture_parts import O, SILVER, GLASS, chain, face, m, page
from draw import DARK, canvas, draw, part, save, svg, text, turn
import drop as d
import smooth as s
import arm as a

CASE, LID, RED, BLUE, OCHRE, ORANGE, GREEN, VIOLET, CREAM, BRASS, BLACK, SKY = (.90, .90, .88), (.74, .77, .80), (.80, .24, .20), (.25, .45, .70), (.66, .62, .28), (.84, .45, .20), (.10, .36, .25), (.55, .42, .75), (.88, .83, .66), (.85, .68, .32), (.10, .11, .12), (.30, .60, .80)
both, between, join, hyp = m.both, m.between, m.join, m.hyp
def tube(path, r=.55):
    path = np.array(path, float)
    def f(x, y, z):
        out = np.full(np.broadcast(x, y, z).shape, 99.)
        for p, q in zip(path, path[1:]):
            e = q - p; t = np.clip(((x - p[0]) * e[0] + (y - p[1]) * e[1] + (z - p[2]) * e[2]) / (e @ e), 0, 1); out = np.minimum(out, np.sqrt((x - p[0] - t * e[0]) ** 2 + (y - p[1] - t * e[1]) ** 2 + (z - p[2] - t * e[2]) ** 2))
        return out - r
    return f, tuple(path.min(0) - 1.5), tuple(path.max(0) + 1.5), .22
up = np.array([(-6, -51.0, 8.5), (-12, -50.2, 8), (-12.8, -44, 7.8), (-13.2, -37, 7.6), (-17.9, -35.2, 7.6), (-18.1, -35.0, 14.4), (-18, -20, 15.1), (-17.4, -4, 15.4), (-17.2, 3, 15.2), (-17.2, 6, 14)])       # the way that smooth.py checks
lo, hi = (-d.A - .5, s.FOOT - .5, -1), (d.A + .5, d.TOP + .5, a.END + .3)
SHAPES = dict(
    front=(a.front, lo, hi, .28), back=(a.back, (lo[0], lo[1], 8), hi, .22), key=(s.key, (-29, -35, 7.5), (29, -11, 13.5), .2), hold=(d.holder, (-25, -17, 9), (18, 16.7, 18), .25),
    crutch=(a.crutch, (-20, -58, -18), (20, 10, 20), .3), blank=(a.blank, (-9.6, 2, 19.3), (9.6, 17, a.END + .1), .16), pin=(a.pin, (-23.5, 16, 9), (23.5, 23, 13.8), .14),
    cell=(lambda x, y, z: both(d.cell(x, y), between(z, d.BAT_Z, d.BAT_Z + 8)), (-19, -55, 9), (18, -8, 18.5), .4),
    voice=(lambda x, y, z: m.cut(both(m.rect(x + .25, y - 1.65, 15.15, 10.15, 1), between(z, 9.7, 16.7)), both(m.rect(x + .25, y - 1.65, 12.2, 7.4, 5), 15.9 - z)), (-17, -10, 9), (17, 13, 17.5), .3),
    cone=(lambda x, y, z: both(m.rect(x + .25, y - 1.65, 11.6, 6.8, 5), between(z, 15, 16.2)), (-14, -8, 14), (14, 11, 17), .3),
    board=(lambda x, y, z: both(hyp(x, y) - 23, between(z, 1.2, 7.65)), (-24, -24, 1), (24, 24, 8), .4),
    sockets=(lambda x, y, z: both(np.abs(np.abs(y - .1) - 6.7) - 3.8, np.abs(x + 18) - 2.1, between(z, 7, 11.7)), (-21, -11, 6), (-15, 11, 12.5), .25),
    usb=(lambda x, y, z: both(np.abs(x) - 4.5, between(y, 16.3, 23.8), between(z, 7, 10.9)), (-6, 15, 6), (6, 25, 12), .25),
    header=(lambda x, y, z: both(np.abs(y) - 10.4, np.abs(x - 18.7) - 1.2, between(z, 7, 13.4)), (16, -11.5, 6), (21, 11.5, 14), .25),
    posts=(lambda x, y, z: both(np.min([hyp(x - p, y - q) for p, q in d.POSTS], 0) - 1.8, between(z, 7, 11.15)), (-24, -17, 6), (18, 17, 12), .25),
    switches=(lambda x, y, z: both(np.abs(np.abs(x) * np.cos(s.AXIS) + y * np.sin(s.AXIS) - 20.6) - 1.4, np.abs(-np.abs(x) * np.sin(s.AXIS) + y * np.cos(s.AXIS)) - 2, between(z, 7, 9.45)), (-17, -22, 6), (17, -12, 10), .25),
    plus=tube(up + (.55, 0, 0)), minus=tube(up + (-.65, 0, 0)), say=tube([(-14.6, -5.0, 14.6), (-16, -5.6, 15), (-17.6, -6.2, 13.6)]), say2=tube([(-14.6, -6.3, 14.6), (-16, -6.9, 15), (-17.6, -7.4, 13.6)]))
def mesh(name): return name, m.mesh(*SHAPES[name])

page.H = 2850
def at(z=0.0, x=0.0, y=0.0): return np.array([x, y, z])
def words(x, y, n, name, lines):
    svg.append(f'<circle cx="{x - 238}" cy="{y - 11}" r="24" fill="#5fe3a1"/>'); text(x - 238, y - 1, str(n), 29, '#06120d', 'middle', 500); text(x - 202, y, name, 30, '#eafff5', 'start', 500)
    for k, line in enumerate(lines): text(x - 262, y + 40 + 31 * k, line, 23, '#b4d3c5', 'start')
def arrow(p, q):
    p, q = np.array(p, float), np.array(q, float); e = (q - p) / np.hypot(*(q - p)); n = np.array([-e[1], e[0]]); b = q - e * 20
    svg.append(f'<path d="M{p[0]:.0f} {p[1]:.0f}L{b[0]:.0f} {b[1]:.0f}" stroke="#ffd36b" stroke-width="6" stroke-linecap="round"/><path d="M{q[0]:.0f} {q[1]:.0f}L{(b + n * 12)[0]:.0f} {(b + n * 12)[1]:.0f}L{(b - n * 12)[0]:.0f} {(b - n * 12)[1]:.0f}Z" fill="#ffd36b"/>')
def wire(to, path, colour):                # drawn over the picture, so that its way is seen
    q = 'M' + 'L'.join(f'{x:.0f} {y:.0f}' for x, y in (to(np.array(p, float)) for p in path))
    for c, w in (('#06120d', 8), (colour, 4.5)): svg.append(f'<path d="{q}" stroke="{c}" stroke-width="{w}" fill="none" stroke-linejoin="round" stroke-linecap="round"/>')
def tag(p, x, y, t, anchor='middle', colour='#dff5ea', size=22):
    dy = 8 if y < p[1] else -24; ex, ey = (x, y + dy) if anchor == 'middle' else (x + (9 if anchor == 'end' else -9), y - 7)
    svg.append(f'<path d="M{p[0]:.0f} {p[1]:.0f}L{ex:.0f} {ey:.0f}" stroke="#9fd8bd" stroke-width="2" opacity=".9"/><circle cx="{p[0]:.0f}" cy="{p[1]:.0f}" r="4" fill="#c9ffe4"/>'); text(x, y, t, size, colour, anchor, 500)

if __name__ == '__main__':
    with get_context('fork').Pool(4) as pool: M = dict(pool.imap_unordered(mesh, SHAPES))
    line = chain(d.EYE_Y + .1, 12.2, 17, 28)
    def one(name, move=O, colour=None): return (M[name], move, colour, .12)
    BOARD = lambda move=O: [one('board', move, GREEN), one('sockets', move, CREAM), one('usb', move, SILVER), one('header', move, BLACK), one('posts', move, BRASS), one('switches', move, SILVER)]
    VOICE = lambda move=O: [one('voice', move, ORANGE), one('cone', move, (.20, .20, .22))]
    img = canvas(((900, 430, 800),) + tuple((300 + 600 * i, 1090 + 640 * j, 330) for i in range(3) for j in range(3)))
    text(60, 74, 'How your pendant goes together', 42, '#eafff5', 'start', 500); text(60, 112, 'Print 32. You look at it from behind, the USB port is always at the top.', 25, '#a9cdbc', 'start')
    # everything in a row
    R = turn(58, 14, False); gaps = dict(front=-74, board=-46, key=-20, hold=6, voice=26, cell=26, blank=52, back=74)
    to = draw(img, [one('front', at(gaps['front']), CASE)] + BOARD(at(gaps['board'])) + [(GLASS, at(gaps['board']), DARK, .5), one('key', at(gaps['key']), RED), one('hold', at(gaps['hold']), OCHRE)] + VOICE(at(gaps['voice'])) + [one('cell', at(gaps['cell']), BLUE), one('blank', at(gaps['blank']), VIOLET), one('back', at(gaps['back']), LID)], R, (838, 470), 6.0)
    for name, p, dy, t in (('front', (0, 25, 8), -1, 'Front'), ('board', (0, 23, 5), -1, 'Board with screen'), ('key', (-20, -32, 10), 1, '2 buttons'), ('hold', (-20, 1, 14), -1, 'Holder'), ('voice', (0, 11, 13), -1, 'Speaker'), ('cell', (0, -51, 13), 1, 'Battery'), ('blank', (0, 16, 21), -1, 'Small lid'), ('back', (0, 25, 18), -1, 'Back')):
        q = to(np.array(p, float) + at(gaps[name])); high = {'hold': 222, 'voice': 262, 'board': 222}.get(name, 216 if name == 'front' else 262); tag(q, q[0], high if dy < 0 else 848, t)
    # the steps
    V, scale = turn(-24, 25, False), 4.7
    X = (300, 900, 1500)
    inside = [one('front', O, CASE)]
    def step(n, items, name, lines, R=V, dx=0, dy=-10, scale=scale):
        i, j = (n - 1) % 3, (n - 1) // 3; x, y = X[i], 1090 + 640 * j; to = draw(img, items, R, (x + dx, y + dy), scale); words(x, y + 290, n, name, lines); return to
    to = step(1, [one('back', O, LID), one('crutch', O, SKY)], 'Break off the support', ['The blue parts behind the back,', 'and what is in the windows of the front'], turn(62, -14), -20, -40, 4.3)
    out = at(34); to = step(2, inside + BOARD(out) + [(GLASS, out, DARK, .5)], 'Board in, glass first', ['Memory card in before that.', 'USB port to the hole at the top'], dx=-10, dy=10, scale=4.3); arrow(to((-2, -14, 46)), to((-2, -14, 20)))
    now = inside + BOARD(); to = step(3, now + [one('key', O, RED)], 'The two buttons', ['Cap into its window, hook on the round bar.', 'No click? Take the pair with one dot']); q = to((20.6, -17.7, 13)); tag(q, q[0] + 78, q[1] - 30, 'hook', 'start'); q = to((-24.5, -29, 11)); tag(q, q[0] - 60, q[1] + 40, 'cap', 'end')
    now += [one('key', O, RED)]; out = at(24); to = step(4, now + [one('hold', out, OCHRE)], 'The holder', ['Onto the three brass posts']); arrow(to((-21, 0, 36)), to((-21, 0, 15)))
    now += [one('hold', O, OCHRE)]; to = step(5, now + VOICE() + [one('say', O, RED), one('say2', O, BLACK)], 'The speaker', ['Open side to you. Its plug goes into SPK,', 'the lower one of the two sockets']); [wire(to, [(-13.5, -2 - k, 16.7), (-16, -3.5 - k, 16.5), (-18, -5.5 - k, 12)], c) for k, c in ((0, '#ff5a50'), (1.8, '#c9d2ce'))]; q = to((-18, -6.8, 12)); tag(q, q[0] - 78, q[1] + 60, 'SPK', 'end', '#ffb27a', 27)
    now += VOICE() + [one('say', O, RED), one('say2', O, BLACK)]; to = step(6, now + [one('cell', O, BLUE), one('plus', O, RED), one('minus', O, BLACK)], 'The battery', ['Its wires down, then up on the left into BAT,', 'the upper socket. Compare + and − with the board']); [wire(to, [(-9 - k, -51.6, 14), (-13 - k, -53, 14.5), (-16.4 - k, -49, 16), (-17 - k, -35, 16), (-17 - k, -20, 16), (-17 - k, 0, 16), (-17.6 - k, 6.3 + .8 * k, 13)], c) for k, c in ((0, '#ff5a50'), (1.7, '#c9d2ce'))]; q = to((-18, 6.8, 13)); tag(q, q[0] - 74, q[1] - 74, 'BAT', 'end', '#8fc1ff', 27)
    side = turn(-30, 14); out = at(-22); to = step(7, [one('back', O, LID), one('blank', out, VIOLET)], 'The small lid', ['From inside into the back’s window, with a bit', 'of thin tape. Later your pulse sensor goes here'], side); arrow(to((0, 9.5, -3)), to((0, 9.5, 15)))
    def tilted(mesh, deg=10):
        v, tri = mesh; t = np.radians(deg); y, z = v[:, 1] + 54.6, v[:, 2] - 13.1; return np.stack([v[:, 0], -54.6 + y * np.cos(t) - z * np.sin(t), 13.1 + y * np.sin(t) + z * np.cos(t)], 1), tri
    to = step(8, [one('front', O, CASE), one('key', O, RED), (tilted(M['back']), O, LID, .12)], 'The back', ['1. Its tongue in at the bottom, tilted.', '2. Then press the top until it clicks'], turn(82, 0), 10, -20); arrow(to((0, 8, 48)), to((0, 13, 30))); q = to((0, -54, 14)); tag(q, q[0] + 105, q[1] - 6, 'tongue', 'start')
    to = step(9, [one('front', O, CASE), one('back', O, LID), one('key', O, RED), (line, O, SILVER, .6)], 'The chain locks it', ['Through both holes. For the arm: no chain,', 'push the two small pins in there'], dy=10, scale=4.3)
    text(60, 2790, 'Nothing may press on the battery. Back does not close easily? A wire is in the way: open it again, do not push.', 26, '#ffd36b', 'start', 500)
    save(img, 'assembly.png')
