#!/usr/bin/env python3
"""Draws arm.png: one case for neck, desk and arm; the hidden tunnels, the two pins, the sensor's place. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
from thin_picture_parts import O, SILVER, GLASS, chain, face, grab, m, page
from draw import DARK, canvas, caption, draw, save, turn
import drop as d
import smooth as s
import arm as a
WHITE, RED, BLACK, SKIN, GREEN = (.90, .90, .88), (.85, .25, .20), (.16, .17, .19), (.72, .55, .45), (.10, .34, .24)
box = ((-d.A - .5, s.FOOT - .5, -1), (d.A + .5, d.TOP + .5, a.END + .3))
front, back = grab(a.front, *box, .28), grab(a.back, (box[0][0], box[0][1], 8), box[1], .22); key = grab(s.key, (-29, -35, 7.5), (29, -11, 13.5), .2)
pin, line = grab(a.pin, (-23.5, 16, 9), (23.5, 23, 13.8), .14), chain(d.EYE_Y + .1, 12.2, 17, 28)
R, C = 50.0, a.END + 48.6; P = np.array([19.0, 20.2]); T = np.radians(45.7)
def strap(x, y, z):
    X = np.abs(x); w = z - C; g = np.arctan2(X, -w); arc = np.where(g > T, np.abs(m.hyp(x, w) - R), 99.); q = np.array([R * np.sin(T), C - R * np.cos(T)]); e = q - P; t = np.clip(((X - P[0]) * e[0] + (z - P[1]) * e[1]) / (e @ e), 0, 1)
    band = np.minimum(np.minimum(arc, m.hyp(X - P[0] - t * e[0], z - P[1] - t * e[1])), np.where(X < P[0], np.abs(z - P[1]), 99.)) - 1.0
    return np.maximum(band, np.min([np.abs(y - q_) for q_ in a.ROWS], 0) - 5)
straps, body = grab(strap, (-53, -51, 18), (53, 18, 125), .6), grab(lambda x, y, z: m.both(m.hyp(x, z - C) - 48.2 + .0006 * (y + 16) ** 2, np.abs(y + 16) - 62), (-50, -80, 22), (50, 48, 122), 1.2)
b0, b1 = a.SENSOR_AT; top = a.END - a.FACE - 1.25
board = grab(lambda x, y, z: m.join(m.both(m.rect(x - b0, y - b1, 9, 6.5, 1), m.between(z, top - 1.6, top)), m.both(m.rect(np.abs(x - b0) - 5, y - b1, 1.2, 3, .2), m.between(z, top - .2, top + .8))), (-10, -36, 18), (10, -21, 23), .15)
chip = grab(lambda x, y, z: m.both(m.rect(x - b0, y - b1, 2.8, 1.65, .4), m.between(z, top - .2, top + 1.55)), (-4, -31, 19), (4, -26, 24), .12)
page.H = 1330
img = canvas(((230, 320, 340), (620, 320, 300), (1040, 320, 340), (1500, 330, 400), (400, 980, 330), (1200, 980, 330)))
case = [(front, O, WHITE, .12), (back, O, WHITE, .12), (key, O, WHITE, .12), (GLASS, O, DARK, .5)]; sensor = [(board, O, GREEN, .2), (chip, O, (.55, .16, .14), .5)]; pins = [(pin, O, WHITE, .12)]
face(draw(img, case + [(line, O, SILVER, .6)], turn(0, 0), (230, 300), 4.6)); caption(230, 640, 'On the neck, on the desk', 'nothing of the straps is seen')
draw(img, case + [(line, O, SILVER, .6)], turn(90, 0), (610, 300), 4.6); caption(610, 640, 'From the side', '%.0f mm thick, two slots for the straps' % (s.LIP + a.END))
draw(img, case + sensor + pins, turn(0, 0, False), (1010, 300), 4.6); caption(1010, 640, 'The back', 'the small window is the sensor')
face(draw(img, case + pins + [(straps, O, BLACK, .05), (body, O, SKIN, .05)], turn(-30, 6), (1450, 320), 3.9)); caption(1470, 640, 'On the upper arm', 'the straps come out from behind')
off = np.array([13.0, 0, 0]); halves = [(grab(lambda x, y, z, i=i: a.pin(x, y, z) + np.where(x * i > 0, 0, 99), (-23.5, 16, 9), (23.5, 23, 13.8), .14), off * i, RED, .12) for i in (-1, 1)]
draw(img, [(front, O, WHITE, .12), (back, O, WHITE, .12), (key, O, WHITE, .12)] + halves, turn(-24, 34, False), (280, 970), 4.4); caption(280, 1270, 'For the arm: chain out, two pins in', 'they lock the case and click')
draw(img, [(back, O, WHITE, .12), (board, np.array([0, 0, -14.]), GREEN, .2), (chip, np.array([0, 0, -14.]), (.55, .16, .14), .5)], turn(-30, 14), (740, 970), 4.4); caption(740, 1270, 'The sensor goes in from inside', 'its pins cut off')
draw(img, [(back, O, WHITE, .12), (straps, O, BLACK, .05)], turn(-28, 20, False), (1380, 930), 3.3); caption(1330, 1270, 'The straps run through the back', 'two rows, 56 mm apart, above and below the sensor')
save(img, 'arm.png')
