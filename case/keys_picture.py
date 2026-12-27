#!/usr/bin/env python3
"""Draws keys.png: the key with its notch and the strip that stops it, and the key with a spring. Needs macOS for the text, see draw.py."""
import sys
sys.dont_write_bytecode = True
import numpy as np
import make as m
import pebble as p
import blades as b
import stone
from draw import canvas, caption, draw, part, save, turn

KEY, STRIP = (.84, .45, .20), (.25, .52, .62)
a0 = m.BTN_ANGLE[1]
def lying(f):                              # one key alone, its way in to the left: x along it, y across, z up from the glass
    t = np.radians(a0); return lambda x, y, z: f((x + 27) * np.cos(t) - y * np.sin(t), (x + 27) * np.sin(t) + y * np.cos(t), z + 11)
BOX = ((-8, -7, -8), (10, 7, 14))
key, strip = part((lying(lambda x, y, z: p.keys(x, y, z, p.NUBS[1], 2)), *BOX, .12)), part((lying(p.stops), *BOX, .12))
import small as w
w.use('small'); blade = part((lying(lambda x, y, z: b.worn(x, y, z, b.LENGTHS[1], 0)), *BOX, .12))
import draw as page
page.H = 860
img = canvas(((330, 380, 380), (900, 380, 380), (1470, 380, 380)))
V = turn(-28, 52, False)
draw(img, [(key, (0, 0, 0), KEY, .15), (strip, (0, 0, 6), STRIP, .15)], V, (400, 290), 22); caption(330, 730, 'New key and its strip', 'the strip goes in from behind')
draw(img, [(key, (0, 0, 0), KEY, .15), (strip, (0, 0, 0), STRIP, .15)], V, (920, 360), 22); caption(900, 730, 'Together', 'the short prong stands in the notch: 0.65 mm, no further')
draw(img, [(blade, (0, 0, 0), KEY, .15)], V, (1450, 340), 22); caption(1470, 730, 'For the smallest pendant', 'one piece, its thin blade springs back')
save(img, 'keys.png')
